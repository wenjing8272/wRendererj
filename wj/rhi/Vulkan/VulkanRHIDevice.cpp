#include "VulkanRHIDevice.h"

#include "CommandList.h"
#include "Common.hpp"
#include "DeferredDeleter.h"
#include "Device.h"
#include "FrameSync.h"
#include "PipelineCache.h"
#include "ResourcesPool.h"
#include "Swapchain.h"
#include "Upload.h"

#include <Logger.h>

#include <array>
#include <cstring>
#include <deque>
#include <optional>
#include <vector>

namespace RHI {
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

		TextureResource toTextureResource(TextureHandle handle, const TextureDesc& desc)
		{
			TextureResource resource{};
			resource.handle = handle;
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
		std::unique_ptr<Device> device;
		std::unique_ptr<DeferredDeleter> deferredDeleter;
		std::unique_ptr<ResourcesPool> resourcesPool;
		std::unique_ptr<Swapchain> swapchain;
		std::unique_ptr<FrameSync> frameSync;
		std::unique_ptr<Upload> upload;
		std::unique_ptr<PipelineCache> pipelineCache;
		std::vector<std::unique_ptr<CommandList>> commandLists;

		// 每个交换链图像对应的外部纹理句柄（索引 = imageIndex）
		std::vector<TextureHandle> backBuffers;
		Format backBufferFormat{ Format::Undefined };

		// 按句柄索引保存描述：UpdateBuffer 需要 property/size。
		// deque 保证扩容时已返回的引用不失效。
		std::deque<std::optional<BufferDesc>> bufferDescs;
		std::deque<std::optional<TextureDesc>> textureDescs;

		// BeginFrame 返回的 FrameSync 内部帧，EndFrame 用它提交
		std::optional<RHI::Frame> internalFrame;

		~Impl();
		void allocateCommandLists();
		void registerBackBuffers();
		void unregisterBackBuffers();
	};

	VulkanRHIDevice::Impl::~Impl()
	{
		if (!device) return;
		vkDeviceWaitIdle(device->get());
		if (deferredDeleter) deferredDeleter->flushAll();
		pipelineCache.reset();
		upload.reset();
		frameSync.reset();
		commandLists.clear();
		resourcesPool.reset();
		deferredDeleter.reset();
		swapchain.reset();
		device.reset();
	}

	void VulkanRHIDevice::Impl::allocateCommandLists()
	{
		std::array<VkCommandBuffer, MAX_FRAMES_IN_FLIGHT> buffers{};

		VkCommandBufferAllocateInfo info{};
		info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		info.commandBufferCount = MAX_FRAMES_IN_FLIGHT;
		info.commandPool = device->graphics().pool;
		info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

		if (vkAllocateCommandBuffers(device->get(), &info, buffers.data()) != VK_SUCCESS)
		{
			WJ_LOG_FATAL("vkAllocateCommandBuffers failed");
		}

		commandLists.resize(MAX_FRAMES_IN_FLIGHT);
		for (std::size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
		{
			commandLists[i] = std::make_unique<CommandList>(device->get(), device->graphics().family,
				buffers[i], *resourcesPool, *pipelineCache);
		}
	}

	void VulkanRHIDevice::Impl::registerBackBuffers()
	{
		backBuffers.clear();
		backBuffers.reserve(swapchain->imageCount());
		for (std::uint32_t i = 0; i < swapchain->imageCount(); ++i)
		{
			backBuffers.push_back(resourcesPool->registerExternalTexture(swapchain->image(i), swapchain->view(i)));
		}
	}

	void VulkanRHIDevice::Impl::unregisterBackBuffers()
	{
		for (const auto handle : backBuffers)
		{
			resourcesPool->unregisterExternalTexture(handle);
		}
		backBuffers.clear();
	}

	VulkanRHIDevice::VulkanRHIDevice(const InitResource& initRes) : m_impl(std::make_unique<Impl>())
	{
		auto& d = *m_impl;

		d.device = std::make_unique<Device>(initRes, initRes.instanceExtensions);
		d.deferredDeleter = std::make_unique<DeferredDeleter>();
		d.resourcesPool = std::make_unique<ResourcesPool>(d.device->get(), d.device->graphics().pool,
			d.device->graphics().handle, d.device->allocator(), *d.deferredDeleter,
			d.device->graphics().family, d.device->transfer().family);
		d.swapchain = std::make_unique<Swapchain>(*d.device);
		d.frameSync = std::make_unique<FrameSync>(d.device->get(), d.device->graphics().handle);
		d.upload = std::make_unique<Upload>(d.device->get(), d.device->transfer().pool,
			d.device->transfer().handle, *d.resourcesPool);
		d.pipelineCache = std::make_unique<PipelineCache>(d.device->get(), d.resourcesPool->getSetLayouts(),
			d.resourcesPool->getPushRange(), *d.deferredDeleter);

		d.allocateCommandLists();
		d.registerBackBuffers();
		d.backBufferFormat = vkToUserFormat(d.swapchain->format());
	}

	VulkanRHIDevice::~VulkanRHIDevice() = default;

	BufferHandle VulkanRHIDevice::CreateBuffer(const BufferDesc& desc, const void* initialData)
	{
		auto& d = *m_impl;
		BufferResource resource = toBufferResource(desc);
		if (!d.resourcesPool->createBuffer(resource))
		{
			WJ_LOG_FATAL("CreateBuffer failed: {}", desc.debugName);
		}

		if (resource.handle.index >= d.bufferDescs.size())
		{
			d.bufferDescs.resize(resource.handle.index + 1);
		}
		d.bufferDescs[resource.handle.index] = desc;

		if (initialData != nullptr)
		{
			UpdateBuffer(resource.handle, initialData, desc.size,0);
		}
		return resource.handle;
	}

	TextureHandle VulkanRHIDevice::CreateTexture(const TextureDesc& desc)
	{
		auto& d = *m_impl;
		TextureResource resource = toTextureResource({}, desc);
		if (!d.resourcesPool->createTexture(resource))
		{
			WJ_LOG_FATAL("CreateTexture failed: {}", desc.debugName);
		}

		if (resource.handle.index >= d.textureDescs.size())
		{
			d.textureDescs.resize(resource.handle.index + 1);
		}
		d.textureDescs[resource.handle.index] = desc;
		return resource.handle;
	}

	SamplerHandle VulkanRHIDevice::CreateSampler(const SamplerDesc& desc)
	{
		auto& d = *m_impl;
		SamplerResource resource = toSamplerResource(desc);
		if (!d.resourcesPool->createSampler(resource))
		{
			WJ_LOG_FATAL("CreateSampler failed: {}", desc.debugName);
		}
		return resource.handle;
	}

	PipelineHandle VulkanRHIDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc& desc)
	{
		auto& d = *m_impl;
		return d.pipelineCache->createGraphicsPipeline(toGraphicsPipeline(desc));
	}

