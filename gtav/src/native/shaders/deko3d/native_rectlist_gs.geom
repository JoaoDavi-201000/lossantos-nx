#version 460
// banjo-dk ubo=0x0 ssbo=0x0 tex=0
layout(triangles) in;
layout(max_vertices = 4, triangle_strip) out;

layout(location = 0) in vec4 in_var_TEXCOORD0[3][16];
layout(location = 16) in vec4 in_var_COLOR0[3][2];
layout(location = 0) out vec4 out_var_TEXCOORD0[16];
layout(location = 16) out vec4 out_var_COLOR0[2];

void main()
{
    vec4 _35_unrolled[3];
    for (int i = 0; i < int(3); i++)
    {
        _35_unrolled[i] = gl_in[i].gl_Position;
    }
    do
    {
        bool _57;
        if (!(!(_35_unrolled[0].w > 0.0)))
        {
            _57 = any(isnan(_35_unrolled[0]));
        }
        else
        {
            _57 = true;
        }
        bool _63;
        if (!_57)
        {
            _63 = any(isinf(_35_unrolled[0]));
        }
        else
        {
            _63 = true;
        }
        bool _82;
        if (!_63)
        {
            bool _75;
            if (!(!(_35_unrolled[1].w > 0.0)))
            {
                _75 = any(isnan(_35_unrolled[1]));
            }
            else
            {
                _75 = true;
            }
            bool _81;
            if (!_75)
            {
                _81 = any(isinf(_35_unrolled[1]));
            }
            else
            {
                _81 = true;
            }
            _82 = _81;
        }
        else
        {
            _82 = true;
        }
        bool _101;
        if (!_82)
        {
            bool _94;
            if (!(!(_35_unrolled[2].w > 0.0)))
            {
                _94 = any(isnan(_35_unrolled[2]));
            }
            else
            {
                _94 = true;
            }
            bool _100;
            if (!_94)
            {
                _100 = any(isinf(_35_unrolled[2]));
            }
            else
            {
                _100 = true;
            }
            _101 = _100;
        }
        else
        {
            _101 = true;
        }
        if (_101)
        {
            break;
        }
        vec2 _106 = _35_unrolled[0].xy / vec2(_35_unrolled[0].w);
        vec2 _110 = _35_unrolled[1].xy / vec2(_35_unrolled[1].w);
        vec2 _111 = _106 - _110;
        float _112 = dot(_111, _111);
        vec2 _116 = _35_unrolled[2].xy / vec2(_35_unrolled[2].w);
        vec2 _117 = _110 - _116;
        float _118 = dot(_117, _117);
        vec2 _119 = _116 - _106;
        float _120 = dot(_119, _119);
        bool _125;
        if (_118 >= _112)
        {
            _125 = _118 >= _120;
        }
        else
        {
            _125 = false;
        }
        if (_125)
        {
            gl_Position = _35_unrolled[0];
            out_var_TEXCOORD0 = in_var_TEXCOORD0[0];
            out_var_COLOR0 = in_var_COLOR0[0];
            EmitVertex();
            gl_Position = _35_unrolled[1];
            out_var_TEXCOORD0 = in_var_TEXCOORD0[1];
            out_var_COLOR0 = in_var_COLOR0[1];
            EmitVertex();
            gl_Position = _35_unrolled[2];
            out_var_TEXCOORD0 = in_var_TEXCOORD0[2];
            out_var_COLOR0 = in_var_COLOR0[2];
            EmitVertex();
            gl_Position = (_35_unrolled[1] + _35_unrolled[2]) - _35_unrolled[0];
            out_var_TEXCOORD0 = vec4[]((in_var_TEXCOORD0[1][0] + in_var_TEXCOORD0[2][0]) - in_var_TEXCOORD0[0][0], (in_var_TEXCOORD0[1][1] + in_var_TEXCOORD0[2][1]) - in_var_TEXCOORD0[0][1], (in_var_TEXCOORD0[1][2] + in_var_TEXCOORD0[2][2]) - in_var_TEXCOORD0[0][2], (in_var_TEXCOORD0[1][3] + in_var_TEXCOORD0[2][3]) - in_var_TEXCOORD0[0][3], (in_var_TEXCOORD0[1][4] + in_var_TEXCOORD0[2][4]) - in_var_TEXCOORD0[0][4], (in_var_TEXCOORD0[1][5] + in_var_TEXCOORD0[2][5]) - in_var_TEXCOORD0[0][5], (in_var_TEXCOORD0[1][6] + in_var_TEXCOORD0[2][6]) - in_var_TEXCOORD0[0][6], (in_var_TEXCOORD0[1][7] + in_var_TEXCOORD0[2][7]) - in_var_TEXCOORD0[0][7], (in_var_TEXCOORD0[1][8] + in_var_TEXCOORD0[2][8]) - in_var_TEXCOORD0[0][8], (in_var_TEXCOORD0[1][9] + in_var_TEXCOORD0[2][9]) - in_var_TEXCOORD0[0][9], (in_var_TEXCOORD0[1][10] + in_var_TEXCOORD0[2][10]) - in_var_TEXCOORD0[0][10], (in_var_TEXCOORD0[1][11] + in_var_TEXCOORD0[2][11]) - in_var_TEXCOORD0[0][11], (in_var_TEXCOORD0[1][12] + in_var_TEXCOORD0[2][12]) - in_var_TEXCOORD0[0][12], (in_var_TEXCOORD0[1][13] + in_var_TEXCOORD0[2][13]) - in_var_TEXCOORD0[0][13], (in_var_TEXCOORD0[1][14] + in_var_TEXCOORD0[2][14]) - in_var_TEXCOORD0[0][14], (in_var_TEXCOORD0[1][15] + in_var_TEXCOORD0[2][15]) - in_var_TEXCOORD0[0][15]);
            out_var_COLOR0 = vec4[]((in_var_COLOR0[1][0] + in_var_COLOR0[2][0]) - in_var_COLOR0[0][0], (in_var_COLOR0[1][1] + in_var_COLOR0[2][1]) - in_var_COLOR0[0][1]);
            EmitVertex();
            EndPrimitive();
        }
        else
        {
            if (_120 >= _112)
            {
                gl_Position = _35_unrolled[1];
                out_var_TEXCOORD0 = in_var_TEXCOORD0[1];
                out_var_COLOR0 = in_var_COLOR0[1];
                EmitVertex();
                gl_Position = _35_unrolled[2];
                out_var_TEXCOORD0 = in_var_TEXCOORD0[2];
                out_var_COLOR0 = in_var_COLOR0[2];
                EmitVertex();
                gl_Position = _35_unrolled[0];
                out_var_TEXCOORD0 = in_var_TEXCOORD0[0];
                out_var_COLOR0 = in_var_COLOR0[0];
                EmitVertex();
                gl_Position = (_35_unrolled[2] + _35_unrolled[0]) - _35_unrolled[1];
                out_var_TEXCOORD0 = vec4[]((in_var_TEXCOORD0[2][0] + in_var_TEXCOORD0[0][0]) - in_var_TEXCOORD0[1][0], (in_var_TEXCOORD0[2][1] + in_var_TEXCOORD0[0][1]) - in_var_TEXCOORD0[1][1], (in_var_TEXCOORD0[2][2] + in_var_TEXCOORD0[0][2]) - in_var_TEXCOORD0[1][2], (in_var_TEXCOORD0[2][3] + in_var_TEXCOORD0[0][3]) - in_var_TEXCOORD0[1][3], (in_var_TEXCOORD0[2][4] + in_var_TEXCOORD0[0][4]) - in_var_TEXCOORD0[1][4], (in_var_TEXCOORD0[2][5] + in_var_TEXCOORD0[0][5]) - in_var_TEXCOORD0[1][5], (in_var_TEXCOORD0[2][6] + in_var_TEXCOORD0[0][6]) - in_var_TEXCOORD0[1][6], (in_var_TEXCOORD0[2][7] + in_var_TEXCOORD0[0][7]) - in_var_TEXCOORD0[1][7], (in_var_TEXCOORD0[2][8] + in_var_TEXCOORD0[0][8]) - in_var_TEXCOORD0[1][8], (in_var_TEXCOORD0[2][9] + in_var_TEXCOORD0[0][9]) - in_var_TEXCOORD0[1][9], (in_var_TEXCOORD0[2][10] + in_var_TEXCOORD0[0][10]) - in_var_TEXCOORD0[1][10], (in_var_TEXCOORD0[2][11] + in_var_TEXCOORD0[0][11]) - in_var_TEXCOORD0[1][11], (in_var_TEXCOORD0[2][12] + in_var_TEXCOORD0[0][12]) - in_var_TEXCOORD0[1][12], (in_var_TEXCOORD0[2][13] + in_var_TEXCOORD0[0][13]) - in_var_TEXCOORD0[1][13], (in_var_TEXCOORD0[2][14] + in_var_TEXCOORD0[0][14]) - in_var_TEXCOORD0[1][14], (in_var_TEXCOORD0[2][15] + in_var_TEXCOORD0[0][15]) - in_var_TEXCOORD0[1][15]);
                out_var_COLOR0 = vec4[]((in_var_COLOR0[2][0] + in_var_COLOR0[0][0]) - in_var_COLOR0[1][0], (in_var_COLOR0[2][1] + in_var_COLOR0[0][1]) - in_var_COLOR0[1][1]);
                EmitVertex();
                EndPrimitive();
            }
            else
            {
                gl_Position = _35_unrolled[2];
                out_var_TEXCOORD0 = in_var_TEXCOORD0[2];
                out_var_COLOR0 = in_var_COLOR0[2];
                EmitVertex();
                gl_Position = _35_unrolled[0];
                out_var_TEXCOORD0 = in_var_TEXCOORD0[0];
                out_var_COLOR0 = in_var_COLOR0[0];
                EmitVertex();
                gl_Position = _35_unrolled[1];
                out_var_TEXCOORD0 = in_var_TEXCOORD0[1];
                out_var_COLOR0 = in_var_COLOR0[1];
                EmitVertex();
                gl_Position = (_35_unrolled[0] + _35_unrolled[1]) - _35_unrolled[2];
                out_var_TEXCOORD0 = vec4[]((in_var_TEXCOORD0[0][0] + in_var_TEXCOORD0[1][0]) - in_var_TEXCOORD0[2][0], (in_var_TEXCOORD0[0][1] + in_var_TEXCOORD0[1][1]) - in_var_TEXCOORD0[2][1], (in_var_TEXCOORD0[0][2] + in_var_TEXCOORD0[1][2]) - in_var_TEXCOORD0[2][2], (in_var_TEXCOORD0[0][3] + in_var_TEXCOORD0[1][3]) - in_var_TEXCOORD0[2][3], (in_var_TEXCOORD0[0][4] + in_var_TEXCOORD0[1][4]) - in_var_TEXCOORD0[2][4], (in_var_TEXCOORD0[0][5] + in_var_TEXCOORD0[1][5]) - in_var_TEXCOORD0[2][5], (in_var_TEXCOORD0[0][6] + in_var_TEXCOORD0[1][6]) - in_var_TEXCOORD0[2][6], (in_var_TEXCOORD0[0][7] + in_var_TEXCOORD0[1][7]) - in_var_TEXCOORD0[2][7], (in_var_TEXCOORD0[0][8] + in_var_TEXCOORD0[1][8]) - in_var_TEXCOORD0[2][8], (in_var_TEXCOORD0[0][9] + in_var_TEXCOORD0[1][9]) - in_var_TEXCOORD0[2][9], (in_var_TEXCOORD0[0][10] + in_var_TEXCOORD0[1][10]) - in_var_TEXCOORD0[2][10], (in_var_TEXCOORD0[0][11] + in_var_TEXCOORD0[1][11]) - in_var_TEXCOORD0[2][11], (in_var_TEXCOORD0[0][12] + in_var_TEXCOORD0[1][12]) - in_var_TEXCOORD0[2][12], (in_var_TEXCOORD0[0][13] + in_var_TEXCOORD0[1][13]) - in_var_TEXCOORD0[2][13], (in_var_TEXCOORD0[0][14] + in_var_TEXCOORD0[1][14]) - in_var_TEXCOORD0[2][14], (in_var_TEXCOORD0[0][15] + in_var_TEXCOORD0[1][15]) - in_var_TEXCOORD0[2][15]);
                out_var_COLOR0 = vec4[]((in_var_COLOR0[0][0] + in_var_COLOR0[1][0]) - in_var_COLOR0[2][0], (in_var_COLOR0[0][1] + in_var_COLOR0[1][1]) - in_var_COLOR0[2][1]);
                EmitVertex();
                EndPrimitive();
            }
        }
        break;
    } while(false);
}

