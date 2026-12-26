#version 460
// banjo-dk ubo=0x0 ssbo=0x0 tex=0

void main()
{
    vec2 uv = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    gl_Position = vec4((uv * 2.0) - vec2(1.0), 0.0, 1.0);
}

