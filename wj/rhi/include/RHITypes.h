#pragma once

#include<cstdint>
#include<string>
#include<vector>
#include<filesystem>

namespace RHI {
	//configure to create swap chain,display and window is window system provide a pointer,in vulkan,by window.h require window handle 
	//to create vkSurface,next to create vkSwapchain
	struct NativeResources
	{
		void* display{ nullptr };
		void* window{ nullptr };
	};

	struct InitResource
	{
		NativeResources native{};
		std::uint32_t frameBufferWidth{ 0 };
		std::uint32_t frameBufferHeight{ 0 };
		const char* appName = "wRenderj";
		// Instance extensions required by the window system (GLFW's glfwGetRequiredInstanceExtensions result can be passed directly)
		std::vector<std::string> instanceExtensions;
	};

	//image basic parampter Offset2D(position of origin) Extent2D(pixel size of image)
	struct Offset2D
	{
		std::int32_t x{ 0 };
		std::int32_t y{ 0 };
	};
	struct Extent2D
	{
		std::uint32_t width{ 0 };
		std::uint32_t height{ 0 };
	};
	struct Area2D 
	{
		Offset2D offset;
		Extent2D extent;
	};

	struct Viewport
	{
		float x{ 0.0f };
		float y{ 0.0f };
		float width{ 0.0f };
		float height{ 0.0f };
		float minDepth{ 0.0f };
		float maxDepth{ 1.0f };
	};

	//data format
	enum class Format 
	{
		Undefined,
		R8G8B8A8_UNorm,
		R8G8B8A8_SRGB,
		B8G8R8A8_UNorm,
		B8G8R8A8_SRGB,
        R32G32_SFloat,
        R32G32B32_SFloat,
		R16G16B16A16_SFloat,
		R32G32B32A32_SFloat,
		R8G8_UNorm,
		D32_SFloat
	};


	enum class BufferUsage:std::uint32_t
	{
		None = 0,
		VertexBuffer = 1u << 0,
		IndexBuffer = 1u << 1,
		UniformBuffer = 1u << 2,
		StorageBuffer = 1u << 3,
		TransferSrc = 1u << 4,
		TransferDst = 1u << 5
	};
	constexpr BufferUsage operator|(BufferUsage a, BufferUsage b)
	{
		return static_cast<BufferUsage>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
	}
	constexpr BufferUsage operator&(BufferUsage a, BufferUsage b)
	{
		return static_cast<BufferUsage>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
	}
	constexpr bool isFlag(BufferUsage value, BufferUsage flag)
	{
		return (value & flag) != BufferUsage::None;
	}
	enum class TextureUsage :std::uint32_t
	{
		None = 0,
		Sampled = 1u << 0,
		ColorAttachment = 1u << 1,
		DepthAttachment = 1u << 2,
		Storage = 1u << 3,
		TransferSrc = 1u << 4,
		TransferDst = 1u << 5
	};
	constexpr TextureUsage operator|(TextureUsage a, TextureUsage b)
	{
		return static_cast<TextureUsage>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
	}
	constexpr TextureUsage operator&(TextureUsage a, TextureUsage b)
	{
		return static_cast<TextureUsage>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
	}
	constexpr bool isFlag(TextureUsage value, TextureUsage flag)
	{
		return (value & flag) != TextureUsage::None;
	}

	enum class AspectFlags :std::uint32_t
	{
		None = 0,
		Color = 1u << 0,
		Depth = 1u << 1,
		Stencil = 1u << 2
	};
	constexpr AspectFlags operator|(AspectFlags a, AspectFlags b)
	{
		return static_cast<AspectFlags>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
	}
	constexpr AspectFlags operator&(AspectFlags a, AspectFlags b)
	{
		return static_cast<AspectFlags>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
	}
	constexpr bool isFlag(AspectFlags value, AspectFlags flag)
	{
		return (value & flag) != AspectFlags::None;
	}

	enum class MemoryProperty
	{
		HostVisible,
		DeviceLocal
	};

	enum class Filter
	{
		Nearest,
		Linear
	};

	enum class SamplerMipmapMode
	{
		Nearest,
		Linear
	};

	enum class SamplerAddressMode
	{
		Repeat,
		MirroredRepeat,
		ClampToEdge,
		ClampToBorder,
		MirrorClampToEdge
	};

	enum class CompareOp
	{
		Never,
		Less,
		Equal,
		LessOrEqual,
		Greater,
		NotEqual,
		GreaterOrEqual,
		Always
	};

	enum class BorderColor
	{
		TransparentBlack,
		OpaqueBlack,
		OpaqueWhite
	};

