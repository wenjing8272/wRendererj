import Common;

[shader("vertex")]
VSOutput mainVert(VSInput input)
{
	VSOutput output;
	output.position = mul(ub.projectionMatrix,mul(ub.viewMatrix,float4(input.inPosition,1.0)));
	output.normal = input.inNormal;
	output.uv = input.inUV;
	return output;
}

[shader("fragment")]
float4 mainFrag(VSOutput inFrag):SV_Target
{
	float3 albedo = gTextures[0].Sample(gSamplers[0],inFrag.uv).rgb;
	return float4(albedo,1.0f);
}
