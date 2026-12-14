#pragma once
#include "RHITypes.h"
#include "RHIResource.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace RHI {

	class RHICommandList;

	// beginFrame 返回的一帧，仅在 beginFrame 到 endFrame 之间有效。
	struct RHIFrame
	{
		RHICommandList* commandList{ nullptr };   // 非空，由 Device 持有，不要保存
		TextureHandle backBuffer{};            // 本帧交换链图像，仅 beginFrame~endFrame 内有效，勿销毁
		std::uint32_t frameIndex{ 0 };
		Extent2D extent{};                     // 本帧渲染目标的实际尺寸
	};

	// RHI 设备接口。所有方法只允许在渲染线程调用。
	class RHIDevice
	{
	public:
		virtual ~RHIDevice() = default;

		RHIDevice(const RHIDevice&) = delete;
		RHIDevice& operator=(const RHIDevice&) = delete;
		RHIDevice(RHIDevice&&) = delete;
		RHIDevice& operator=(RHIDevice&&) = delete;

		// ---------- 资源创建 ----------
		virtual BufferHandle createBuffer(const BufferResource& bufferRes, const void* initialData = nullptr) = 0;
		virtual TextureHandle createTexture(const TextureResource& textureRes) = 0;
		virtual SamplerHandle createSampler(const SamplerResource& samplerRes) = 0;
		virtual PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline) = 0;

		// ---------- 销毁----------
		virtual void destroy(BufferHandle handle) = 0;
		virtual void destroy(TextureHandle handle) = 0;
		virtual void destroy(SamplerHandle handle) = 0;
		virtual void destroy(PipelineHandle handle) = 0;

		// ---------- 数据上传 ----------
		virtual void updateBuffer(BufferHandle handle, const void* data, std::uint64_t size) = 0;
		// 从 srcBuffer（HostVisible + TransferSrc）拷到 dstBuffer（TransferDst），阻塞到传输完成
		virtual void uploadBuffer(BufferHandle srcBuffer, BufferHandle dstBuffer, std::uint64_t size) = 0;
		// 当前实现只支持单 mip
		virtual void uploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
								   std::uint32_t mip = 0, std::uint32_t layer = 0) = 0;
		// 只对 HostVisible buffer 有效
		virtual void* map(BufferHandle handle) = 0;

		// ---------- 描述符写入 ----------
		virtual bool writeFrameDescriptorSet(const std::vector<BufferHandle>& uniformBuffers) = 0;
		virtual bool writeBindlessDescriptorSet(const std::vector<TextureHandle>& textures,
												SamplerHandle sampler, BufferHandle materialBuffer) = 0;

		// ---------- 帧 ----------
		// 返回 nullopt 表示交换链失效
		virtual std::optional<RHIFrame> beginFrame() = 0;
		// 返回 false 表示 present 失败，交换链需要重建。
		virtual bool endFrame() = 0;

		// 交换链颜色格式，在初始化时由后端从 surface 支持列表中选定。创建管线前用它填充
		// GraphicsPipeline::colorAttachment.format。
		virtual Format getBackBufferFormat() const = 0;
		// 按期望尺寸重建交换链。用户持有的附件（如深度图）要按 beginFrame 返回的
		// RHIFrame::extent 重建：交换链实际尺寸由 surface 决定，可能与这里传入的尺寸不同。
		virtual void resize(std::uint32_t width, std::uint32_t height) = 0;
		virtual void waitIdle() = 0;

		virtual void initImgui() = 0;
		virtual void shutDownImgui() = 0;
		virtual void newFrameImgui() = 0;
		virtual void renderImgui(std::uint32_t frameIndex) = 0;
	protected:
		RHIDevice() = default;
	};

	std::unique_ptr<RHIDevice> createRHIDevice(const InitResource& initRes);
}
