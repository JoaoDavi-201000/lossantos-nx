#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=1
#extension GL_ARB_bindless_texture : require
#define dkh(t, s) uvec2(uint(t) | (uint(s) << 20u), 0u)

layout(std140, binding = 5) uniform _1028_3305
{
    vec4 dk_rect;
    ivec2 _m0;
    vec2 _m1;
    uint dk_texture;
    uint dk_sampler;
} _3305;


layout(location = 0) out vec4 _5312;

void main()
{
    _5312 = vec4(textureLod(sampler2D(dkh(_3305.dk_texture, _3305.dk_sampler)), (vec2(uvec2(ivec2(gl_FragCoord.xy) - _3305._m0)) + vec2(0.5)) * _3305._m1, 0.0).xyz, 1.0);
}

