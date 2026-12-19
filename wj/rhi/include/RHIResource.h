#pragma once
#include"RHITypes.h"

namespace RHI {

	struct TextureResource
	{
		ImageType dimension{ ImageType::Image2D };

		ImageTiling tiling{ ImageTiling::Optimal };

		ImageViewType viewType{ ImageViewType::Texture2D };

		TextureUsage usage{ TextureUsage::Sampled };

		MemoryProperty property{ MemoryProperty::DeviceLocal };

		Format format{ Format::R8G8B8A8_SRGB };

		AspectFlags aspect{ AspectFlags::Color };

		SampleCount sample{ SampleCount::e1 };

		std::uint32_t numMip{ 1 };

		std::uint32_t numLayer{ 1 };

		Extent2D extent{ 1,1 };

		std::uint32_t depth{ 1 };

		Offset2D offset{};

		std::uint64_t bufferOffset{ 0 };

		const char* debugName{ "texture" };
	};

	struct SamplerResource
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
		float maxLod{ 1000.0f };   // VK_LOD_CLAMP_NONE

		BorderColor borderColor{ BorderColor::OpaqueBlack };
		bool unnormalizedCoordinates{ false };

		const char* debugName{ "sampler" };
	};

	struct BufferResource
	{
		std::uint64_t size{ 0 };

		BufferUsage usage{ BufferUsage::None };

		MemoryProperty property{ MemoryProperty::DeviceLocal };

		const char* debugName = "";
	};

	struct UniformBufferResource :BufferResource
	{
		void* mapped{ nullptr };
	};

	struct GraphicsPipeline
	{
		const char* vertexName = "vertMain";
		const char* fragmentName = "fragMain";
		std::filesystem::path shaderFile = "";
		const std::vector<VertexBinding> vertexBinding;
		const std::vector<VertexAttribute> vertexAttribute;
		PrimitiveTopology primitiveTopology{ PrimitiveTopology::TriangleList };
		Rasterizer rasterizer;
		bool depthBiasEnable{ false };
		SampleCount sampleCount{ SampleCount::e1 };
		const std::vector<DynamicState> dynamicStates;
		Format colorFormat{ Format::B8G8R8A8_SRGB };
		bool isBlend{ true };
		Format depthFormat{ Format::D32_SFloat };
		const char* debugName = "graphicsPipeline";
	};

	struct ComputePipeline {
		const char* vertexName = "vertMain";
		const char* fragmentName = "fragMain";
		std::filesystem::path shaderFile = "";
		const char* debugName = "";
	};
}
