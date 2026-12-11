#include "VulkanRHIDevice.h"
#include"VulkanRHICommandList.h"

#include "CommandList.h"
#include "Common.hpp"
#include "DeferredDeleter.h"
#include "Device.h"
#include "FrameSync.h"
#include "PipelineCache.h"
#include "ResourcesPool.h"
#include "Swapchain.h"
#include "Upload.h"

#include"RHICommandList.h"

#include <Logger.h>

#include <array>
#include <cstring>
#include <optional>
#include <vector>

namespace RHI::Vulkan {
	namespace {
		BufferResource toBufferResource(const BufferDesc& desc)
		{
			BufferResource resource{};
			resource.size = desc.size;
			resource.usage = desc.usage;
			resource.property = desc.property;
			resource.debugName = desc.debugName;
			return resource;
		}

		TextureResource toTextureResource(const TextureDesc& desc)
		{
			TextureResource resource{};
			resource.dimension = desc.dimension;
			resource.tiling = desc.tiling;
			resource.viewType = desc.viewType;
			resource.usage = desc.usage;
			resource.property = desc.property;
			resource.format = desc.format;
			resource.aspect = desc.aspect;
			resource.sample = desc.sample;
			resource.numMip = desc.mipLevels;
			resource.numLayer = desc.arrayLayers;
			resource.extent = desc.extent;
			resource.depth = desc.depth;
			resource.debugName = desc.debugName;
			return resource;
		}

		SamplerResource toSamplerResource(const SamplerDesc& desc)
		{
			SamplerResource resource{};
			resource.magFilter = desc.magFilter;
			resource.minFilter = desc.minFilter;
			resource.mipmapMode = desc.mipmapMode;
			resource.addressU = desc.addressU;
			resource.addressV = desc.addressV;
			resource.addressW = desc.addressW;
			resource.anisotropyEnable = desc.anisotropyEnable;
			resource.maxAnisotropy = desc.maxAnisotropy;
			resource.compareEnable = desc.compareEnable;
			resource.compareOp = desc.compareOp;
			resource.mipLodBias = desc.mipLodBias;
			resource.minLod = desc.minLod;
			resource.maxLod = desc.maxLod;
			resource.borderColor = desc.borderColor;
			resource.unnormalizedCoordinates = desc.unnormalizedCoordinates;
			resource.debugName = desc.debugName;
			return resource;
		}

		GraphicsPipeline toGraphicsPipeline(const GraphicsPipelineDesc& desc)
		{
			return GraphicsPipeline{
				.vertexName = desc.vertexEntry,
				.fragmentName = desc.fragmentEntry,
				.shaderFile = desc.shaderFile,
				.vertexBinding = desc.vertexBindings,
				.vertexAttribute = desc.vertexAttributes,
				.primitiveTopology = desc.primitiveTopology,
				.rasterizer = desc.rasterizer,
				.depthBiasEnable = desc.depthBiasEnable,
				.sampleCount = desc.sampleCount,
				.dynamicStates = desc.dynamicStates,
				.colorAttachment = desc.colorAttachment,
				.depthAttachment = desc.depthAttachment,
				.debugName = desc.debugName
			};
		}
	}

	struct VulkanRHIDevice::Impl
	{
		explicit Impl() = default;
		~Impl();

		std::unique_ptr<Device>device = nullptr;
		// Window info lives in Swapchain. Anything that needs the window size reads it
		// through this object, so each frame sees a single, consistent snapshot.
		std::unique_ptr<Swapchain>swapchain = nullptr;

		Format backTextureFormat;

		// FrameSync owns the per-frame-in-flight synchronization objects (image-available
		// semaphores and the graphics timeline); image acquire/present is delegated to
		// Swapchain, which manages its own state internally.
		std::unique_ptr<FrameSync>frameSync = nullptr;

		// DeferredDeleter must be created before ResourcesPool: the pool does not destroy
		// Vulkan objects directly, but defers the actual destruction to it, preventing
		// resources from being freed while the GPU may still be reading them.
		std::unique_ptr<DeferredDeleter>deferredDeleter = nullptr;

