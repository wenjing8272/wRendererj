#include "VulkanRHIDevice.h"
#include"VulkanRHICommandList.h"

#include "VulkanRHICommon.hpp"
#include "VulkanRHIDeferredDeleter.h"
#include "VulkanRHIDeviceContext.h"
#include "VulkanRHIFrameSync.h"
#include "VulkanRHIPipelineCache.h"
#include "VulkanRHIResourcesPool.h"
#include "VulkanRHISwapchain.h"
#include "VulkanRHIUpload.h"
#include "imgui_impl_vulkan.h"

#include"RHICommandList.h"

#include <Logger.h>

#include <array>
#include <cstring>
#include <optional>
#include <vector>

namespace RHI::Vulkan {
	struct VulkanRHIDevice::Impl
	{
		explicit Impl() = default;
		~Impl();

		std::unique_ptr<VulkanRHIDeviceContext>device = nullptr;
		// Window info lives in Swapchain. Anything that needs the window size reads it
		// through this object, so each frame sees a single, consistent snapshot.
		std::unique_ptr<VulkanRHISwapchain>swapchain = nullptr;

		VkFormat backTextureFormat;

		// FrameSync owns the per-frame-in-flight synchronization objects (image-available
		// semaphores and the graphics timeline); image acquire/present is delegated to
		// Swapchain, which manages its own state internally.
		std::unique_ptr<VulkanRHIFrameSync>frameSync = nullptr;

		// DeferredDeleter must be created before ResourcesPool: the pool does not destroy
		// Vulkan objects directly, but defers the actual destruction to it, preventing
		// resources from being freed while the GPU may still be reading them.
		std::unique_ptr<VulkanRHIDeferredDeleter>deferredDeleter = nullptr;

		// ResourcesPool creates resources, returns handles, and resolves
		// generation-checked handles to VkBuffer/VmaAllocation, while pushing the actual
		// destruction off to the deferred deleter.
		std::unique_ptr<VulkanRHIResourcesPool>resourcesPool = nullptr;

		// Upload records its copies on the transfer queue, whose pool was created
		// with the TRANSIENT flag since it only holds short-lived one-shot submits.
		std::unique_ptr<VulkanRHIUpload>upload = nullptr;

		//storage pipeline and manage shader
		std::unique_ptr<VulkanRHIPipelineCache> pipelineCache = nullptr;

		std::vector<std::unique_ptr<VulkanRHICommandList>> commandLists;

		std::vector<TextureHandle> backTextureHandle;

		// beginFrame 到 endFrame 之间的帧数据，endFrame 用它提交。
		std::optional<VulkanRHIFrame> currentFrame;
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
		m_impl->device = std::make_unique<VulkanRHIDeviceContext>(initRes, initRes.instanceExtensions);
		assert(m_impl->device != nullptr);
		m_impl->swapchain = std::make_unique<VulkanRHISwapchain>(*m_impl->device);
		assert(m_impl->swapchain != nullptr);
		m_impl->backTextureFormat = m_impl->swapchain->format();
		m_impl->frameSync = std::make_unique<VulkanRHIFrameSync>(m_impl->device->get(), m_impl->device->graphics().handle);
		assert(m_impl->frameSync != nullptr);
		m_impl->deferredDeleter = std::make_unique<VulkanRHIDeferredDeleter>();
		assert(m_impl->deferredDeleter != nullptr);
		m_impl->resourcesPool = std::make_unique <VulkanRHIResourcesPool>(
			m_impl->device->get(),
			m_impl->device->graphics().pool,
			m_impl->device->graphics().handle,
			m_impl->device->allocator(),
			*m_impl->deferredDeleter,
			m_impl->device->graphics().family,
			m_impl->device->transfer().family
		);
		assert(m_impl->resourcesPool != nullptr);
		m_impl->upload = std::make_unique<VulkanRHIUpload>(m_impl->device->get(), m_impl->device->transfer().pool, m_impl->device->transfer().handle, *m_impl->resourcesPool);
		assert(m_impl->upload != nullptr);
		m_impl->pipelineCache = std::make_unique<VulkanRHIPipelineCache>(m_impl->device->get(), m_impl->resourcesPool->getSetLayouts(), m_impl->resourcesPool->getPushRange(), *m_impl->deferredDeleter);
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

	BufferHandle VulkanRHIDevice::createBuffer(const BufferResource& bufferRes, const void* initialData)
	{
		BufferHandle handle = m_impl->resourcesPool->createBuffer(bufferRes);
		if (!handle.isValid())
		{
			return {};
		}

		if (initialData && bufferRes.property == MemoryProperty::HostVisible)
		{
			m_impl->upload->updateBuffer(handle, initialData, bufferRes.size);
		}
		return handle;
	}
	TextureHandle VulkanRHIDevice::createTexture(const TextureResource& textureRes)
	{
		TextureHandle handle = m_impl->resourcesPool->createTexture(textureRes);
		if (!handle.isValid())
		{
			return {};
		}
		return handle;
	}
	SamplerHandle VulkanRHIDevice::createSampler(const SamplerResource& samplerRes)
	{
		SamplerHandle handle = m_impl->resourcesPool->createSampler(samplerRes);
		if (!handle.isValid())
		{
			return {};
		}
		return handle;
	}

