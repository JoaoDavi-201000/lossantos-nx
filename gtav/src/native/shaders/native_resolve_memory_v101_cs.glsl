#version 460
// banjo-dk ubo=0x20 ssbo=0x1 tex=1
#extension GL_ARB_bindless_texture : require
#define dkh(t, s) uvec2(uint(t) | (uint(s) << 20u), 0u)
layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(binding = 0, std430) buffer type_RWStructuredBuffer_uint
{
    uint _m0[];
} g_Memory;

layout(std140, binding = 5) uniform type_ConstantBuffer_MemoryPush
{
    uint TextureIndex;
    uint Width;
    uint Height;
    uint PitchBlocks;
    uint Offset;
    uint Unused;
    uint BppLog2;
    uint Mode;
    float Scale;
} g_Push;


uint swap_v101(uint w, uint endian) {
    if (endian == 1u || endian == 2u)
        w = ((w & 0x00FF00FFu) << 8u) | ((w >> 8u) & 0x00FF00FFu);
    if (endian == 2u || endian == 3u)
        w = (w << 16u) | (w >> 16u);
    return w;
}

void main()
{
    do
    {
        bool _87;
        if (!(gl_GlobalInvocationID.x >= g_Push.Width))
        {
            _87 = gl_GlobalInvocationID.y >= g_Push.Height;
        }
        else
        {
            _87 = true;
        }
        if (_87)
        {
            break;
        }
        ivec2 _103;
        if (g_Push.Scale == 1.0)
        {
            _103 = ivec2(gl_GlobalInvocationID.xy);
        }
        else
        {
            _103 = ivec2((vec2(gl_GlobalInvocationID.xy) + vec2(0.5)) * g_Push.Scale);
        }
        vec4 _112 = texelFetch(sampler2D(uvec2(uint(g_Push.TextureIndex), 0u)), ivec3(_103, 0).xy, 0);
        uint _186;
        if (((g_Push.Mode >> 16u) & 1u) != 0u)
        {
            _186 = ((gl_GlobalInvocationID.y * ((g_Push.PitchBlocks + 31u) & 4294967264u)) + gl_GlobalInvocationID.x) << (g_Push.BppLog2 & 31u);
        }
        else
        {
            int _134 = int(gl_GlobalInvocationID.x);
            int _136 = int(gl_GlobalInvocationID.y);
            int _159 = ((_134 & 7) + ((_136 & 14) << 2)) << (int(g_Push.BppLog2) & 31);
            int _167 = (((((_134 >> 5) + ((_136 >> 5) * int(((g_Push.PitchBlocks + 31u) & 4294967264u) >> 5u))) << (int(g_Push.BppLog2 + 7u) & 31)) + ((_159 & (-16)) << 1)) + (_159 & 15)) + ((_136 & 1) << 4);
            _186 = uint((((((_167 & (-512)) << 3) + ((_136 & 16) << 7)) + ((_167 & 448) << 2)) + (((((_136 & 8) >> 2) + (_134 >> 3)) & 3) << 6)) + (_167 & 63));
        }
        uint _187 = g_Push.Offset + _186;
        uint _188 = g_Push.Mode & 255u;
        uint _190 = (g_Push.Mode >> 8u) & 3u;
        if (_188 == 0u)
        {
            uint _202 = packHalf2x16(vec2(_112.x, 0.0)) | (packHalf2x16(vec2(_112.y, 0.0)) << 16u);
            uint _210 = packHalf2x16(vec2(_112.z, 0.0)) | (packHalf2x16(vec2(_112.w, 0.0)) << 16u);
            bool _212 = !(_190 == 1u);
            bool _216;
            if (_212)
            {
                _216 = _190 == 2u;
            }
            else
            {
                _216 = true;
            }
            uint _224;
            if (_216)
            {
                _224 = ((_202 & 16711935u) << 8u) | ((_202 >> 8u) & 16711935u);
            }
            else
            {
                _224 = _202;
            }
            bool _225 = _190 == 2u;
            bool _226 = !_225;
            bool _230;
            if (_226)
            {
                _230 = _190 == 3u;
            }
            else
            {
                _230 = true;
            }
            uint _236;
            if (_230)
            {
                _236 = (_224 << 16u) | (_224 >> 16u);
            }
            else
            {
                _236 = _224;
            }
            g_Memory._m0[_187 >> 2u] = _236;
            uint _247;
            if (_212 ? _225 : true)
            {
                _247 = ((_210 & 16711935u) << 8u) | ((_210 >> 8u) & 16711935u);
            }
            else
            {
                _247 = _210;
            }
            bool _251;
            if (_226)
            {
                _251 = _190 == 3u;
            }
            else
            {
                _251 = true;
            }
            uint _257;
            if (_251)
            {
                _257 = (_247 << 16u) | (_247 >> 16u);
            }
            else
            {
                _257 = _247;
            }
            g_Memory._m0[(_187 + 4u) >> 2u] = _257;
        }
        else
        {
            if (_188 == 1u)
            {
                uvec4 _268 = uvec4(roundEven(clamp(_112, vec4(0.0), vec4(1.0)) * 255.0));
                uint _278 = ((_268.x | (_268.y << 8u)) | (_268.z << 16u)) | (_268.w << 24u);
                bool _284;
                if (!(_190 == 1u))
                {
                    _284 = _190 == 2u;
                }
                else
                {
                    _284 = true;
                }
                uint _292;
                if (_284)
                {
                    _292 = ((_278 & 16711935u) << 8u) | ((_278 >> 8u) & 16711935u);
                }
                else
                {
                    _292 = _278;
                }
                bool _298;
                if (!(_190 == 2u))
                {
                    _298 = _190 == 3u;
                }
                else
                {
                    _298 = true;
                }
                uint _304;
                if (_298)
                {
                    _304 = (_292 << 16u) | (_292 >> 16u);
                }
                else
                {
                    _304 = _292;
                }
                g_Memory._m0[_187 >> 2u] = _304;
            }
            else
            {
                if (_188 == 2u)
                {
                    uint _312 = floatBitsToUint(_112.x);
                    bool _318;
                    if (!(_190 == 1u))
                    {
                        _318 = _190 == 2u;
                    }
                    else
                    {
                        _318 = true;
                    }
                    uint _326;
                    if (_318)
                    {
                        _326 = ((_312 & 16711935u) << 8u) | ((_312 >> 8u) & 16711935u);
                    }
                    else
                    {
                        _326 = _312;
                    }
                    bool _332;
                    if (!(_190 == 2u))
                    {
                        _332 = _190 == 3u;
                    }
                    else
                    {
                        _332 = true;
                    }
                    uint _338;
                    if (_332)
                    {
                        _338 = (_326 << 16u) | (_326 >> 16u);
                    }
                    else
                    {
                        _338 = _326;
                    }
                    g_Memory._m0[_187 >> 2u] = _338;
                }
                else if (_188 == 4u)
                {
                    g_Memory._m0[_187 >> 2u] = swap_v101(floatBitsToUint(_112.x), _190);
                    g_Memory._m0[(_187 + 4u) >> 2u] = swap_v101(floatBitsToUint(_112.y), _190);
                }
                else
                {
                    uint _348 = packHalf2x16(vec2(_112.x, 0.0)) | (packHalf2x16(vec2(_112.y, 0.0)) << 16u);
                    bool _354;
                    if (!(_190 == 1u))
                    {
                        _354 = _190 == 2u;
                    }
                    else
                    {
                        _354 = true;
                    }
                    uint _362;
                    if (_354)
                    {
                        _362 = ((_348 & 16711935u) << 8u) | ((_348 >> 8u) & 16711935u);
                    }
                    else
                    {
                        _362 = _348;
                    }
                    bool _368;
                    if (!(_190 == 2u))
                    {
                        _368 = _190 == 3u;
                    }
                    else
                    {
                        _368 = true;
                    }
                    uint _374;
                    if (_368)
                    {
                        _374 = (_362 << 16u) | (_362 >> 16u);
                    }
                    else
                    {
                        _374 = _362;
                    }
                    g_Memory._m0[_187 >> 2u] = _374;
                }
            }
        }
        break;
    } while(false);
}

