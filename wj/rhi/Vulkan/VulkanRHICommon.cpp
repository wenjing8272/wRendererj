#include"VulkanRHICommon.hpp"
#include<Logger.h>

namespace RHI::Vulkan {
	VkBufferUsageFlags userToVK(BufferUsage bufferUsage)
	{
		VkBufferUsageFlags result{};
		
		if (isFlag(bufferUsage, BufferUsage::VertexBuffer))result |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
		if (isFlag(bufferUsage, BufferUsage::IndexBuffer))result |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
		if (isFlag(bufferUsage, BufferUsage::UniformBuffer))result |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		if (isFlag(bufferUsage, BufferUsage::StorageBuffer))result |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
		if (isFlag(bufferUsage, BufferUsage::TransferSrc))result |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
		if (isFlag(bufferUsage, BufferUsage::TransferDst))result |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;

		return result;
	}
	VkImageUsageFlags userToVK(TextureUsage textureUsage)
	{
		VkImageUsageFlags result{};
		if (isFlag(textureUsage, TextureUsage::Sampled))result |= VK_IMAGE_USAGE_SAMPLED_BIT;
		if (isFlag(textureUsage, TextureUsage::ColorAttachment))result |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		if (isFlag(textureUsage, TextureUsage::DepthAttachment))result |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		if (isFlag(textureUsage, TextureUsage::Storage))result |= VK_IMAGE_USAGE_STORAGE_BIT;
		if (isFlag(textureUsage, TextureUsage::TransferSrc))result |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
		if (isFlag(textureUsage, TextureUsage::TransferDst))result |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		return result;
	}

	VkImageAspectFlags userToVK(AspectFlags aspectFlags)
	{
		VkImageAspectFlags result{};
		if (isFlag(aspectFlags, AspectFlags::Color))result |= VK_IMAGE_ASPECT_COLOR_BIT;
		if (isFlag(aspectFlags, AspectFlags::Depth))result |= VK_IMAGE_ASPECT_DEPTH_BIT;
		if (isFlag(aspectFlags, AspectFlags::Stencil))result |= VK_IMAGE_ASPECT_STENCIL_BIT;
		return result;
	}

	VkShaderStageFlags userToVK(ShaderStage shaderStage)
	{
		VkShaderStageFlags result{};
		if (isFlag(shaderStage, ShaderStage::Vertex))result |= VK_SHADER_STAGE_VERTEX_BIT;
		if (isFlag(shaderStage, ShaderStage::Fragment))result |= VK_SHADER_STAGE_FRAGMENT_BIT;
		if (isFlag(shaderStage, ShaderStage::Compute))result |= VK_SHADER_STAGE_COMPUTE_BIT;
		return result;
	}

