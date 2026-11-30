#define PI 3.1415926
#define MAX_SAMPLES 64
#define MAX_TEXTURES 1080

struct VSInput
{
	[[vk::location(0)]]float3 inPosition;
	[[vk::location(1)]]float3 inNormal;
	[[vk::location(2)]]float2 inUV;
}

struct VSOutput
{
	float4 position:SV_Position;
	float3 normal;
	float2 uv;
}