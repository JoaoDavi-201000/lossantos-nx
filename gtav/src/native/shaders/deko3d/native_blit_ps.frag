#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=1
#extension GL_ARB_bindless_texture : require
#define dkh(t, s) uvec2(uint(t) | (uint(s) << 20u), 0u)

layout(std140, binding = 5) uniform type_ConstantBuffer_PushConstants
{
    uint TextureIndex;
    uint SamplerIndex;
    ivec2 SourceMinusDest;
    float Scale;
    uint Mode;
} g_Push;


layout(location = 0) in vec2 in_var_TEXCOORD0;
layout(location = 0) out vec4 out_var_SV_Target;

void main()
{
    out_var_SV_Target = vec4(textureLod(sampler2D(dkh(g_Push.TextureIndex, g_Push.SamplerIndex)), in_var_TEXCOORD0, 0.0).xyz, 1.0);
}

