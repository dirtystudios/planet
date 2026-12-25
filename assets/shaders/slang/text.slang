[[vk::binding(1,0)]] cbuffer cbProj : register(b1) {
    float4x4 projection : PROJECTION;
    float4x4 viewCbConstant;
}

[[vk::binding(2,0)]] cbuffer cbPerObject : register(b2) {
    float3 textColor : COLOR0;
}

[[vk::binding(3,0)]] Texture2D<float> text : register(t0);
[[vk::binding(4,0)]] SamplerState textSampler : register(s0);

struct VS_INPUT {
	float3 vPos : POSITION0;
	float2 vTex : TEXCOORD0;
};

struct VS_OUTPUT {
	float2 vTexCoords : TEXCOORD0;
    float4 vPosition : SV_POSITION;
};

[shader("vertex")]
VS_OUTPUT VSMain( VS_INPUT Input ) {  
    VS_OUTPUT output;
    output.vPosition = mul(mul(projection, viewCbConstant), float4(Input.vPos.xyz, 1.0));
    output.vTexCoords = Input.vTex;
    return output;
}

[shader("fragment")]
float4 PSMain( VS_OUTPUT Input ) : SV_TARGET {  

	float alpha = text.Sample(textSampler, Input.vTexCoords);
	float4 color = float4(textColor, alpha);
    return color;
}