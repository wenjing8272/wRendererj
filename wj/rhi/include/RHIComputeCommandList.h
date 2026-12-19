#pragma once
#include"RHITypes.h"

namespace RHI {

    // ---------- Compute 命令列表 ----------
    class ComputeCommandList {
    public:
        virtual ~ComputeCommandList() = default;

        virtual void begin() = 0;
        virtual void end() = 0;

        virtual void bindComputePipeline(PipelineHandle pipeline) = 0;
        virtual void bindDescriptorSet(uint32_t setIndex, DescriptorSetHandle set) = 0;
        virtual void pushConstants(const void* data, uint32_t offset, uint32_t size,
            ShaderStageFlags stages) = 0;     // 用 Flags，可以同时指定多个阶段

        virtual void dispatch(uint32_t x, uint32_t y, uint32_t z) = 0;
        virtual void dispatchIndirect(BufferHandle args, uint64_t offset) = 0;

        // 批量屏障
        virtual void barrier(const TextureBarrier* textures, uint32_t textureCount,
            const BufferBarrier* buffers, uint32_t bufferCount) = 0;

        virtual void copyBuffer(BufferHandle src, uint64_t srcOffset,
            BufferHandle dst, uint64_t dstOffset, uint64_t size) = 0;
        virtual void copyBufferToTexture(BufferHandle src, uint64_t srcOffset,
            TextureHandle dst, uint32_t mip, uint32_t layer) = 0;

        // 调试和性能分析
        virtual void beginEvent(const char* name) = 0;
        virtual void endEvent() = 0;
        virtual void writeTimestamp(QueryPoolHandle pool, uint32_t index) = 0;
    };

    // RAII 调试标记，在 RenderDoc 里按 Pass 分组
    struct ScopedEvent {
        ComputeCommandList& cmd;
        ScopedEvent(ComputeCommandList& c, const char* name) : cmd(c) { cmd.beginEvent(name); }
        ~ScopedEvent() { cmd.endEvent(); }
    };
}