	void VulkanRHIDevice::Destroy(BufferHandle handle)
	{
		auto& d = *m_impl;
		d.resourcesPool->destroyBuffer(handle, d.frameSync->currentTimelineValue());
		if (handle.index < d.bufferDescs.size())
		{
			d.bufferDescs[handle.index].reset();
		}
	}

	void VulkanRHIDevice::Destroy(TextureHandle handle)
	{
		auto& d = *m_impl;
		d.resourcesPool->destroyTexture(handle, d.frameSync->currentTimelineValue());
		if (handle.index < d.textureDescs.size())
		{
			d.textureDescs[handle.index].reset();
		}
	}

	void VulkanRHIDevice::Destroy(SamplerHandle handle)
	{
		auto& d = *m_impl;
		d.resourcesPool->destroySampler(handle, d.frameSync->currentTimelineValue());
	}

	void VulkanRHIDevice::Destroy(PipelineHandle handle)
	{
		auto& d = *m_impl;
		d.pipelineCache->destroyPipeline(handle, d.frameSync->currentTimelineValue());
	}

	void VulkanRHIDevice::UpdateBuffer(BufferHandle handle, const void* data, std::uint64_t size,
									   std::uint64_t offset)
	{
		auto& d = *m_impl;
		if (!d.resourcesPool->isBufferValid(handle))
		{
			WJ_LOG_FATAL("UpdateBuffer: invalid buffer handle");
		}
		if (handle.index >= d.bufferDescs.size() || !d.bufferDescs[handle.index])
		{
			WJ_LOG_FATAL("UpdateBuffer: buffer has no description");
		}
		const BufferDesc& desc = *d.bufferDescs[handle.index];
		if (data == nullptr)
		{
			WJ_LOG_FATAL("UpdateBuffer: null data");
		}
		if (offset + size > desc.size)
		{
			WJ_LOG_FATAL("UpdateBuffer: write out of range, buffer = {}, offset = {}, size = {}",
				desc.size, offset, size);
		}

		if (desc.property == MemoryProperty::HostVisible)
		{
			auto* mapped = static_cast<std::uint8_t*>(d.resourcesPool->getMapped(handle));
			if (mapped == nullptr)
			{
				WJ_LOG_FATAL("UpdateBuffer: host visible buffer is not mapped");
			}
			memcpy(mapped + offset, data, static_cast<std::size_t>(size));
			return;
		}

		// DeviceLocal：经 staging buffer 走 transfer 队列上载
		if (offset != 0)
		{
			WJ_LOG_FATAL("UpdateBuffer: device-local upload only supports offset 0");
		}
		BufferResource staging{};
		staging.size = size;
		staging.usage = BufferUsage::TransferSrc;
		staging.property = MemoryProperty::HostVisible;
		staging.debugName = "updateStaging";
		if (!d.resourcesPool->createBuffer(staging))
		{
			WJ_LOG_FATAL("UpdateBuffer: failed to create staging buffer");
		}
		d.resourcesPool->copyBuffer(staging.handle, data, size);
		d.upload->uploadBuffer(d.resourcesPool->getBuffer(staging.handle),
			d.resourcesPool->getBuffer(handle), size);
		d.resourcesPool->destroyBuffer(staging.handle, d.frameSync->currentTimelineValue());
	}