		// ResourcesPool creates resources, returns handles, and resolves
		// generation-checked handles to VkBuffer/VmaAllocation, while pushing the actual
		// destruction off to the deferred deleter.
		std::unique_ptr<ResourcesPool>resourcesPool = nullptr;

		// Upload records its copies on the transfer queue, whose pool was created
		// with the TRANSIENT flag since it only holds short-lived one-shot submits.
		std::unique_ptr<Upload>upload = nullptr;

		//storage pipeline and manage shader
		std::unique_ptr<PipelineCache> pipelineCache = nullptr;

		std::vector<std::unique_ptr<RHICommandList>> commandLists;

		std::vector<TextureHandle> backTextureHandle;
	};

	VulkanRHIDevice::Impl::~Impl()
	{
		// Once RenderContext is fully constructed, any exception from a member
		// function will trigger the destructor. If the exception was thrown before
		// `m_device`(Device) was created, the destructor can just return early.
		if (!device) return;
		// Call vkDeviceWaitIdle before destroying resources, ensuring the GPU
		// is done with them and nothing is freed while still in use.
		vkDeviceWaitIdle(device->get());
		// Drain the deferred-deletion queue, releasing all pending resources.
		if (deferredDeleter)
		{
			deferredDeleter->flushAll();
		}
		// Destroy all child objects before the Device is released.
		// Calling .reset() destroys the managed object immediately
		// (invokes its destructor) and nulls the pointer.
		pipelineCache.reset();
		//std::cout << "renderContext" << "\n";
		upload.reset();
		frameSync.reset();
		for (auto& commandList : commandLists)
		{
			commandList.reset();
		}
		resourcesPool.reset();
		deferredDeleter.reset();
		swapchain.reset();
		device.reset();
	}
	VulkanRHIDevice::~VulkanRHIDevice() = default;

