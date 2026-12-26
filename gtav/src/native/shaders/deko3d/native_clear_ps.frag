#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=0

layout(std140, binding = 5) uniform Push
{
    vec4 Color;
} g_Push;

layout(location = 0) out vec4 o0;
layout(location = 1) out vec4 o1;
layout(location = 2) out vec4 o2;
layout(location = 3) out vec4 o3;

void main()
{
    o0 = g_Push.Color;
    o1 = g_Push.Color;
    o2 = g_Push.Color;
    o3 = g_Push.Color;
}

