#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=1
#extension GL_ARB_bindless_texture : require
#define dkh(t, s) uvec2(uint(t) | (uint(s) << 20u), 0u)

layout(std140, binding = 5) uniform type_ConstantBuffer_PushConstants
{
    uvec2 Unused;
    uint TextureIndex;
    uint SamplerIndex;
    vec2 InvHalfSize;
} g_Push;


layout(location = 0) in vec2 in_var_TEXCOORD0;
layout(location = 1) in vec4 in_var_COLOR0;
layout(location = 0) out vec4 out_var_SV_Target;

void main()
{
    out_var_SV_Target = in_var_COLOR0 * textureLod(sampler2D(dkh(g_Push.TextureIndex, g_Push.SamplerIndex)), in_var_TEXCOORD0, 0.0);
}

