#pragma once
#include"RHITypes.h"

#include<cstdint>


namespace RHI {
	//push 
	constexpr PushConstantRange inPushConstantRange{
		.stages = ShaderStageFlags::Vertex | ShaderStageFlags::Fragment,
		.offset = 0,
		.size = 128
	};
	//frame in flight number
	constexpr std::uint32_t MAX_FRAMES_IN_FLIGHT = 2;

	//setFrame is used for per frame resources, such as camera buffer, light buffer, etc.
	constexpr std::uint32_t setFrame{0};
	//frame binding num
	constexpr std::uint32_t frameBindingNum{ 1 };

	//setBindless is resources table per frame no change, such as textures, samplers, etc.
	constexpr std::uint32_t setBindless{ 1 };

	//ubo binding
	constexpr std::uint32_t frameBinding{ 0 };

	//bindless binding 0
	constexpr std::uint32_t samplerBinding{ 0 };
	//bindless binding 1
	constexpr std::uint32_t textureBinding{ 1 };
	//bindless binding 2
	constexpr std::uint32_t materialBinding{ 2 };
	//bindless binding number
	constexpr std::size_t bindlessNum{ 3 };
	
	//maximum number of samplers
	constexpr std::uint32_t MAX_SAMPLERS = 64;

	//maximum number of textures
	constexpr std::uint32_t MAX_TEXTURES = 1024;

}
