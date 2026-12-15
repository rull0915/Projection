#include "BasicShader.hlsli"
#include "InputStructure.hlsli"

///< 10番以降にすることでマテリアルによるシリアライズ対象から外す
Texture2D sprite : register(t11);
SamplerState spriteSampler : register(s11);

float4 main(PS_Input input) : SV_TARGET
{
    float2 uv = input.position.xy / window.size;
    uv.x = 1.0f - uv.x;
    
    float4 baseColor = sprite.Sample(spriteSampler, uv);
    
    return baseColor;
}
