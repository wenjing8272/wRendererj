#pragma once
#include "RHIDevice.h"

#include <memory>

namespace RHI::Vulkan {
	// Vulkan backend. After construction it owns the instance, device, swapchain and frame sync objects;
	// InitResource::instanceExtensions must include the instance extensions required by the window system.
	class VulkanRHIDevice final : public RHIDevice
	{
	public:
		explicit VulkanRHIDevice(const InitResource& initRes);
		~VulkanRHIDevice() override;

		VulkanRHIDevice(const VulkanRHIDevice&) = delete;
		VulkanRHIDevice& operator=(const VulkanRHIDevice&) = delete;
		VulkanRHIDevice(VulkanRHIDevice&&) = delete;
		VulkanRHIDevice& operator=(VulkanRHIDevice&&) = delete;

		BufferHandle createBuffer(const BufferResource& bufferRes, const void* initialData) override;
		TextureHandle createTexture(const TextureResource& textureRes) override;
		SamplerHandle createSampler(const SamplerResource& samplerRes) override;
		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline) override;

		void destroy(BufferHandle handle) override;
		void destroy(TextureHandle handle) override;
		void destroy(SamplerHandle handle) override;
		void destroy(PipelineHandle handle) override;

		void updateBuffer(BufferHandle handle, const void* data, std::uint64_t size) override;
		void uploadBuffer(BufferHandle srcBuffer, BufferHandle dstBuffer, std::uint64_t size) override;
		void uploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
						   std::uint32_t mip, std::uint32_t layer) override;
		void* map(BufferHandle handle) override;

		bool writeFrameDescriptorSet(const std::vector<BufferHandle>& uniformBuffers) override;
		bool writeBindlessDescriptorSet(const std::vector<TextureHandle>& textures,
										SamplerHandle sampler, BufferHandle materialBuffer) override;

		std::optional<RHIFrame> beginFrame() override;
		RHIResult endFrame() override;
		Format getBackBufferFormat() const override;
		Extent2D getBackBufferExtent() const override;
		void resize(std::uint32_t width, std::uint32_t height) override;
		void waitIdle() override;

		RHI::RHIDebugUI& getDebugUI()override;

	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;
	};
}
