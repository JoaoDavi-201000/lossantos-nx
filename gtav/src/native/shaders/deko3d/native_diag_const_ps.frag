#version 460
// banjo-dk ubo=0x0 ssbo=0x0 tex=0

layout(location = 0) out vec4 out_var_SV_Target0;
layout(location = 1) out vec4 out_var_SV_Target1;
layout(location = 2) out vec4 out_var_SV_Target2;
layout(location = 3) out vec4 out_var_SV_Target3;

void main()
{
    out_var_SV_Target0 = vec4(0.5, 0.5, 0.5, 1.0);
    out_var_SV_Target1 = vec4(0.5, 0.5, 0.5, 1.0);
    out_var_SV_Target2 = vec4(0.5, 0.5, 0.5, 1.0);
    out_var_SV_Target3 = vec4(0.5, 0.5, 0.5, 1.0);
}

