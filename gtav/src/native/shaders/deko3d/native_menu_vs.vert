#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=0 vin=0,1,2

layout(std140, binding = 5) uniform type_ConstantBuffer_PushConstants
{
    uvec2 Unused;
    uint TextureIndex;
    uint SamplerIndex;
    vec2 InvHalfSize;
} g_Push;

layout(location = 0) in vec2 in_var_POSITION;
layout(location = 1) in vec2 in_var_TEXCOORD0;
layout(location = 2) in vec4 in_var_COLOR0;
layout(location = 0) out vec2 out_var_TEXCOORD0;
layout(location = 1) out vec4 out_var_COLOR0;

void main()
{
    vec2 _35 = (in_var_POSITION * g_Push.InvHalfSize) - vec2(1.0);
    vec4 _38 = vec4(_35, 0.0, 1.0);
    _38.y = -_35.y;
    gl_Position = _38;
    out_var_TEXCOORD0 = in_var_TEXCOORD0;
    out_var_COLOR0 = in_var_COLOR0;
}

