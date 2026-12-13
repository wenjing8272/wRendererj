#pragma once
#include"RHITypes.h"
#include"Common.h"

namespace RHI {

	class RHICommandList {
	public:
		virtual ~RHICommandList() = default;

		virtual void beginRendering(TextureHandle colorTexture, Area2D renderArea, TextureHandle depthTexture) = 0;
		virtual void bindPipeline(PipelineHandle pipelineHandle) = 0;
		virtual void bindDescriptorSet(std::uint32_t frameIndex) = 0;
		virtual void setViewport(Viewport viewport) = 0;
		virtual void setScissor(Area2D area) = 0;
		virtual void bindVertexBuffer(BufferHandle bufferHandle) = 0;
		virtual void bindIndexBuffer(BufferHandle bufferHandle) = 0;
		virtual void draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) = 0;
		virtual void pushConstants(PushConstant& pushConstant, ShaderStage stage, std::uint32_t offset, std::uint32_t size) = 0;
		virtual void drawIndex(std::uint32_t indexCount, std::uint32_t instanceCount, std::uint32_t firstIndex, std::uint32_t vertexOffset, std::uint32_t firstInstance) = 0;
		virtual void endRendering(TextureHandle colorTexture) = 0;
	};
}