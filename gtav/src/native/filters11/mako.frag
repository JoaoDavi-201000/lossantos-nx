#version 460
// banjo-dk ubo=0x20 ssbo=0x0 tex=1
#extension GL_ARB_bindless_texture : require
layout(std140,binding=5) uniform FilterPush { vec4 rect; vec4 dims; uint imageId; uint samplerId; } pc;
#define dk_src sampler2D(uvec2(pc.imageId|(pc.samplerId<<20u),0u))
#define invSize pc.dims.zw
#define uv11 (gl_FragCoord.xy*pc.dims.xy*invSize)
layout(location=0) out vec4 result11;
// MAKO fast, based on LoLrD/gtav-nx v0.3.0 and Eugenio Segala, GPL-3.0-or-later.
// Adapted to the lossantos-nx host push block, inverse extent in zw, ratio in xy.
float makoLuma(vec3 c)
{
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

// MAKO's sharpenedCubicWeights (tension 0.8) for the taps at -1, 0, 1, 2.
vec4 makoCubicWeights(float f)
{
    const float t = 0.8;
    float f2 = f * f;
    float f3 = f2 * f;
    return vec4(t * (-f + 2.0 * f2 - f3),
                1.0 + (t - 3.0) * f2 + (2.0 - t) * f3,
                t * f + (3.0 - 2.0 * t) * f2 + (t - 2.0) * f3,
                t * (-f2 + f3));
}

void main()
{
    vec2 sourceSize = (1.0/invSize);
    vec2 inv = invSize;
    vec2 pos = uv11 * sourceSize - 0.5;
    vec2 bf = floor(pos);
    vec2 fr = pos - bf;
    ivec2 b = ivec2(bf);
    ivec2 mx = ivec2(sourceSize) - 1;
    ivec2 c0 = clamp(b, ivec2(0), mx);
    ivec2 c1 = clamp(b + 1, ivec2(0), mx);
    vec4 t00 = texelFetch(dk_src, c0, 0);
    vec4 t10 = texelFetch(dk_src, ivec2(c1.x, c0.y), 0);
    vec4 t01 = texelFetch(dk_src, ivec2(c0.x, c1.y), 0);
    vec4 t11 = texelFetch(dk_src, c1, 0);
    vec4 lmin = min(min(t00, t10), min(t01, t11));
    vec4 lmax = max(max(t00, t10), max(t01, t11));
    vec4 bilinear = mix(mix(t00, t10, fr.x), mix(t01, t11, fr.x), fr.y);
    vec3 range = lmax.rgb - lmin.rgb;
    if (max(max(range.r, range.g), range.b) < 0.025) {
        result11 = bilinear;
        return;
    }

    vec4 wx = makoCubicWeights(fr.x);
    vec4 wy = makoCubicWeights(fr.y);
    float hw1 = wx.y + wx.z;  // 1 + 0.8 f (1 - f): at least 1
    float vw1 = wy.y + wy.z;
    float tx = wx.z / hw1;
    float ty = wy.z / vw1;
    // The middle tap: the bilinear sample at (b + tx, b + ty), from the four texels.
    vec4 centre = mix(mix(t00, t10, tx), mix(t01, t11, tx), ty);
    vec3 hc = (vec3(bf.x - 1.0, bf.x + tx, bf.x + 2.0) + 0.5) * inv.x;
    vec3 vc = (vec3(bf.y - 1.0, bf.y + ty, bf.y + 2.0) + 0.5) * inv.y;
    vec4 rec = centre * (hw1 * vw1);
    rec += textureLod(dk_src, vec2(hc.x, vc.x), 0.0) * (wx.x * wy.x);
    rec += textureLod(dk_src, vec2(hc.y, vc.x), 0.0) * (hw1 * wy.x);
    rec += textureLod(dk_src, vec2(hc.z, vc.x), 0.0) * (wx.w * wy.x);
    rec += textureLod(dk_src, vec2(hc.x, vc.y), 0.0) * (wx.x * vw1);
    rec += textureLod(dk_src, vec2(hc.z, vc.y), 0.0) * (wx.w * vw1);
    rec += textureLod(dk_src, vec2(hc.x, vc.z), 0.0) * (wx.x * wy.w);
    rec += textureLod(dk_src, vec2(hc.y, vc.z), 0.0) * (hw1 * wy.w);
    rec += textureLod(dk_src, vec2(hc.z, vc.z), 0.0) * (wx.w * wy.w);
    rec = clamp(rec, lmin, lmax);

    float l00 = makoLuma(t00.rgb);
    float l10 = makoLuma(t10.rgb);
    float l01 = makoLuma(t01.rgb);
    float l11 = makoLuma(t11.rgb);
    float contrast = max(max(l00, l10), max(l01, l11)) - min(min(l00, l10), min(l01, l11));
    float ringingRisk = smoothstep(0.06, 0.30, contrast);
    vec3 baseColor = mix(rec.rgb, bilinear.rgb, ringingRisk * 0.22);
    vec3 localAverage = 0.25 * (t00.rgb + t10.rgb + t01.rgb + t11.rgb);
    float horizontalEdge = abs(l10 - l00) + abs(l11 - l01);
    float verticalEdge = abs(l01 - l00) + abs(l11 - l10);
    float confidence = abs(horizontalEdge - verticalEdge) / (horizontalEdge + verticalEdge + 0.0001);
    float gain = 3.0 * 0.55 * mix(0.18, 0.32, confidence) * mix(1.0, 0.55, ringingRisk);
    vec3 sharpened = baseColor + (baseColor - localAverage) * gain;
    float envelope = 3.0 * (0.02 + contrast * 0.08);
    sharpened = clamp(sharpened, lmin.rgb - envelope, lmax.rgb + envelope);
    result11 = vec4(max(sharpened, 0.0), clamp(rec.a, 0.0, 1.0));
}
