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
    ivec2 _69 = ivec3(ivec2(gl_FragCoord.xy) + g_Push.SourceMinusDest, 0).xy;
    vec4 _74 = texelFetch(sampler2D(uvec2(uint(g_Push.TextureIndex), 0u)), _69, 0);
    float _75 = _74.x;
    uint _123;
    if (g_Push.Mode == 1u)
    {
        uint _118;
        do
        {
            if (!(_75 > 0.0))
            {
                _118 = 0u;
                break;
            }
            uint _95 = floatBitsToUint(_75);
            if (_95 >= 1073741816u)
            {
                _118 = 16777215u;
                break;
            }
            uint _111;
            if (_95 < 947912704u)
            {
                _111 = (8388608u | (_95 & 8388607u)) >> (min((113u - (_95 >> 23u)), 24u) & 31u);
            }
            else
            {
                _111 = _95 + 3355443200u;
            }
            _118 = ((_111 + (3u + ((_111 >> 3u) & 1u))) >> 3u) & 16777215u;
            break;
        } while(false);
        _123 = _118;
    }
    else
    {
        _123 = min(uint(roundEven(clamp(_75, 0.0, 1.0) * 16777215.0)), 16777215u);
    }
    out_var_SV_Target = vec4(float((_123 >> 8u) & 255u), float(_123 & 255u), float(texelFetch(usampler2D(uvec2(uint(g_Push.SamplerIndex), 0u)), _69, 0).x & 255u), float((_123 >> 16u) & 255u)) * vec4(0.0039215688593685626983642578125);
}

