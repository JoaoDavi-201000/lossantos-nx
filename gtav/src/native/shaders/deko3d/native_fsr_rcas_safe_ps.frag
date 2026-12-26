#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=1
#extension GL_ARB_bindless_texture : require
#define dkh(t, s) uvec2(uint(t) | (uint(s) << 20u), 0u)

layout(std140, binding = 5) uniform _1010_3305
{
    vec4 dk_rect;
    ivec2 _m0;
    float _m1;
    float dk_pad;
    uint dk_texture;
    uint dk_sampler;
} _3305;


layout(location = 0) out vec4 _3253;

void main()
{
    ivec2 _6990 = ivec2(uvec2(ivec2(gl_FragCoord.xy) - _3305._m0));
    ivec2 last = textureSize(sampler2D(uvec2(uint(_3305.dk_texture), 0u)), 0) - ivec2(1);
    vec4 _8899 = texelFetch(sampler2D(uvec2(uint(_3305.dk_texture), 0u)), clamp(_6990 + ivec2(0, -1), ivec2(0), last), 0);
    float _19729 = _8899.x;
    float _6930 = _8899.y;
    float _18220 = _8899.z;
    vec4 _8900 = texelFetch(sampler2D(uvec2(uint(_3305.dk_texture), 0u)), clamp(_6990 + ivec2(-1, 0), ivec2(0), last), 0);
    float _19730 = _8900.x;
    float _24728 = _8900.y;
    float _11386 = _8900.z;
    vec4 _19121 = texelFetch(sampler2D(uvec2(uint(_3305.dk_texture), 0u)), clamp(_6990, ivec2(0), last), 0);
    float _19731 = _19121.x;
    float _6931 = _19121.y;
    float _18221 = _19121.z;
    vec4 _8901 = texelFetch(sampler2D(uvec2(uint(_3305.dk_texture), 0u)), clamp(_6990 + ivec2(1, 0), ivec2(0), last), 0);
    float _19732 = _8901.x;
    float _6932 = _8901.y;
    float _18222 = _8901.z;
    vec4 _8902 = texelFetch(sampler2D(uvec2(uint(_3305.dk_texture), 0u)), clamp(_6990 + ivec2(0, 1), ivec2(0), last), 0);
    float _19733 = _8902.x;
    float _23834 = _8902.y;
    float _6945 = _8902.z;
    float _15948 = min(min(_19729, min(_19730, _19732)), _19733);
    float _15951 = min(min(_6930, min(_24728, _6932)), _23834);
    float _10905 = min(min(_18220, min(_11386, _18222)), _6945);
    float _21851 = max(max(_19729, max(_19730, _19732)), _19733);
    float _21854 = max(max(_6930, max(_24728, _6932)), _23834);
    float _10142 = max(max(_18220, max(_11386, _18222)), _6945);
    float _20919 = max(-0.1875, min(max(max(-(min(_15948, _19731) * (0.25 / (_21851 == 0.0 ? 1.0 : _21851))), (1.0 - max(_21851, _19731)) * (1.0 / (_15948 == 1.0 ? -1.0 : ((4.0 * _15948) + (-4.0))))), max(max(-(min(_15951, _6931) * (0.25 / (_21854 == 0.0 ? 1.0 : _21854))), (1.0 - max(_21854, _6931)) * (1.0 / (_15951 == 1.0 ? -1.0 : ((4.0 * _15951) + (-4.0))))), max(-(min(_10905, _18221) * (0.25 / (_10142 == 0.0 ? 1.0 : _10142))), (1.0 - max(_10142, _18221)) * (1.0 / (_10905 == 1.0 ? -1.0 : ((4.0 * _10905) + (-4.0))))))), 0.0)) * uintBitsToFloat(floatBitsToUint(_3305._m1));
    float _16498 = (4.0 * _20919) + 1.0;
    float _9419 = uintBitsToFloat(2129764351u - floatBitsToUint(_16498));
    float _9366 = _9419 * (((-_9419) * _16498) + 2.0);
    _3253 = vec4(((_20919 * (((_19729 + _19730) + _19733) + _19732)) + _19731) * _9366, ((_20919 * (((_6930 + _24728) + _23834) + _6932)) + _6931) * _9366, ((_20919 * (((_18220 + _11386) + _6945) + _18222)) + _18221) * _9366, 1.0);
}

