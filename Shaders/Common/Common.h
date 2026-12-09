#pragma once

#define PI 3.1415926
#define MAX_SAMPLES 64
#define MAX_TEXTURES 1080

#ifdef __cplusplus  
#define ALIGNAS(x) alignas(x)
#include<cstdint>
#include<glm/glm.hpp>
	using float4x4 = glm::mat4x4;
	using uint32_t = std::uint32_t;
	using float4 = glm::vec4;
#else
#define ALIGNAS(x)
#endif // __cplusplus

struct PushConstant
{
	float4x4 modelMatrix;
	uint32_t materialIndex;
};

struct UniformBuffer
{
	float4x4 viewMatrix;
	float4x4 projectionMatrix;
	float4 cameraPosition;
};

struct ALIGNAS(16) Material {
	float4x4 baseColorFactor;
	float metallicFactor;
	float roughnessFactor;
	uint32_t baseColorTexIndex;
	uint32_t metallicRoughnessTexIndex;
	uint32_t normalTexIndex;
	uint32_t aoTexIndex;
};