	VkMemoryPropertyFlags userToVK(MemoryProperty memoryProperty)
	{
		switch (memoryProperty)
		{
		case MemoryProperty::HostVisible:
			return VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
		case MemoryProperty::DeviceLocal:
			return VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		default:
			WJ_LOG_ERROR("memory property use default: device local");
			return VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		}
	}
	VkFormat userToVK(Format format)
	{
		switch (format)
		{
		case Format::R8G8B8A8_UNorm:
			return VK_FORMAT_R8G8B8A8_UNORM;
		case Format::R8G8B8A8_SRGB:
			return VK_FORMAT_R8G8B8A8_SRGB;
		case Format::B8G8R8A8_UNorm:
			return VK_FORMAT_B8G8R8A8_UNORM;
		case Format::B8G8R8A8_SRGB:
			return VK_FORMAT_B8G8R8A8_SRGB;
		case Format::R16G16B16A16_SFloat:
			return VK_FORMAT_R16G16B16A16_SFLOAT;
		case Format::R32G32B32A32_SFloat:
			return VK_FORMAT_R32G32B32A32_SFLOAT;
		case Format::R8G8_UNorm:
			return VK_FORMAT_R8G8_UNORM;
		case Format::D32_SFloat:
			return VK_FORMAT_D32_SFLOAT;
		case Format::Undefined:
			return VK_FORMAT_UNDEFINED;
        case Format::R32G32_SFloat:
            return VK_FORMAT_R32G32_SFLOAT;
        case Format::R32G32B32_SFloat:
            return VK_FORMAT_R32G32B32_SFLOAT;
		default:
			WJ_LOG_ERROR("format use default: R8G8B8A8_SRGB");
			return VK_FORMAT_R8G8B8A8_SRGB;
		}
	}
	Format vkToUserFormat(VkFormat format)
	{
		switch (format)
		{
		case VK_FORMAT_R8G8B8A8_UNORM:
			return Format::R8G8B8A8_UNorm;
		case VK_FORMAT_R8G8B8A8_SRGB:
			return Format::R8G8B8A8_SRGB;
		case VK_FORMAT_B8G8R8A8_UNORM:
			return Format::B8G8R8A8_UNorm;
		case VK_FORMAT_B8G8R8A8_SRGB:
			return Format::B8G8R8A8_SRGB;
		case VK_FORMAT_R16G16B16A16_SFLOAT:
			return Format::R16G16B16A16_SFloat;
		case VK_FORMAT_R32G32B32A32_SFLOAT:
			return Format::R32G32B32A32_SFloat;
		case VK_FORMAT_R8G8_UNORM:
			return Format::R8G8_UNorm;
		case VK_FORMAT_D32_SFLOAT:
			return Format::D32_SFloat;
		case VK_FORMAT_R32G32_SFLOAT:
			return Format::R32G32_SFloat;
		case VK_FORMAT_R32G32B32_SFLOAT:
			return Format::R32G32B32_SFloat;
		default:
			WJ_LOG_FATAL("vkToUserFormat: unsupported swapchain format {}", static_cast<int>(format));
			return Format::Undefined;
		}
	}
	VkPrimitiveTopology userToVK(PrimitiveTopology topology)
	{
		switch (topology)
		{
		case PrimitiveTopology::LineList:
			return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
		case PrimitiveTopology::TriangleList:
			return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		case PrimitiveTopology::TriangleStrip:
			return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
		default:
			WJ_LOG_ERROR("primitive topology use default: triangle list");
			return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		}
	}
	VkDynamicState userToVK(DynamicState dynamic)
	{
		switch (dynamic)
		{
		case DynamicState::Viewport:
			return VK_DYNAMIC_STATE_VIEWPORT;
		case DynamicState::Scissor:
			return VK_DYNAMIC_STATE_SCISSOR;
		default:
			WJ_LOG_ERROR("dynamic state use default: viewport");
			return VK_DYNAMIC_STATE_VIEWPORT;
		}
	}
	VkCullModeFlags userToVK(CullMode cullMode)
	{
		switch (cullMode)
		{
		case CullMode::Front:
			return VK_CULL_MODE_FRONT_BIT;
		case CullMode::Back:
			return VK_CULL_MODE_BACK_BIT;
		case CullMode::None:
			return VK_CULL_MODE_NONE;
		default:
			WJ_LOG_ERROR("cull mode use default: back");
			return VK_CULL_MODE_BACK_BIT;
		}
	}
	VkFrontFace userToVK(FrontFace frontFace)
	{
		switch (frontFace)
		{
		case FrontFace::Clockwise:
			return VK_FRONT_FACE_CLOCKWISE;
		case FrontFace::CounterClockwise:
			return VK_FRONT_FACE_COUNTER_CLOCKWISE;
		default:
			WJ_LOG_ERROR("front face use default: clockwise");
			return VK_FRONT_FACE_CLOCKWISE;
		}
	}
	VkSampleCountFlagBits userToVK(SampleCount sampleCount)
	{
		switch (sampleCount)
		{
		case SampleCount::e1:
			return VK_SAMPLE_COUNT_1_BIT;
		case SampleCount::e4:
			return VK_SAMPLE_COUNT_4_BIT;
		case SampleCount::e16:
			return VK_SAMPLE_COUNT_16_BIT;
		default:
			WJ_LOG_ERROR("sample count use default: 1");
			return VK_SAMPLE_COUNT_1_BIT;
		}
	}
	VkFilter userToVK(Filter filter)
	{
		switch (filter)
		{
		case Filter::Nearest:
			return VK_FILTER_NEAREST;
		case Filter::Linear:
			return VK_FILTER_LINEAR;
		default:
			WJ_LOG_ERROR("filter use default: linear");
			return VK_FILTER_LINEAR;
		}
	}
	VkSamplerMipmapMode userToVK(SamplerMipmapMode mipmapMode)
	{
		switch (mipmapMode)
		{
		case SamplerMipmapMode::Nearest:
			return VK_SAMPLER_MIPMAP_MODE_NEAREST;
		case SamplerMipmapMode::Linear:
			return VK_SAMPLER_MIPMAP_MODE_LINEAR;
		default:
			WJ_LOG_ERROR("sampler mipmap mode use default: linear");
			return VK_SAMPLER_MIPMAP_MODE_LINEAR;
		}
	}
	VkSamplerAddressMode userToVK(SamplerAddressMode addressMode)
	{
		switch (addressMode)
		{
		case SamplerAddressMode::Repeat:
			return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		case SamplerAddressMode::MirroredRepeat:
			return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
		case SamplerAddressMode::ClampToEdge:
			return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		case SamplerAddressMode::ClampToBorder:
			return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		case SamplerAddressMode::MirrorClampToEdge:
			return VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE;
		default:
			WJ_LOG_ERROR("sampler address mode use default: repeat");
			return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		}
	}
	VkCompareOp userToVK(CompareOp compareOp)
	{
		switch (compareOp)
		{
		case CompareOp::Never:
			return VK_COMPARE_OP_NEVER;
		case CompareOp::Less:
			return VK_COMPARE_OP_LESS;
		case CompareOp::Equal:
			return VK_COMPARE_OP_EQUAL;
		case CompareOp::LessOrEqual:
			return VK_COMPARE_OP_LESS_OR_EQUAL;
		case CompareOp::Greater:
			return VK_COMPARE_OP_GREATER;
		case CompareOp::NotEqual:
			return VK_COMPARE_OP_NOT_EQUAL;
		case CompareOp::GreaterOrEqual:
			return VK_COMPARE_OP_GREATER_OR_EQUAL;
		case CompareOp::Always:
			return VK_COMPARE_OP_ALWAYS;
		default:
			WJ_LOG_ERROR("compare op use default: less or equal");
			return VK_COMPARE_OP_LESS_OR_EQUAL;
		}
	}
	VkBorderColor userToVK(BorderColor borderColor)
	{
		switch (borderColor)
		{
		case BorderColor::TransparentBlack:
			return VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
		case BorderColor::OpaqueBlack:
			return VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
		case BorderColor::OpaqueWhite:
			return VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
		default:
			WJ_LOG_ERROR("border color use default: opaque black");
			return VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
		}
	}

