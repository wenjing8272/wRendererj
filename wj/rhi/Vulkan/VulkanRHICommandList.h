#pragma once
#include"RHICommandList.h"
#include"VulkanRHIRenderConfig.h"

#include"vulkan/vulkan.h"

#include<memory>
#include<cstdint>

namespace RHI::Vulkan {

	class VulkanRHIResourcesPool;
	class VulkanRHIPipelineCache;
	class VulkanRHICommandList final :public RHICommandList
	{
	public:
		~VulkanRHICommandList()override;
		VulkanRHICommandList(
			VkDevice device,
			std::uint32_t graphicsQueueFamily,
			VkCommandBuffer commandBuffer,
			VulkanRHIResourcesPool& resources,
			VulkanRHIPipelineCache& pipelineCaches);

		void begin();
		VkCommandBuffer end();

		void beginRendering(TextureHandle colorTexture, Area2D renderArea, TextureHandle depthTexture)override;
		void bindPipeline(PipelineHandle pipelineHandle)override;
		void bindDescriptorSet(std::uint32_t frameIndex)override;
		void setViewport(Viewport viewport)override;
		void setScissor(Area2D area)override;
		void bindVertexBuffer(BufferHandle bufferHandle)override;
		void bindIndexBuffer(BufferHandle bufferHandle)override;
		void draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance)override;
		void drawIndex(std::uint32_t indexCount, std::uint32_t instanceCount, std::uint32_t firstIndex, std::uint32_t vertexOffset, std::uint32_t firstInstance)override;
		void pushConstants(const void* pushConstant, ShaderStage stage, std::uint32_t offset, std::uint32_t size)override;
		void endRendering(TextureHandle colorTexture)override;

		void transitionLayout(TextureHandle handle, Layout srcLayout, Layout dstLayout) override;

		VkCommandBuffer getCommandBuffer();
	private:
		void beginRendering(VkImage image, VkImageView imageView, Area2D renderArea, TextureHandle depthTexture);
		void endRendering(VkImage image);
		void transitionImage(VkImage image, const VulkanRHITransitionInformation& transInfo);

		struct Impl;
		std::unique_ptr<Impl> m_impl = nullptr;
	};
}
