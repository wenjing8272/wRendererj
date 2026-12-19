#pragma once
#include"RHIComputeCommandList.h"

namespace RHI {

	class RHICommandList {
	public:
		virtual ~RHICommandList() = default;

		// Begins recording a pass; call once at the start of each pass
		virtual void beginRendering(const RenderingInfo& renderingInfo) = 0;
		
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
		virtual void pushConstants(const void* pushConstant, ShaderStageFlags stage, std::uint32_t offset, std::uint32_t size) = 0;

		// Draw indexed
		virtual void drawIndex(std::uint32_t indexCount, std::uint32_t instanceCount, std::uint32_t firstIndex, std::uint32_t vertexOffset, std::uint32_t firstInstance) = 0;
		
		// Ends recording a pass; call once after all recording for the pass is done
		virtual void endRendering() = 0;

		// Batch resource states transition
		virtual void barrier(const TextureBarrier* textures, std::uint32_t textureCount,
			const BufferBarrier* buffers, std::uint32_t bufferCount) = 0;
	};

	class GraphicsCommandList : public ComputeCommandList {
	public:
		virtual void beginRendering(const RenderingInfo& info) = 0;
		virtual void endRendering() = 0;

		virtual void bindGraphicsPipeline(PipelineHandle pipeline) = 0;
		virtual void setViewport(const Viewport& viewport) = 0;
		virtual void setScissor(const Area2D& area) = 0;

		virtual void bindVertexBuffers(uint32_t firstBinding, uint32_t count,
			const BufferHandle* buffers, const uint64_t* offsets) = 0;
		virtual void bindIndexBuffer(BufferHandle buffer, uint64_t offset, IndexType type) = 0;

		virtual void draw(uint32_t vertexCount, uint32_t instanceCount,
			uint32_t firstVertex, uint32_t firstInstance) = 0;
		virtual void drawIndexed(uint32_t indexCount, uint32_t instanceCount,
			uint32_t firstIndex, int32_t vertexOffset,   // ×¢ÒâÊÇ int32_t
			uint32_t firstInstance) = 0;
		virtual void drawIndexedIndirect(BufferHandle args, uint64_t offset,
			uint32_t drawCount, uint32_t stride) = 0;
	};
}