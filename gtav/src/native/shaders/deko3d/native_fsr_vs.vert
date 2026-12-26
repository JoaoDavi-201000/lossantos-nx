#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=0

layout(std140, binding = 5) uniform _1030_3305
{
    vec2 _m0;
    vec2 _m1;
} _3305;

void main()
{
    gl_Position = vec4(_3305._m0 + (vec2((uvec2(uint(gl_VertexID)) >> uvec2(0u, 1u)) & uvec2(1u)) * _3305._m1), 0.0, 1.0);
}

