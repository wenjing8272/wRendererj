#pragma once
#include "RHITypes.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace RHI {

	class CommandList;

	// 与 RHIResource.h 中旧的 *Resource 结构并存。
	// Vulkan 后端全部迁移到本接口后，再删除旧结构。

	// ---------- 资源描述 ----------

	struct BufferDesc
	{
		std::uint64_t size{ 0 };
		BufferUsage usage{ BufferUsage::None };
		MemoryProperty property{ MemoryProperty::DeviceLocal };
		const char* debugName{ "buffer" };
	};

	struct TextureDesc
	{
		ImageType dimension{ ImageType::Image2D };
		ImageTiling tiling{ ImageTiling::Optimal };
		ImageViewType viewType{ ImageViewType::Texture2D };
		TextureUsage usage{ TextureUsage::Sampled };
		MemoryProperty property{ MemoryProperty::DeviceLocal };
		Format format{ Format::R8G8B8A8_SRGB };
		AspectFlags aspect{ AspectFlags::Color };
		SampleCount sample{ SampleCount::e1 };
		std::uint32_t mipLevels{ 1 };
		std::uint32_t arrayLayers{ 1 };
		Extent2D extent{ 1, 1 };
		std::uint32_t depth{ 1 };
		const char* debugName{ "texture" };
	};

	struct SamplerDesc
	{
		Filter magFilter{ Filter::Linear };
		Filter minFilter{ Filter::Linear };
		SamplerMipmapMode mipmapMode{ SamplerMipmapMode::Linear };

		SamplerAddressMode addressU{ SamplerAddressMode::Repeat };
		SamplerAddressMode addressV{ SamplerAddressMode::Repeat };
		SamplerAddressMode addressW{ SamplerAddressMode::Repeat };

		bool anisotropyEnable{ false };
		float maxAnisotropy{ 1.0f };
		bool compareEnable{ false };
		CompareOp compareOp{ CompareOp::LessOrEqual };

		float mipLodBias{ 0.0f };
		float minLod{ 0.0f };
		float maxLod{ 1000.0f };   // 不限

		BorderColor borderColor{ BorderColor::OpaqueBlack };
		bool unnormalizedCoordinates{ false };

		const char* debugName{ "sampler" };
	};

	struct GraphicsPipelineDesc
	{
		const char* vertexEntry{ "vertMain" };
		const char* fragmentEntry{ "fragMain" };
		std::string shaderFile;   // 相对 SHADER_DIR 的 .spv

		std::vector<VertexBinding> vertexBindings;
		std::vector<VertexAttribute> vertexAttributes;

		PrimitiveTopology primitiveTopology{ PrimitiveTopology::TriangleList };
		Rasterizer rasterizer{};
		bool depthBiasEnable{ false };
		SampleCount sampleCount{ SampleCount::e1 };

		// 必须包含 Viewport 和 Scissor：管线的 viewport/scissor 只支持动态状态。
		std::vector<DynamicState> dynamicStates;

		ColorAttachment colorAttachment{};   // format 应与 GetBackBufferFormat() 一致
		DepthAttachment depthAttachment{};
		const char* debugName{ "graphicsPipeline" };
	};

	// RHI 设备接口。所有方法只允许在渲染线程调用。
	class RHIDevice
	{
	public:
		// BeginFrame 返回的一帧，仅在 BeginFrame 到 EndFrame 之间有效。
		struct Frame
		{
			CommandList* commandList{ nullptr };   // 非空，由 Device 持有，不要保存
			TextureHandle backBuffer{};            // 本帧交换链图像，仅 BeginFrame~EndFrame 内有效，勿销毁
			std::uint32_t frameIndex{ 0 };
			Extent2D extent{};                     // 本帧渲染目标的实际尺寸
		};

		static std::unique_ptr<RHIDevice> InitRHIDevice(const InitResource& initRes);
		virtual ~RHIDevice() = default;

		RHIDevice(const RHIDevice&) = delete;
		RHIDevice& operator=(const RHIDevice&) = delete;
		RHIDevice(RHIDevice&&) = delete;
		RHIDevice& operator=(RHIDevice&&) = delete;

		// ---------- 资源创建 ----------
		virtual BufferHandle CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) = 0;
		virtual TextureHandle CreateTexture(const TextureDesc& desc) = 0;
		virtual SamplerHandle CreateSampler(const SamplerDesc& desc) = 0;
		virtual PipelineHandle CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) = 0;

		// ---------- 销毁（延迟到 GPU 用完）----------
		virtual void Destroy(BufferHandle handle) = 0;
		virtual void Destroy(TextureHandle handle) = 0;
		virtual void Destroy(SamplerHandle handle) = 0;
		virtual void Destroy(PipelineHandle handle) = 0;

		// ---------- 数据上传 ----------
		virtual void UpdateBuffer(BufferHandle handle, const void* data, std::uint64_t size,
								  std::uint64_t offset = 0) = 0;
		// 当前实现只支持单 mip
		virtual void UploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
								   std::uint32_t mip = 0, std::uint32_t layer = 0) = 0;
		// 只对 HostVisible buffer 有效
		virtual void* Map(BufferHandle handle) = 0;

		// ---------- 帧 ----------
		// 返回 nullopt 表示交换链失效
		virtual std::optional<Frame> BeginFrame() = 0;
		// 返回 false 表示 present 失败，交换链需要重建。
		virtual bool EndFrame() = 0;

		// 交换链颜色格式，在初始化时由后端从 surface 支持列表中选定。创建管线前用它填充
		// GraphicsPipelineDesc::colorAttachment.format。
		virtual Format GetBackBufferFormat() const = 0;
		// 按期望尺寸重建交换链。用户持有的附件（如深度图）要按 BeginFrame 返回的
		// Frame::extent 重建：交换链实际尺寸由 surface 决定，可能与这里传入的尺寸不同。
		virtual void Resize(std::uint32_t width, std::uint32_t height) = 0;
		virtual void WaitIdle() = 0;

	protected:
		RHIDevice() = default;
	};
}