	enum class ShaderStage :std::uint32_t
	{
		None = 0,
		Vertex = 1u << 0,
		Fragment = 1u << 1,
		Compute = 1u << 2
	};
	constexpr ShaderStage operator|(ShaderStage a, ShaderStage b)
	{
		return static_cast<ShaderStage>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
	}
	constexpr ShaderStage operator&(ShaderStage a, ShaderStage b)
	{
		return static_cast<ShaderStage>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
	}
	constexpr bool isFlag(ShaderStage value, ShaderStage flag)
	{
		return (value & flag) != ShaderStage::None;
	}

	template<class Tag>
	struct Handle
	{
		static constexpr std::uint32_t inValidValue = UINT32_MAX;
		std::uint32_t index{ UINT32_MAX };
		std::uint32_t generation{ UINT32_MAX };

		[[nodiscard]]constexpr bool isNull()const noexcept
		{
			return index != inValidValue;
		}

		[[nodiscard]] constexpr explicit operator bool () const noexcept
		{
			return isNull();
		}

		constexpr bool operator==(const Handle& handle)const noexcept = default;
	};

	using BufferHandle = Handle<struct BufferTag>;
	using TextureHandle = Handle<struct TextureTag>;
	using ViewHandle = Handle<struct ViewTag>;
	using ShaderHandle = Handle<struct ShaderTag>;
	using PipelineHandle = Handle<struct PipelineTag>;
	using SamplerHandle = Handle<struct SamplerTag>;

	enum class PipelineType :std::uint8_t
	{
		Graphics,
		Compute
	};

	[[deprecated("use InvalidU32")]] inline constexpr std::uint32_t InvalidU32 = UINT32_MAX;

	enum class VertexInputRate : std::uint8_t { PerVertex, PerInstance };

	struct VertexBinding
	{
		std::uint32_t   binding = InvalidU32;
		std::uint32_t   stride = InvalidU32;   // 有意不允许 stride 为 0
		VertexInputRate inputRate = VertexInputRate::PerVertex;

		[[nodiscard]] constexpr bool isValid() const noexcept
		{
			return binding != InvalidU32 && stride != InvalidU32 && stride != 0;
		}
	};

	struct VertexAttribute
	{
		std::uint32_t location = InvalidU32;
		std::uint32_t binding = InvalidU32;
		Format        format = Format::Undefined;
		std::uint32_t offset = InvalidU32;

		[[nodiscard]] constexpr bool isValid() const noexcept
		{
			return location != InvalidU32 && binding != InvalidU32
				&& format != Format::Undefined && offset != InvalidU32;
		}
	};

	struct PushConstantRange
	{
		ShaderStage   stages = ShaderStage::None;   // 必须显式指定
		std::uint32_t offset = 0;
		std::uint32_t size = 0;

		// 只检查和设备无关的规则；设备上限在创建 Pipeline Layout 时检查
		[[nodiscard]] constexpr bool isValid() const noexcept
		{
			return stages != ShaderStage::None
				&& size > 0
				&& offset % 4 == 0
				&& size % 4 == 0;
		}

		[[nodiscard]] constexpr std::uint64_t end() const noexcept
		{
			return std::uint64_t(offset) + size;   // 用 64 位避免溢出
		}
	};
	enum class IndexType {
		U32,
		U16
	};

	enum class PrimitiveTopology
	{
		LineList,
		TriangleList,
		TriangleStrip
	};

	enum class PolygonMode
	{
		Fill,
		Line,
		Point
	};

	enum class CullMode
	{
		Front,
		Back,
		None
	};

	enum class FrontFace
	{
		Clockwise,
		CounterClockwise
	};

	struct Rasterizer {
		PolygonMode polygonMode{ PolygonMode::Fill };
		CullMode cullMode{ CullMode::Back };
		FrontFace frontFace{ FrontFace::CounterClockwise };
	};

	enum class SampleCount
	{
		e1,
		e4,
		e16
	};

	enum class DynamicState
	{
		Viewport,
		Scissor
	};

	enum class ImageTiling
	{
		Optimal,
		Linear
	};

	enum class ResourceType :std::uint8_t
	{
		Texture,
		Buffer,
		Back
	};

	enum class ImageType :std::uint8_t
	{
		Image1D,
		Image2D,
		Image3D,
	};

	enum class ImageViewType :std::uint8_t
	{
		Texture1D,
		Texture1DArray,
		Texture2D,
		Texture2DArray,
		Texture3D,
		TextureCube,
		TextureCubeArray
	};

