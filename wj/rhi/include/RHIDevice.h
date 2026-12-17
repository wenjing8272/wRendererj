#pragma once
#include "RHITypes.h"
#include "RHIResource.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace RHI {

	class RHIDebugUI;

	class RHICommandList;

	// A frame returned by beginFrame; only valid between beginFrame and endFrame.
	struct RHIFrame
	{
		RHICommandList* commandList{ nullptr };   // non-null, owned by Device, do not store
		TextureHandle backBuffer{};            // this frame's swapchain image, only valid between beginFrame and endFrame
		std::uint32_t frameIndex{ 0 };
		RHIResult acquireResult{ RHIResult::Success };
		Extent2D extent{};                     // actual extent of this frame's render target
	};

	// RHI device interface
	class RHIDevice
	{
	public:
		virtual ~RHIDevice() = default;

		RHIDevice(const RHIDevice&) = delete;
		RHIDevice& operator=(const RHIDevice&) = delete;
		RHIDevice(RHIDevice&&) = delete;
		RHIDevice& operator=(RHIDevice&&) = delete;

		// ---------- Resource creation ----------
		virtual BufferHandle createBuffer(const BufferResource& bufferRes, const void* initialData = nullptr) = 0;
		virtual TextureHandle createTexture(const TextureResource& textureRes) = 0;
		virtual SamplerHandle createSampler(const SamplerResource& samplerRes) = 0;
		virtual PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline) = 0;

		// ---------- Destroy ----------
		virtual void destroy(BufferHandle handle) = 0;
		virtual void destroy(TextureHandle handle) = 0;
		virtual void destroy(SamplerHandle handle) = 0;
		virtual void destroy(PipelineHandle handle) = 0;

		// ---------- Data upload ----------
		virtual void updateBuffer(BufferHandle handle, const void* data, std::uint64_t size) = 0;
		// Copies from srcBuffer (HostVisible + TransferSrc) to dstBuffer (TransferDst), blocking until done
		virtual void uploadBuffer(BufferHandle srcBuffer, BufferHandle dstBuffer, std::uint64_t size) = 0;
		// Only single-mip uploads are supported for now
		virtual void uploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
								   std::uint32_t mip = 0, std::uint32_t layer = 0) = 0;
		// Only valid for HostVisible buffers
		virtual void* map(BufferHandle handle) = 0;

		// ---------- Descriptor writes ----------
		virtual bool writeFrameDescriptorSet(const std::vector<BufferHandle>& uniformBuffers) = 0;
		virtual bool writeBindlessDescriptorSet(const std::vector<TextureHandle>& textures,
												SamplerHandle sampler, BufferHandle materialBuffer) = 0;

		// ---------- Frame ----------
		// Returns nullopt when the swapchain is out of date
		virtual std::optional<RHIFrame> beginFrame() = 0;

		// Returns the present result
		virtual RHIResult endFrame() = 0;

		// Swapchain color format, chosen by the backend from the surface's supported formats at init.
		// Fill GraphicsPipeline::colorAttachment.format with it before creating pipelines.
		virtual Format getBackBufferFormat() const = 0;
		// Extent of the swapchain images currently owned by the device. Same as RHIFrame::extent
		// for frames acquired before the next resize.
		virtual Extent2D getBackBufferExtent() const = 0;
		// Recreates the swapchain with the desired size. The realized image extent can be overridden
		// or clamped by the surface capabilities (on Win32 currentExtent equals the framebuffer size,
		// so it matches); query getBackBufferExtent() afterwards and rebuild size-dependent
		// attachments (e.g. depth textures) from that extent rather than the width/height passed here.
		virtual void resize(std::uint32_t width, std::uint32_t height) = 0;
		virtual void waitIdle() = 0;

		virtual RHIDebugUI& getDebugUI() = 0;
	protected:
		RHIDevice() = default;
	};

	std::unique_ptr<RHIDevice> createRHIDevice(const InitResource& initRes);
}
