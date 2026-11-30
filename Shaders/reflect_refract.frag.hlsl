#include "uniforms.hlsli"
#include "lighting.hlsli"

TextureCube<float4> cubemap_texture : register(t0, FRAGMENT_TEXTURE_SPACE);

SamplerState cubemap_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

cbuffer MaterialUniforms : register(MATERIAL_SLOT, FRAGMENT_UNIFORM_SPACE){Material material;};

struct Input
{
    float3 reflection_dir : TEXCOORD0;
    float3 refraction_dir : TEXCOORD1;
};

float4 main(Input input) : SV_Target0
{
    float3 reflect_color = cubemap_texture.Sample( cubemap_sampler, normalize(input.reflection_dir) ).rgb;
    float3 refract_color = cubemap_texture.Sample( cubemap_sampler, normalize(input.refraction_dir) ).rgb;
    float3 color = lerp( reflect_color, refract_color, material.interpolation);

    return float4(color, 1.0f);
}