	PipelineHandle VulkanRHIDevice::createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline)
	{
		return m_impl->pipelineCache->createGraphicsPipeline(graphicsPipeline);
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

	void VulkanRHIDevice::updateBuffer(BufferHandle handle, const void* data, std::uint64_t size)
	{
		if (m_impl->resourcesPool->isBufferHostVisible(handle))
		{
			m_impl->upload->updateBuffer(handle, data, size);
		}
	}

	void VulkanRHIDevice::uploadBuffer(BufferHandle srcBuffer, BufferHandle dstBuffer, std::uint64_t size)
	{
		m_impl->upload->uploadBuffer(srcBuffer, dstBuffer, size);
	}

	void VulkanRHIDevice::uploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
		std::uint32_t mip, std::uint32_t layer)
	{
		m_impl->upload->uploadTexture(handle, data, size, mip, layer);
	}

	void* VulkanRHIDevice::map(BufferHandle handle)
	{
		if (m_impl->resourcesPool->isBufferHostVisible(handle))
		{
			return m_impl->resourcesPool->getMapped(handle);
		}
		return nullptr;
	}

	bool VulkanRHIDevice::writeFrameDescriptorSet(const std::vector<BufferHandle>& uniformBuffers)
	{
		return m_impl->resourcesPool->writeFrameDescriptorSet(uniformBuffers);
	}

	bool VulkanRHIDevice::writeBindlessDescriptorSet(const std::vector<TextureHandle>& textures,
		SamplerHandle sampler, BufferHandle materialBuffer)
	{
		return m_impl->resourcesPool->writeBindlessDescriptorSet(textures, sampler, materialBuffer);
	}

	std::optional<RHIFrame> VulkanRHIDevice::beginFrame()
	{
		// At the start of each frame, free the resources in the deferred deletion
		// queue that are safe to release.
		m_impl->deferredDeleter->deferredDeletion(m_impl->device->get(), m_impl->frameSync->timelineSemaphore());

		// A nullopt means acquire failed; the swapchain must be recreated before
		// any recording starts.
		auto frame = m_impl->frameSync->frameBegin(*m_impl->swapchain);
		if (!frame)
		{
			return std::nullopt;
		}

		frame->area = m_impl->swapchain->area();
		frame->commandList = m_impl->commandLists[frame->frameIndex].get();
		frame->commandList->begin();

		m_impl->currentFrame = frame;

		return RHIFrame{
			.commandList = frame->commandList,
			.backBuffer = m_impl->backTextureHandle[frame->imageIndex],
			.frameIndex = frame->frameIndex,
			.extent = frame->area.extent
		};
	}
	bool VulkanRHIDevice::endFrame()
	{
		// Recording must be closed before submit.
		VulkanRHIFrame frame = *m_impl->currentFrame;
		frame.commandBuffer = frame.commandList->end();

		return m_impl->frameSync->frameEnd(frame, *m_impl->swapchain);
	}
	Format VulkanRHIDevice::getBackBufferFormat()const
	{
		return vkToUserFormat(m_impl->backTextureFormat);
	}
	void VulkanRHIDevice::resize(std::uint32_t width, std::uint32_t height)
	{
		WJ_LOG_INFO("recreate swapchain");

		vkQueueWaitIdle(m_impl->device->graphics().handle);
		for (const TextureHandle& handle : m_impl->backTextureHandle)
		{
			m_impl->resourcesPool->unregisterExternalTexture(handle);
		}
		m_impl->backTextureHandle.clear();
		auto newSwapchain = std::make_unique<VulkanRHISwapchain>(*m_impl->device, Extent2D{ width,height }, m_impl->swapchain->get());
		m_impl->swapchain = std::move(newSwapchain);
		for (std::uint32_t i = 0;i < m_impl->swapchain->imageCount();++i)
		{
			m_impl->backTextureHandle.emplace_back(m_impl->resourcesPool->registerExternalTexture(m_impl->swapchain->image(i), m_impl->swapchain->view(i)));
		}
	}
	void VulkanRHIDevice::waitIdle()
	{
		vkDeviceWaitIdle(m_impl->device->get());
	}

	namespace {
		void checkVkResult(VkResult result)
		{
			if (result == VK_SUCCESS) return;
			WJ_LOG_FATAL("Dear ImGui Vulkan backend failed, VkResult: {}",
				std::to_string(static_cast<int>(result)));
		}
	}

	void VulkanRHIDevice::initImgui()
	{
		ImGui_ImplVulkan_InitInfo info{};
		info.ApiVersion = VK_API_VERSION_1_3;
		info.Instance = m_impl->device->instance();
		info.PhysicalDevice = m_impl->device->physicalDevice();
		info.Device = m_impl->device->get();
		info.QueueFamily = m_impl->device->graphics().family;
		info.Queue = m_impl->device->graphics().handle;
		info.DescriptorPoolSize = 64;   // Backend creates and owns its descriptor pool.
		info.MinImageCount = m_impl->swapchain->imageCount();
		info.ImageCount = m_impl->swapchain->imageCount();
		info.UseDynamicRendering = true;
		info.MinAllocationSize = 1024 * 1024;
		info.CheckVkResultFn = checkVkResult;

		// Color-only dynamic rendering pass: no depth attachment, so leave depthAttachmentFormat unset.
		info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &m_impl->backTextureFormat;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;

		if (!ImGui_ImplVulkan_Init(&info))
			WJ_LOG_FATAL("ImGui_ImplVulkan_Init failed");

		ImGui_ImplVulkan_SetMinImageCount(m_impl->swapchain->imageCount());
	}
	void VulkanRHIDevice::shutDownImgui()
	{
		vkQueueWaitIdle(m_impl->device->graphics().handle);
		ImGui_ImplVulkan_Shutdown();
	}
	void VulkanRHIDevice::newFrameImgui()
	{
		ImGui_ImplVulkan_NewFrame();
	}
	void VulkanRHIDevice::renderImgui(std::uint32_t frameIndex)
	{
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), m_impl->commandLists[frameIndex]->getCommandBuffer());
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
