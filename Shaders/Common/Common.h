#pragma once

#define PI 3.1415926
#define MAX_SAMPLES 64
#define MAX_TEXTURES 1080

#define Alignas 
#ifdef __cplusplus  //main.cpp里面先include<SceneManager.h>，在include<Common.h>，会把cstdint和glm引到用一个翻译单元，这里没有include，cstdint和glm
#define Alignas alignas(16)
	using float4x4 = glm::mat4x4;
	using uint32_t = std::uint32_t;
	using float4 = glm::vec4;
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

struct Alignas Material {
	float4x4 baseColorFactor;
	float metallicFactor;
	float roughnessFactor;
	uint32_t baseColorTexIndex;
	uint32_t metallicRoughnessTexIndex;
	uint32_t normalTexIndex;
	uint32_t aoTexIndex;
};

