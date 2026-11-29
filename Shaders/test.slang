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

[shader("vertex")]
VSOutput mainVert(VSInput input)
{
	VSOutput output;
	output.position = float4(input.inPosition,1.0);
	output.normal = input.inNormal;
	output.uv = input.inUV;
	return output;
}

[shader("fragment")]
float4 mainFrag(VSOutput inFrag):SV_Target
{
	float3 n = normalize(inFrag.normal);
	return float4(1.0,0.0,1.0,1.0);
}
