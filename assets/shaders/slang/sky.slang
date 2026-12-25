[[vk::binding(0,0)]] cbuffer viewConstants : register(b0) {
  	float3 eyePos;
    float4x4 view;
    float4x4 proj;  
}

[[vk::binding(1,0)]] cbuffer cbPerObject : register(b1) {
    float4x4 world : WORLD;
}

[[vk::binding(2,0)]] TextureCube<float4> cubeTexture : register(t0);
[[vk::binding(3,0)]] SamplerState samplerCube : register(s0);

struct VS_INPUT {
	float3 vPos : POSITION;
};

struct VS_OUTPUT {
	float3 vTexCoords : TEXCOORD0;
    float4 vPosition : SV_POSITION;
};

[shader("vertex")]
VS_OUTPUT VSMain( VS_INPUT Input ) {  
    VS_OUTPUT output;
	
	float4x4 wvp = mul(proj, mul(view, world));
	float4 worldPos = mul(wvp, float4(Input.vPos, 1.f));
    output.vPosition = worldPos.xyww;
    output.vTexCoords = Input.vPos;
    return output;
}

[shader("fragment")]
float3 PSMain( VS_OUTPUT Input ) : SV_TARGET {  
    return (cubeTexture.Sample(samplerCube, Input.vTexCoords).rgb);
}