	enum class RHIResult :std::uint8_t {
		Success,
		Suboptimal,
		OutOfDate,
		Error
	};

	struct ColorAttachment
	{
		Format format{ Format::B8G8R8A8_SRGB };
		bool blendEnable{ false };
	};

	struct DepthAttachment
	{
		Format format{ Format::D32_SFloat };
	};

	struct ColorClearValue
	{
		// R,G,B,A
		float color[4] = { 0.0f,0.0f,0.0f,1.0f };
	};

	struct DepthClearValue
	{
		float depth = 1.0f;
	};

	enum class AttachmentLoadOp {
		Load,
		Clear,
		DontCare,
		None
	};

	enum class AttachmentStoreOp {
		Store,
		DontCare,
		None
	};

	struct ColorRenderingAttachment
	{
		TextureHandle attachment{};
		ColorClearValue clearValue{ 1.0f,1.0f,1.0f,1.0f };
		AttachmentLoadOp loadOp{ AttachmentLoadOp::Load };
		AttachmentStoreOp StoreOp{ AttachmentStoreOp::Store };
	};

	struct DepthRenderingAttachment
	{
		TextureHandle attachment{};
		DepthClearValue clearValue{ 1.0f };
		AttachmentLoadOp loadOp{ AttachmentLoadOp::Load };
		AttachmentStoreOp StoreOp{ AttachmentStoreOp::Store };
	};

	struct RenderTarget {
		ColorRenderingAttachment colorAttachment;
		DepthRenderingAttachment depthAttachment;
	};

	enum class PipelineStage :std::uint32_t
	{
		None = 0,
		VertexInput = 1u << 0,
		VertexShader = 1u << 1,
		FragmentShader = 1u << 2,
		EarlyFragmentTests = 1u << 3,
		LateFragmentTests = 1u << 4,
		ColorAttachmentOutput = 1u << 5,
		Transfer = 1u << 6,
		ComputeShader = 1u << 7,
		AllGraphics = 1u << 8,
		AllCommands = 1u << 9
	};
	constexpr PipelineStage operator|(PipelineStage a, PipelineStage b)
	{
		return static_cast<PipelineStage>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
	}
	constexpr PipelineStage operator&(PipelineStage a, PipelineStage b)
	{
		return static_cast<PipelineStage>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
	}
	constexpr bool isFlag(PipelineStage value, PipelineStage flag)
	{
		return (value & flag) != PipelineStage::None;
	}

	enum class AccessMask :std::uint32_t
	{
		None = 0,
		TransferRead = 1u << 0,
		TransferWrite = 1u << 1,
		ShaderRead = 1u << 2,
		ShaderWrite = 1u << 3,
		ColorAttachmentRead = 1u << 4,
		ColorAttachmentWrite = 1u << 5,
		DepthStencilAttachmentRead = 1u << 6,
		DepthStencilAttachmentWrite = 1u << 7
	};
	constexpr AccessMask operator|(AccessMask a, AccessMask b)
	{
		return static_cast<AccessMask>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
	}
	constexpr AccessMask operator&(AccessMask a, AccessMask b)
	{
		return static_cast<AccessMask>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
	}
	constexpr bool isFlag(AccessMask value, AccessMask flag)
	{
		return (value & flag) != AccessMask::None;
	}

	enum class ImageLayout {
		Undefined,
		General,
		ColorAttachmentOptimal,
		DepthAttachmentOptimal,
		ShaderReadOnlyOptimal,
		TransferSrcOptimal,
		TransferDstOptimal,
		PresentSrc
	};

	enum class QueueFamily {
		Graphics,
		Compute,
		Transfer,
		None
	};

	struct ImageSubresourceRange {
		std::uint32_t       baseMipLevel = 0;
		std::uint32_t       levelCount = 1;
		std::uint32_t       baseArrayLayer = 0;
		std::uint32_t       layerCount = 1;
		AspectFlags			aspectMask = AspectFlags::Color;
	};

	struct MemoryBarrier {
		PipelineStage srcPipelineStage{ PipelineStage::None };
		PipelineStage dstPipelineStage{ PipelineStage::None };
		AccessMask	  srcAccessMask{ AccessMask::None };
		AccessMask	  dstAccessMask{ AccessMask::None };
		ImageLayout   srcLayout{ ImageLayout::Undefined };
		ImageLayout   dstLayout{ ImageLayout::Undefined };
		QueueFamily   srcQueueFamily{ QueueFamily::None };
		QueueFamily   dstQueueFamily{ QueueFamily::None };
		ImageSubresourceRange subresourceRange;
	};
}
