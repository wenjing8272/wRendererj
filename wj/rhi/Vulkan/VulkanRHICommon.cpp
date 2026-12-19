#include"VulkanRHICommon.hpp"
#include<Logger.h>

namespace RHI::Vulkan {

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

	VkImageLayout userToVKImageLayout(ResourceState state)
	{
		switch (state)
		{
		case ResourceState::Undefined:
			return VK_IMAGE_LAYOUT_UNDEFINED;
		case ResourceState::RenderTarget:
			return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		case ResourceState::DepthWrite:
			return VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
		case ResourceState::DepthRead:
			return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
		case ResourceState::ShaderRead:
			return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		case ResourceState::UnorderedAccess:
			return VK_IMAGE_LAYOUT_GENERAL;
		case ResourceState::CopySrc:
			return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
		case ResourceState::CopyDst:
			return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		case ResourceState::IndirectArgs:
			WJ_LOG_ERROR("image layout: IndirectArgs is not an image state");
			return VK_IMAGE_LAYOUT_UNDEFINED;
		case ResourceState::Present:
			return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		default:
			WJ_LOG_ERROR("image layout use default: undefined");
			return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		}
	}

	VkPipelineStageFlags2 userToVKPipelineStage(ResourceState state)
	{
		switch (state)
		{
		case ResourceState::Undefined:
			return VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		case ResourceState::RenderTarget:
			return VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		case ResourceState::DepthWrite:
		case ResourceState::DepthRead:
			return VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
		case ResourceState::ShaderRead:
		case ResourceState::UnorderedAccess:
			return VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
		case ResourceState::CopySrc:
		case ResourceState::CopyDst:
			return VK_PIPELINE_STAGE_2_TRANSFER_BIT;
		case ResourceState::IndirectArgs:
			return VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
		case ResourceState::Present:
			return VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		default:
			WJ_LOG_ERROR("pipeline stage use default: none");
			return VK_PIPELINE_STAGE_2_NONE;
		}
	}

	VkAccessFlags2 userToVKAccessMask(ResourceState state)
	{
		switch (state)
		{
		case ResourceState::Undefined:
			return VK_ACCESS_2_NONE;
		case ResourceState::RenderTarget:
			return VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
		case ResourceState::DepthWrite:
			return VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		case ResourceState::DepthRead:
			return VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
		case ResourceState::ShaderRead:
			return VK_ACCESS_2_SHADER_READ_BIT;
		case ResourceState::UnorderedAccess:
			return VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
		case ResourceState::CopySrc:
			return VK_ACCESS_2_TRANSFER_READ_BIT;
		case ResourceState::CopyDst:
			return VK_ACCESS_2_TRANSFER_WRITE_BIT;
		case ResourceState::IndirectArgs:
			return VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
		case ResourceState::Present:
			return VK_ACCESS_2_NONE;
		default:
			WJ_LOG_ERROR("access mask use default: none");
			return VK_ACCESS_2_NONE;
		}
	}

	VkAttachmentLoadOp userToVK(LoadOp loadOp)
	{
		switch (loadOp)
		{
		case LoadOp::Load:
			return VK_ATTACHMENT_LOAD_OP_LOAD;
		case LoadOp::Clear:
			return VK_ATTACHMENT_LOAD_OP_CLEAR;
		case LoadOp::DontCare:
			return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		case LoadOp::None:
			return VK_ATTACHMENT_LOAD_OP_NONE;
		default:
			WJ_LOG_ERROR("load op use default: load");
			return VK_ATTACHMENT_LOAD_OP_LOAD;
		}
	}

	VkAttachmentStoreOp userToVK(StoreOp storeOp)
	{
		switch (storeOp)
		{
		case StoreOp::Store:
			return VK_ATTACHMENT_STORE_OP_STORE;
		case StoreOp::DontCare:
			return VK_ATTACHMENT_STORE_OP_DONT_CARE;
		case StoreOp::None:
			return VK_ATTACHMENT_STORE_OP_NONE;
		default:
			WJ_LOG_ERROR("store op use default: store");
			return VK_ATTACHMENT_STORE_OP_STORE;
		}
	}

	VkVertexInputRate userToVK(VertexInputRate inputRate)
	{
		switch (inputRate)
		{
		case RHI::VertexInputRate::PerVertex:
			return VK_VERTEX_INPUT_RATE_VERTEX;
		case RHI::VertexInputRate::PerInstance:
			return VK_VERTEX_INPUT_RATE_INSTANCE;
		default:
			WJ_LOG_ERROR("input rate use default mode: vertex");
			return VK_VERTEX_INPUT_RATE_VERTEX;
		}
	}

	VkShaderStageFlags userToVK(ShaderStageFlags shaderStage)
	{
		VkShaderStageFlags result{};
		if (isFlag(shaderStage, ShaderStageFlags::Vertex))result |= VK_SHADER_STAGE_VERTEX_BIT;
		if (isFlag(shaderStage, ShaderStageFlags::Fragment))result |= VK_SHADER_STAGE_FRAGMENT_BIT;
		if (isFlag(shaderStage, ShaderStageFlags::Compute))result |= VK_SHADER_STAGE_COMPUTE_BIT;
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