	VkImageTiling userToVK(ImageTiling tiling)
	{
		switch (tiling)
		{
		case ImageTiling::Optimal:
			return VK_IMAGE_TILING_OPTIMAL;
		case ImageTiling::Linear:
			return VK_IMAGE_TILING_LINEAR;
		default:
			WJ_LOG_ERROR("image tiling use default: optimal");
			return VK_IMAGE_TILING_OPTIMAL;
		}
	}

	VkImageType userToVK(ImageType imageType)
	{
		switch (imageType)
		{
		case ImageType::Image1D:
			return VK_IMAGE_TYPE_1D;
		case ImageType::Image2D:
			return VK_IMAGE_TYPE_2D;
		case ImageType::Image3D:
			return VK_IMAGE_TYPE_3D;
		default:
			WJ_LOG_ERROR("image type use default: 2d");
			return VK_IMAGE_TYPE_2D;
		}
	}

	VkImageViewType userToVK(ImageViewType viewType)
	{
		switch (viewType)
		{
		case ImageViewType::Texture1D:
			return VK_IMAGE_VIEW_TYPE_1D;
		case ImageViewType::Texture1DArray:
			return VK_IMAGE_VIEW_TYPE_1D_ARRAY;
		case ImageViewType::Texture2D:
			return VK_IMAGE_VIEW_TYPE_2D;
		case ImageViewType::Texture2DArray:
			return VK_IMAGE_VIEW_TYPE_2D_ARRAY;
		case ImageViewType::Texture3D:
			return VK_IMAGE_VIEW_TYPE_3D;
		case ImageViewType::TextureCube:
			return VK_IMAGE_VIEW_TYPE_CUBE;
		default:
			WJ_LOG_ERROR("image view type use default: 2d");
			return VK_IMAGE_VIEW_TYPE_2D;
		}
	}

	VkBool32 userBoolToVK(bool user)
	{
		if (user)return VK_TRUE;
		return VK_FALSE;
	}
}