	VulkanRHIDevice::VulkanRHIDevice(const InitResource& initRes) :m_impl(std::make_unique<Impl>())
	{
		m_impl->device = std::make_unique<Device>(initRes, initRes.instanceExtensions);
		assert(m_impl->device != nullptr);
		m_impl->swapchain = std::make_unique<Swapchain>(*m_impl->device);
		assert(m_impl->swapchain != nullptr);
		m_impl->backTextureFormat = vkToUserFormat(m_impl->swapchain->format());
		m_impl->frameSync = std::make_unique<FrameSync>(m_impl->device->get(), m_impl->device->graphics().handle);
		assert(m_impl->frameSync != nullptr);
		m_impl->deferredDeleter = std::make_unique<DeferredDeleter>();
		assert(m_impl->deferredDeleter != nullptr);
		m_impl->resourcesPool = std::make_unique <ResourcesPool>(
			m_impl->device->get(),
			m_impl->device->graphics().pool,
			m_impl->device->graphics().handle,
			m_impl->device->allocator(),
			*m_impl->deferredDeleter,
			m_impl->device->graphics().family,
			m_impl->device->transfer().family
		);
		assert(m_impl->resourcesPool != nullptr);
		m_impl->upload = std::make_unique<Upload>(m_impl->device->get(), m_impl->device->transfer().pool, m_impl->device->transfer().handle, *m_impl->resourcesPool);
		assert(m_impl->upload != nullptr);
		m_impl->pipelineCache = std::make_unique<PipelineCache>(m_impl->device->get(), m_impl->resourcesPool->getSetLayouts(), m_impl->resourcesPool->getPushRange(), *m_impl->deferredDeleter);
		assert(m_impl->pipelineCache != nullptr);

		for (std::uint32_t i = 0;i < m_impl->swapchain->imageCount();++i)
		{
			m_impl->backTextureHandle.emplace_back(m_impl->resourcesPool->registerExternalTexture(m_impl->swapchain->image(i), m_impl->swapchain->view(i)));
		}

		std::array<VkCommandBuffer, MAX_FRAMES_IN_FLIGHT> buffers{};

		VkCommandBufferAllocateInfo commandBufferInfo{};
		commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		commandBufferInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;
		commandBufferInfo.commandPool = m_impl->device->graphics().pool;
		commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

		if (vkAllocateCommandBuffers(m_impl->device->get(), &commandBufferInfo, buffers.data()) !=
			VK_SUCCESS) {
			WJ_LOG_FATAL("vkAllocateCommandBuffers failed");
		}

		m_impl->commandLists.resize(MAX_FRAMES_IN_FLIGHT);
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
			m_impl->commandLists[i] = std::make_unique<VulkanRHICommandList>(m_impl->device->get(), m_impl->device->graphics().family,
				buffers[i], *m_impl->resourcesPool, *m_impl->pipelineCache);
		}
	}

	BufferHandle VulkanRHIDevice::createBuffer(const BufferDesc& desc, const void* initialData)
	{
		BufferResource bufferRes = toBufferResource(desc);
		if (!m_impl->resourcesPool->createBuffer(bufferRes))
		{
			return { UINT32_MAX,UINT32_MAX };
		}

		if (initialData && desc.property == MemoryProperty::HostVisible)
		{
			m_impl->resourcesPool->copyBuffer(bufferRes.handle, initialData, bufferRes.size);
		}
		return bufferRes.handle;
	}
	TextureHandle VulkanRHIDevice::createTexture(const TextureDesc& desc)
	{
		auto textureRes = toTextureResource(desc);
		if (!m_impl->resourcesPool->createTexture(textureRes))
		{
			return { UINT32_MAX,UINT32_MAX };
		}
		return textureRes.handle;
	}
	SamplerHandle VulkanRHIDevice::createSampler(const SamplerDesc& desc)
	{
		SamplerResource samplerRes = toSamplerResource(desc);
		if (!m_impl->resourcesPool->createSampler(samplerRes))
		{
			return { UINT32_MAX,UINT32_MAX };
		}
		return samplerRes.handle;
	}

	PipelineHandle VulkanRHIDevice::createGraphicsPipeline(const GraphicsPipelineDesc& desc)
	{
		return m_impl->pipelineCache->createGraphicsPipeline(toGraphicsPipeline(desc));
	}

	void VulkanRHIDevice::destroy(BufferHandle handle)
	{
		m_impl->resourcesPool->destroyBuffer(handle, m_impl->frameSync->currentTimelineValue());
	}

	void VulkanRHIDevice::destroy(TextureHandle handle)
	{
		m_impl->resourcesPool->destroyTexture(handle, m_impl->frameSync->currentTimelineValue());
	}

	void VulkanRHIDevice::destroy(SamplerHandle handle)
	{
		m_impl->resourcesPool->destroySampler(handle, m_impl->frameSync->currentTimelineValue());
	}

	void VulkanRHIDevice::destroy(PipelineHandle handle)
	{
		m_impl->pipelineCache->destroyPipeline(handle, m_impl->frameSync->currentTimelineValue());
	}

	void VulkanRHIDevice::updateBuffer(BufferHandle handle, const void* data, std::uint64_t size, std::uint64_t offset)
	{
		if (m_impl->resourcesPool->isBufferHostVisible(handle))
		{
			m_impl->resourcesPool->copyBuffer(handle, data, size);
		}
	}

	void VulkanRHIDevice::uploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
		std::uint32_t mip, std::uint32_t layer)
	{

	}

	void* VulkanRHIDevice::map(BufferHandle handle)
	{
		if (m_impl->resourcesPool->isBufferHostVisible(handle))
		{
			return m_impl->resourcesPool->getMapped(handle);
		}
		return nullptr;
	}

	std::optional<RHIDevice::Frame> VulkanRHIDevice::beginFrame()
	{
		return std::nullopt;
	}
	bool VulkanRHIDevice::endFrame()
	{
		return false;
	}
	Format VulkanRHIDevice::getBackBufferFormat()const
	{
		return m_impl->backTextureFormat;
	}
	void VulkanRHIDevice::resize(std::uint32_t width, std::uint32_t height)
	{

	}
	void VulkanRHIDevice::waitIdle()
	{

	}
}
namespace RHI{
	std::unique_ptr<RHIDevice> createRHIDevice(const InitResource& initRes){
		if (initRes.instanceExtensions.empty())
		{
			WJ_LOG_ERROR("Failed to create rhi device must write instance extension");
			return nullptr;
		}
		return std::make_unique<Vulkan::VulkanRHIDevice>(initRes);
	}
}
