#include "uniforms.hlsli"
#include "lighting.hlsli"
#include "utils.hlsli"

Texture2D<float4> basemap_texture : register(t0, FRAGMENT_TEXTURE_SPACE);
SamplerState basemap_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

cbuffer FrameUniforms : register(FRAME_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Frame frame;
}

cbuffer LightUniforms : register(LIGHT_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Lights lights;
}

cbuffer MateriealUniforms : register(MATERIAL_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Material material;
}
 
struct Input
{
    float2 texcoord : TEXCOORD0;
    float4 position : SV_Position;
};

float4 main(Input input) : SV_Target0
{
    float2 uv = input.texcoord;
    //warp
    if(material.iparams[0] & WAVE)
        uv.y = uv.y + sin(uv.x * 20 + frame.time) * 0.05; // Animate the texture coordinates over time)
   
    float3 color = basemap_texture.Sample(basemap_sampler, uv).rgb;
   
    if(material.iparams[0] & INVERT)
        color = float3(1, 1, 1) - color; // Invert the color)
    
    // Convert to grayscale using luminance formula
    if(material.iparams[0] & GRAYSCALE)
    color = dot(color, float3(0.299, 0.587, 0.114)); 
    
    // Saturation
    if (material.iparams[0] & SATURATION)
    {
        float grayscale = dot(color, float3(0.299, 0.587, 0.114));
        float saturation = material.params[0];

        color = lerp(grayscale.xxx, color, saturation);
    }
    
    // Tint
    if (material.iparams[0] & TINT)
        color *= material.baseColor.rgb; 
    // Brighten
    //if (material.iparams[0] & BRIGHTEN)
        color *= material.params[1];
    
    // scanline: darken one row of pixels out of every 3
    if (material.iparams[0] & SCANLINE)
        if (fmod(input.position.y, 3.0) < 1.0) color *= 0.5;
    
    // vignette: darker the farther from the center
    if(material.iparams[0] & VIGNETTE)
    {
        float d = distance(uv, float2(0.5, 0.5));
        color *= 1.0 - smoothstep(0.3, 0.8, d);
    }
    
    // posterize: round each channel to a few levels
    if(material.iparams[0] & POSTERIZE)
    {
        float levels = max(2.0, material.params[2]);
        color = floor(color * (levels - 1.0) + 0.5) / (levels - 1.0);
    }
    
    // pixelate: snap the uv to a 100 x 100 grid of blocks
    if(material.iparams[0] & PIXELATE)
    {
        uv = floor(uv * 300.0) / 300.0;
        color = basemap_texture.Sample(basemap_sampler, uv).rgb;
    }
    
    //grain
    if(material.iparams[0] & GRAIN)
    {
        float noise = Random(input.position.xy + frame.time);
        color += (noise - 0.5) * 0.25; // Add noise to the color, scaled to a range of [-0.125, 0.125]
    }
    
    return float4(color, 1.0);

}