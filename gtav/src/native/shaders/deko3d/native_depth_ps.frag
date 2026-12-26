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


layout(location = 0) out float out_var_SV_Target;

void main()
{
    vec4 _51 = texelFetch(sampler2D(uvec2(uint(g_Push.TextureIndex), 0u)), ivec3(ivec2(gl_FragCoord.xy) + g_Push.SourceMinusDest, 0).xy, 0);
    float _52 = _51.x;
    float _70;
    if (g_Push.Mode == 2u)
    {
        float _69;
        if (_52 >= 6.103515625e-05)
        {
            _69 = uintBitsToFloat(floatBitsToUint(min(_52, 1.99999988079071044921875)) & 4294967288u);
        }
        else
        {
            _69 = floor(_52 * 17179869184.0) * 5.82076609134674072265625e-11;
        }
        _70 = _69;
    }
    else
    {
        _70 = _52;
    }
    out_var_SV_Target = _70;
}

