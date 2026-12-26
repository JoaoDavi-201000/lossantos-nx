#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=0

const uint _71[10] = uint[](63u, 6u, 91u, 79u, 102u, 109u, 125u, 7u, 127u, 111u);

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
    vec4 _266;
    do
    {
        vec2 _104 = ((gl_FragCoord.xy - vec2(g_Push.SourceMinusDest)) / vec2(max(float(g_Push.SamplerIndex), 1.0))) - vec2(4.0);
        float _107 = _104.x;
        int _110 = int(floor(_107 * 0.0555555559694766998291015625));
        bool _116;
        if (!(_110 < 0))
        {
            _116 = _110 >= 4;
        }
        else
        {
            _116 = true;
        }
        bool _122;
        if (!_116)
        {
            _122 = _104.y < 0.0;
        }
        else
        {
            _122 = true;
        }
        bool _128;
        if (!_122)
        {
            _128 = _104.y >= 24.0;
        }
        else
        {
            _128 = true;
        }
        if (_128)
        {
            _266 = vec4(0.0, 0.0, 0.0, 0.60000002384185791015625);
            break;
        }
        int _131 = _110 + 1;
        uint _133;
        _133 = 1u;
        for (int _136 = _131; _136 < 4; )
        {
            _133 *= 10u;
            _136++;
            continue;
        }
        uint _141 = (g_Push.TextureIndex / _133) % 10u;
        bool _146;
        if (g_Push.TextureIndex < _133)
        {
            _146 = _110 != 3;
        }
        else
        {
            _146 = false;
        }
        if (_146)
        {
            _266 = vec4(0.0, 0.0, 0.0, 0.60000002384185791015625);
            break;
        }
        vec2 _153 = vec2(_107 - (float(_110) * 18.0), _104.y);
        bool _167;
        if ((_71[_141] & 1u) != 0u)
        {
            bool _166;
            if (all(greaterThanEqual(_153, vec2(2.0, 0.0))))
            {
                _166 = all(lessThan(_153, vec2(12.0, 3.0)));
            }
            else
            {
                _166 = false;
            }
            _167 = _166;
        }
        else
        {
            _167 = false;
        }
        bool _183;
        if (!_167)
        {
            bool _182;
            if ((_71[_141] & 2u) != 0u)
            {
                bool _181;
                if (all(greaterThanEqual(_153, vec2(11.0, 2.0))))
                {
                    _181 = all(lessThan(_153, vec2(14.0, 12.0)));
                }
                else
                {
                    _181 = false;
                }
                _182 = _181;
            }
            else
            {
                _182 = false;
            }
            _183 = _182;
        }
        else
        {
            _183 = true;
        }
        bool _199;
        if (!_183)
        {
            bool _198;
            if ((_71[_141] & 4u) != 0u)
            {
                bool _197;
                if (all(greaterThanEqual(_153, vec2(11.0, 12.0))))
                {
                    _197 = all(lessThan(_153, vec2(14.0, 22.0)));
                }
                else
                {
                    _197 = false;
                }
                _198 = _197;
            }
            else
            {
                _198 = false;
            }
            _199 = _198;
        }
        else
        {
            _199 = true;
        }
        bool _215;
        if (!_199)
        {
            bool _214;
            if ((_71[_141] & 8u) != 0u)
            {
                bool _213;
                if (all(greaterThanEqual(_153, vec2(2.0, 21.0))))
                {
                    _213 = all(lessThan(_153, vec2(12.0, 24.0)));
                }
                else
                {
                    _213 = false;
                }
                _214 = _213;
            }
            else
            {
                _214 = false;
            }
            _215 = _214;
        }
        else
        {
            _215 = true;
        }
        bool _231;
        if (!_215)
        {
            bool _230;
            if ((_71[_141] & 16u) != 0u)
            {
                bool _229;
                if (all(greaterThanEqual(_153, vec2(0.0, 12.0))))
                {
                    _229 = all(lessThan(_153, vec2(3.0, 22.0)));
                }
                else
                {
                    _229 = false;
                }
                _230 = _229;
            }
            else
            {
                _230 = false;
            }
            _231 = _230;
        }
        else
        {
            _231 = true;
        }
        bool _247;
        if (!_231)
        {
            bool _246;
            if ((_71[_141] & 32u) != 0u)
            {
                bool _245;
                if (all(greaterThanEqual(_153, vec2(0.0, 2.0))))
                {
                    _245 = all(lessThan(_153, vec2(3.0, 12.0)));
                }
                else
                {
                    _245 = false;
                }
                _246 = _245;
            }
            else
            {
                _246 = false;
            }
            _247 = _246;
        }
        else
        {
            _247 = true;
        }
        bool _263;
        if (!_247)
        {
            bool _262;
            if ((_71[_141] & 64u) != 0u)
            {
                bool _261;
                if (all(greaterThanEqual(_153, vec2(2.0, 10.5))))
                {
                    _261 = all(lessThan(_153, vec2(12.0, 13.5)));
                }
                else
                {
                    _261 = false;
                }
                _262 = _261;
            }
            else
            {
                _262 = false;
            }
            _263 = _262;
        }
        else
        {
            _263 = true;
        }
        _266 = mix(vec4(0.0, 0.0, 0.0, 0.60000002384185791015625), vec4(0.20000000298023223876953125, 1.0, 0.300000011920928955078125, 1.0), bvec4(_263));
        break;
    } while(false);
    out_var_SV_Target = _266;
}

