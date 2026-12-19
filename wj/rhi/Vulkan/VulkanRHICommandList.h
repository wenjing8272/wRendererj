#pragma once
#include"RHICommandList.h"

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

		void beginRendering(const RenderingInfo& renderingInfo)override;
		void bindPipeline(PipelineHandle pipelineHandle)override;
		void bindDescriptorSet(std::uint32_t frameIndex)override;
		void setViewport(Viewport viewport)override;
		void setScissor(Area2D area)override;
		void bindVertexBuffer(BufferHandle bufferHandle)override;
		void bindIndexBuffer(BufferHandle bufferHandle)override;
		void draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance)override;
		void drawIndex(std::uint32_t indexCount, std::uint32_t instanceCount, std::uint32_t firstIndex, std::uint32_t vertexOffset, std::uint32_t firstInstance)override;
		void pushConstants(const void* pushConstant, ShaderStageFlags stage, std::uint32_t offset, std::uint32_t size)override;
		void endRendering()override;

		void barrier(const TextureBarrier* textures, std::uint32_t textureCount,
			const BufferBarrier* buffers, std::uint32_t bufferCount) override;

		VkCommandBuffer getCommandBuffer();
	private:

		struct Impl;
		std::unique_ptr<Impl> m_impl = nullptr;
	};
}
