#pragma once
#include"RHITypes.h"

namespace RHI {

	class RHICommandList {
	public:
		virtual ~RHICommandList() = default;

		// Begins recording a pass; call once at the start of each pass
		virtual void beginRendering(TextureHandle colorTexture, Area2D renderArea, TextureHandle depthTexture) = 0;
		
		// Bind the pipeline for this pass
		virtual void bindPipeline(PipelineHandle pipelineHandle) = 0;

		// Bind descriptor sets
		virtual void bindDescriptorSet(std::uint32_t frameIndex) = 0;

		// Set viewport and scissor
		virtual void setViewport(Viewport viewport) = 0;
		virtual void setScissor(Area2D area) = 0;

		// Bind vertex buffer
		virtual void bindVertexBuffer(BufferHandle bufferHandle) = 0;
		
		// Bind index buffer
		virtual void bindIndexBuffer(BufferHandle bufferHandle) = 0;

		// Draw vertices
		virtual void draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) = 0;

		// Push constants for this pass
		virtual void pushConstants(const void* pushConstant, ShaderStage stage, std::uint32_t offset, std::uint32_t size) = 0;

		// Draw indexed
		virtual void drawIndex(std::uint32_t indexCount, std::uint32_t instanceCount, std::uint32_t firstIndex, std::uint32_t vertexOffset, std::uint32_t firstInstance) = 0;
		
		// Ends recording a pass; call once after all recording for the pass is done
		virtual void endRendering(TextureHandle colorTexture) = 0;

		virtual void transitionLayout(TextureHandle handle,Layout srcLayout,Layout dstLayout) = 0;
	};
}