	void VulkanRHIDevice::UploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
										std::uint32_t mip, std::uint32_t layer)
	{
		auto& d = *m_impl;
		if (!d.resourcesPool->isTextureValid(handle))
		{
			WJ_LOG_FATAL("UploadTexture: invalid texture handle");
		}
		if (handle.index >= d.textureDescs.size() || !d.textureDescs[handle.index])
		{
			WJ_LOG_FATAL("UploadTexture: swapchain images cannot be uploaded");
		}
		const TextureDesc& desc = *d.textureDescs[handle.index];
		// 上传路径只支持单 mip 第 0 层：没有为各 mip 约定 buffer 偏移
		if (desc.mipLevels != 1)
		{
			WJ_LOG_FATAL("UploadTexture: only single-mip textures are supported (mipLevels = {})", desc.mipLevels);
		}
		if (mip != 0 || layer != 0)
		{
			WJ_LOG_FATAL("UploadTexture: only mip 0 / layer 0 uploads are supported");
		}
		if (data == nullptr)
		{
			WJ_LOG_FATAL("UploadTexture: null data");
		}

		BufferResource staging{};
		staging.size = size;
		staging.usage = BufferUsage::TransferSrc;
		staging.property = MemoryProperty::HostVisible;
		staging.debugName = "textureStaging";
		if (!d.resourcesPool->createBuffer(staging))
		{
			WJ_LOG_FATAL("UploadTexture: failed to create staging buffer");
		}
		d.resourcesPool->copyBuffer(staging.handle, data, size);

		TextureResource texture = toTextureResource(handle, desc);
		if (!d.upload->copyBufferToImage(staging.handle, texture))
		{
			WJ_LOG_FATAL("UploadTexture: copyBufferToImage failed");
		}
		d.resourcesPool->destroyBuffer(staging.handle, d.frameSync->currentTimelineValue());
	}

	void* VulkanRHIDevice::Map(BufferHandle handle)
	{
		auto& d = *m_impl;
		if (!d.resourcesPool->isBufferValid(handle))
		{
			WJ_LOG_FATAL("Map: invalid buffer handle");
		}
		return d.resourcesPool->getMapped(handle);
	}

	std::optional<RHIDevice::Frame> VulkanRHIDevice::BeginFrame()
	{
		auto& d = *m_impl;
		// 释放已过时间线的资源
		d.deferredDeleter->deferredDeletion(d.device->get(), d.frameSync->timelineSemaphore());

		auto internal = d.frameSync->frameBegin(*d.swapchain);
		if (!internal)
		{
			return std::nullopt;
		}

		internal->image = d.swapchain->image(internal->imageIndex);
		internal->imageView = d.swapchain->view(internal->imageIndex);
		internal->area = d.swapchain->area();
		internal->commandList = d.commandLists[internal->frameIndex].get();
		internal->commandList->begin();

		RHIDevice::Frame frame;
		frame.commandList = internal->commandList;
		frame.backBuffer = d.backBuffers[internal->imageIndex];
		frame.frameIndex = internal->frameIndex;
		frame.extent = d.swapchain->extent();

		d.internalFrame = *internal;
		return frame;
	}

	bool VulkanRHIDevice::EndFrame()
	{
		auto& d = *m_impl;
		if (!d.internalFrame)
		{
			WJ_LOG_FATAL("EndFrame called without a successful BeginFrame");
		}
		RHI::Frame frame = *d.internalFrame;
		d.internalFrame.reset();

		frame.commandBuffer = frame.commandList->end();
		return d.frameSync->frameEnd(frame, *d.swapchain);
	}

	Format VulkanRHIDevice::GetBackBufferFormat() const
	{
		return m_impl->backBufferFormat;
	}

	void VulkanRHIDevice::Resize(std::uint32_t width, std::uint32_t height)
	{
		auto& d = *m_impl;
		if (d.internalFrame)
		{
			WJ_LOG_FATAL("Resize called between BeginFrame and EndFrame");
		}
		// 旧交换链图像可能仍被在途帧引用
		vkQueueWaitIdle(d.device->graphics().handle);
		d.unregisterBackBuffers();

		auto next = std::make_unique<Swapchain>(*d.device, Extent2D{ width, height }, d.swapchain->get());
		d.swapchain = std::move(next);
		d.registerBackBuffers();
		d.backBufferFormat = vkToUserFormat(d.swapchain->format());
	}

	void VulkanRHIDevice::WaitIdle()
	{
		vkDeviceWaitIdle(m_impl->device->get());
	}

	std::unique_ptr<RHIDevice> RHIDevice::InitRHIDevice(const InitResource& initRes)
	{
		return std::make_unique<VulkanRHIDevice>(initRes);
	}
}
