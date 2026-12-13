#include "Common.h"

#define PI 3.1415926
#define MAX_SAMPLERS 64
#define MAX_TEXTURES 1024

struct VSInput
{
	[[vk::location(0)]]float3 inPosition;
	[[vk::location(1)]]float3 inNormal;
	[[vk::location(2)]]float2 inUV;
};

struct VSOutput
{
	float4 position:SV_Position;
	float3 normal;
	float2 uv;
};

struct ss
{
	float4 position;
}

[[vk::push_constant]]ConstantBuffer<PushConstant> pc;

[[vk::binding(0, 0)]]ConstantBuffer<UniformBuffer> ub;

[[vk::binding(0,1)]]SamplerState gSamplers[MAX_SAMPLERS];

[[vk::binding(1,1)]]Texture2D gTextures[MAX_TEXTURES];

[[vk::binding(2,1)]]StructuredBuffer<Material> gMaterials;