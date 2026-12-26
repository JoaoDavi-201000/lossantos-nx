#version 460
// banjo-dk ubo=0x0 ssbo=0x0 tex=0

layout(location = 0) out vec2 out_var_TEXCOORD0;

void main()
{
    vec2 _27 = vec2(float((uint(gl_VertexID) << 1u) & 2u), float(uint(gl_VertexID) & 2u));
    vec2 _29 = (_27 * 2.0) - vec2(1.0);
    vec4 _32 = vec4(_29, 0.0, 1.0);
    _32.y = -_29.y;
    gl_Position = _32;
    out_var_TEXCOORD0 = _27;
}

