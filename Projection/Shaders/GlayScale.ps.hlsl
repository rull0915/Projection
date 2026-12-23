Texture2D<float4> Texture : register(t0);
SamplerState TextureSampler : register(s0);

// グレースケール変換
float3 ToGrayscale(float3 color)
{
    // 輝度を計算
    float gray = dot(
        color,
        float3(0.2126f, 0.7152f, 0.0722f)
    );

    return gray.xxx;
}

// Pixel Shader
float4 main(
    float4 color : COLOR0,
    float2 texCoord : TEXCOORD0
) : SV_Target0
{
    // テクスチャカラーを取得
    float4 texColor = Texture.Sample(TextureSampler, texCoord);

    // 頂点カラーと乗算
    float4 result = texColor * color;

    // グレースケール変換
    result.rgb = ToGrayscale(result.rgb);

    return result;
}
