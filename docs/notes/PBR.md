
**Shader Code**: 

```
[shader("vertex")]
VSOutput mainVert(VSInput input)
{
	VSOutput output;
	float4 worldPosition = mul(pc.modelMatrix, float4(input.inPosition, 1.0));
	output.position = mul(ub.projectionMatrix, mul(ub.viewMatrix, worldPosition));
	output.worldPosition = worldPosition.xyz;
	output.worldNormal = mul(pc.modelMatrix, float4(input.inNormal, 0.0)).xyz;
	output.uv = input.inUV;
	return output;
}

[shader("fragment")]
float4 mainFrag(VSOutput inFrag) : SV_Target
{
	// 导数必须在统一控制流里取
	float3 dpdx = ddx(inFrag.worldPosition);
	float3 dpdy = ddy(inFrag.worldPosition);
	float2 duvdx = ddx(inFrag.uv);
	float2 duvdy = ddy(inFrag.uv);

	Material m = gMaterials[pc.materialIndex];

	float4 baseColor = m.baseColorFactor;
	if (m.baseColorTexIndex != INVALID_TEXTURE_INDEX)
	{
		baseColor *= gTextures[m.baseColorTexIndex].Sample(gSamplers[0], inFrag.uv);
	}

	float metallic = m.metallicFactor;
	float roughness = m.roughnessFactor;
	if (m.metallicRoughnessTexIndex != INVALID_TEXTURE_INDEX)
	{
		float4 mr = gTextures[m.metallicRoughnessTexIndex].Sample(gSamplers[0], inFrag.uv);
		roughness *= mr.g;
		metallic *= mr.b;
	}
	metallic = clamp(metallic, 0.0, 1.0);
	roughness = clamp(roughness, 0.05, 1.0);

	float ao = 1.0;
	if (m.aoTexIndex != INVALID_TEXTURE_INDEX)
	{
		ao = gTextures[m.aoTexIndex].Sample(gSamplers[0], inFrag.uv).r;
	}

	float3 N = normalize(inFrag.worldNormal);
	if (m.normalTexIndex != INVALID_TEXTURE_INDEX)
	{
		float3 tangentNormal = gTextures[m.normalTexIndex].Sample(gSamplers[0], inFrag.uv).xyz * 2.0 - 1.0;
		float3 T = normalize(dpdx * duvdy.y - dpdy * duvdx.y);
		T = normalize(T - N * dot(N, T));
		float3 bitangentDerived = dpdy * duvdx.x - dpdx * duvdy.x;
		float3 Braw = cross(N, T);
		float handedness = dot(Braw, bitangentDerived) < 0.0 ? -1.0 : 1.0;
		float3 B = normalize(Braw) * handedness;
		float3x3 TBN = float3x3(T, B, N);
		N = normalize(mul(tangentNormal, TBN));
	}

	float3 V = normalize(ub.cameraPosition.xyz - inFrag.worldPosition);
	float3 L = normalize(ub.lightDirection.xyz);
	float3 H = normalize(V + L);

	float NdotL = max(dot(N, L), 0.0);
	float NdotV = max(dot(N, V), 1e-4);
	float NdotH = max(dot(N, H), 0.0);
	float VdotH = max(dot(V, H), 0.0);

	float a = roughness * roughness;
	float a2 = a * a;
	float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;
	float D = a2 / (PI * denom * denom);

	float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
	float G = (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));

	float3 F0 = lerp(float3(0.04, 0.04, 0.04), baseColor.rgb, metallic);
	float3 F = F0 + (1.0 - F0) * pow(1.0 - VdotH, 5.0);

	float3 specular = D * G * F / max(4.0 * NdotV * NdotL, 1e-4);
	float3 kD = (1.0 - F) * (1.0 - metallic);

	float3 radiance = ub.lightColor.rgb * ub.lightDirection.w;
	float3 Lo = (kD * baseColor.rgb / PI + specular) * radiance * NdotL;
	float3 ambient = ub.ambientColor.rgb * ub.ambientColor.w * baseColor.rgb * ao;

	return float4(Lo + ambient, baseColor.a);

```