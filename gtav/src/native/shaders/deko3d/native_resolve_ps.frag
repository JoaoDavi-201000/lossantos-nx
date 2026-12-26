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


layout(location = 0) out vec4 out_var_SV_Target;

void main()
{
    vec4 _183;
    do
    {
        ivec2 _65;
        if (g_Push.Mode == 3u)
        {
            _65 = ivec2(gl_FragCoord.xy) / ivec2(2);
        }
        else
        {
            _65 = ivec2(gl_FragCoord.xy);
        }
        vec4 _80 = texelFetch(sampler2D(uvec2(uint(g_Push.TextureIndex), 0u)), ivec3(_65 + g_Push.SourceMinusDest, 0).xy, 0) * g_Push.Scale;
        if (g_Push.Mode == 1u)
        {
            float _84 = _80.x;
            uint _113;
            do
            {
                if (!(_84 > 0.0))
                {
                    _113 = 0u;
                    break;
                }
                if (_84 >= 31.875)
                {
                    _113 = 1023u;
                    break;
                }
                uint _94 = floatBitsToUint(_84);
                uint _106;
                if (_94 < 1048576000u)
                {
                    _106 = (8388608u | (_94 & 8388607u)) >> ((125u - (_94 >> 23u)) & 31u);
                }
                else
                {
                    _106 = _94 + 3254779904u;
                }
                _113 = (((_106 + 32767u) + ((_106 >> 16u) & 1u)) >> 16u) & 1023u;
                break;
            } while(false);
            float _116 = _80.y;
            uint _145;
            do
            {
                if (!(_116 > 0.0))
                {
                    _145 = 0u;
                    break;
                }
                if (_116 >= 31.875)
                {
                    _145 = 1023u;
                    break;
                }
                uint _126 = floatBitsToUint(_116);
                uint _138;
                if (_126 < 1048576000u)
                {
                    _138 = (8388608u | (_126 & 8388607u)) >> ((125u - (_126 >> 23u)) & 31u);
                }
                else
                {
                    _138 = _126 + 3254779904u;
                }
                _145 = (((_138 + 32767u) + ((_138 >> 16u) & 1u)) >> 16u) & 1023u;
                break;
            } while(false);
            float _148 = _80.z;
            uint _177;
            do
            {
                if (!(_148 > 0.0))
                {
                    _177 = 0u;
                    break;
                }
                if (_148 >= 31.875)
                {
                    _177 = 1023u;
                    break;
                }
                uint _158 = floatBitsToUint(_148);
                uint _170;
                if (_158 < 1048576000u)
                {
                    _170 = (8388608u | (_158 & 8388607u)) >> ((125u - (_158 >> 23u)) & 31u);
                }
                else
                {
                    _170 = _158 + 3254779904u;
                }
                _177 = (((_170 + 32767u) + ((_170 >> 16u) & 1u)) >> 16u) & 1023u;
                break;
            } while(false);
            _183 = vec4(float(_113) * 0.000977517105638980865478515625, float(_145) * 0.000977517105638980865478515625, float(_177) * 0.000977517105638980865478515625, clamp(_80.w, 0.0, 1.0));
            break;
        }
        _183 = _80;
        break;
    } while(false);
    out_var_SV_Target = _183;
}

