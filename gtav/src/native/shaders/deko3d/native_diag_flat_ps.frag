#version 460
// banjo-dk ubo=0x0 ssbo=0x0 tex=0

layout(location = 0) out vec4 out_var_SV_Target0;

void main()
{
    float _23 = 0.550000011920928955078125 + (float((uint(gl_PrimitiveID) * 2654435761u) >> 24u) * 0.001764705986715853214263916015625);
    out_var_SV_Target0 = vec4(_23, 0.0, _23, 1.0);
}

