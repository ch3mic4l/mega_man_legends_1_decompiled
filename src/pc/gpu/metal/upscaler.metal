/* FSR 1 EASU + RCAS Metal Shading Language implementation for the provisional macOS Metal presenter.
 *
 * This is the project's own MSL port of the EASU (Edge-Adaptive Spatial Upsampling) and RCAS (Robust Contrast
 * Adaptive Sharpening) algorithms from AMD FidelityFX Super Resolution 1 (FSR 1). No AMD file is fetched, copied
 * or committed; the algorithm and this notice follow AMD's MIT-licensed FidelityFX FSR 1 header:
 *
 * Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
#include <metal_stdlib>
using namespace metal;

struct UpscalerParams {
    float2 input_size;   /* source picture (EASU input, RCAS input/output) in pixels */
    float2 output_size;  /* destination rectangle in drawable pixels */
    float sharpness;     /* RCAS linear sharpness: exp2(-stops), 1.0 = 0 stops */
    float pad;
};

struct UpscalerVertex {
    float4 position [[position]];
};

vertex UpscalerVertex pc_upscaler_vertex(uint vid [[vertex_id]]) {
    /* Fullscreen triangle; fragment [[position]] is the top-left-origin output pixel coordinate. */
    float2 p = float2((vid << 1) & 2, vid & 2);
    UpscalerVertex out;
    out.position = float4(p * 2.0 - 1.0, 0.0, 1.0);
    return out;
}

static float fsr_luma(float3 c) {
    return c.b * 0.5 + (c.r * 0.5 + c.g);
}

static float fsr_saturate(float x) {
    return clamp(x, 0.0f, 1.0f);
}

static float fsr_safe_rcp(float x) {
    return fabs(x) > 1e-8f ? 1.0f / x : 0.0f;
}

static float3 fsr_load_texel(texture2d<float> tex, sampler s, float2 size, int2 coord) {
    float2 c = clamp(float2(coord), float2(0.0f), size - 1.0f);
    return tex.sample(s, (c + 0.5f) / size).rgb;
}

struct EasuDirLen {
    float2 dir;
    float len;
};

static EasuDirLen fsr_easu_set(EasuDirLen st, float weight, float lA, float lB, float lC, float lD, float lE) {
    /* Direction is the '+' difference around the bilinear centre; length is the shaped gradient magnitude. */
    float dc = lD - lC;
    float cb = lC - lB;
    float lengthX = max(fabs(dc), fabs(cb));
    lengthX = fsr_safe_rcp(lengthX);
    float directionX = lD - lB;
    st.dir.x += directionX * weight;
    lengthX = fsr_saturate(fabs(directionX) * lengthX);
    lengthX *= lengthX;
    st.len += lengthX * weight;

    float ec = lE - lC;
    float ca = lC - lA;
    float lengthY = max(fabs(ec), fabs(ca));
    lengthY = fsr_safe_rcp(lengthY);
    float directionY = lE - lA;
    st.dir.y += directionY * weight;
    lengthY = fsr_saturate(fabs(directionY) * lengthY);
    lengthY *= lengthY;
    st.len += lengthY * weight;
    return st;
}

struct EasuAcc {
    float3 color;
    float weight;
};

static EasuAcc fsr_easu_tap(EasuAcc acc, float2 pixel_offset, float2 dir, float2 len, float negative_lobe,
                            float clipping_point, float3 color) {
    float2 rotated;
    rotated.x = pixel_offset.x * dir.x + pixel_offset.y * dir.y;
    rotated.y = pixel_offset.x * (-dir.y) + pixel_offset.y * dir.x;
    rotated *= len;

    float distance_squared = rotated.x * rotated.x + rotated.y * rotated.y;
    distance_squared = min(distance_squared, clipping_point);

    /* Approximation of lanczos2 without sin()/sqrt(): (25/16*(2/5*x^2-1)^2-(25/16-1)) * (1/4*x^2-1)^2. */
    float weight_b = (2.0f / 5.0f) * distance_squared - 1.0f;
    float weight_a = negative_lobe * distance_squared - 1.0f;
    weight_b *= weight_b;
    weight_a *= weight_a;
    weight_b = (25.0f / 16.0f) * weight_b - (25.0f / 16.0f - 1.0f);
    float weight = weight_b * weight_a;

    acc.color += color * weight;
    acc.weight += weight;
    return acc;
}

fragment float4 pc_fsr_easu_fragment(UpscalerVertex in [[stage_in]],
                                     constant UpscalerParams &params [[buffer(0)]],
                                     texture2d<float> source [[texture(0)]],
                                     sampler clamp_point [[sampler(0)]]) {
    int2 ip = int2(floor(in.position.xy));
    float2 in_size = params.input_size;
    float2 out_size = params.output_size;

    /* Position of the 'f' tap in input texel coordinates. */
    float2 pp = (float2(ip) + 0.5f) * (in_size / out_size) - 0.5f;
    float2 fp = floor(pp);
    float2 frac = pp - fp;
    int2 base = int2(fp);

    /* 12-tap kernel:
     *     b c
     *   e f g h
     *   i j k l
     *     n o
     */
    float3 b = fsr_load_texel(source, clamp_point, in_size, base + int2(0, -1));
    float3 c = fsr_load_texel(source, clamp_point, in_size, base + int2(1, -1));
    float3 e = fsr_load_texel(source, clamp_point, in_size, base + int2(-1, 0));
    float3 f = fsr_load_texel(source, clamp_point, in_size, base + int2(0, 0));
    float3 g = fsr_load_texel(source, clamp_point, in_size, base + int2(1, 0));
    float3 h = fsr_load_texel(source, clamp_point, in_size, base + int2(2, 0));
    float3 i = fsr_load_texel(source, clamp_point, in_size, base + int2(-1, 1));
    float3 j = fsr_load_texel(source, clamp_point, in_size, base + int2(0, 1));
    float3 k = fsr_load_texel(source, clamp_point, in_size, base + int2(1, 1));
    float3 l = fsr_load_texel(source, clamp_point, in_size, base + int2(2, 1));
    float3 n = fsr_load_texel(source, clamp_point, in_size, base + int2(0, 2));
    float3 o = fsr_load_texel(source, clamp_point, in_size, base + int2(1, 2));

    float bL = fsr_luma(b), cL = fsr_luma(c), eL = fsr_luma(e), fL = fsr_luma(f), gL = fsr_luma(g);
    float hL = fsr_luma(h), iL = fsr_luma(i), jL = fsr_luma(j), kL = fsr_luma(k), lL = fsr_luma(l);
    float nL = fsr_luma(n), oL = fsr_luma(o);

    EasuDirLen st;
    st.dir = float2(0.0f);
    st.len = 0.0f;
    st = fsr_easu_set(st, (1.0f - frac.x) * (1.0f - frac.y), bL, eL, fL, gL, jL);
    st = fsr_easu_set(st, frac.x * (1.0f - frac.y), cL, fL, gL, hL, kL);
    st = fsr_easu_set(st, (1.0f - frac.x) * frac.y, fL, iL, jL, kL, nL);
    st = fsr_easu_set(st, frac.x * frac.y, gL, jL, kL, lL, oL);

    float2 dir = st.dir;
    float len = st.len;
    float2 dir2 = dir * dir;
    float dir_r = dir2.x + dir2.y;
    bool zero = dir_r < (1.0f / 32768.0f);
    if (zero) {
        dir = float2(1.0f, 0.0f);
    } else {
        dir *= 1.0f / sqrt(dir_r);
    }

    len *= 0.5f;
    len *= len;

    float stretch = (dir.x * dir.x + dir.y * dir.y) * fsr_safe_rcp(max(fabs(dir.x), fabs(dir.y)));
    float2 len2 = float2(1.0f + (stretch - 1.0f) * len, 1.0f - 0.5f * len);
    float lob = 0.5f + ((1.0f / 4.0f - 0.04f) - 0.5f) * len;
    float clp = fsr_safe_rcp(lob);

    float3 min4 = min(min(min(f, g), j), k);
    float3 max4 = max(max(max(f, g), j), k);

    EasuAcc acc;
    acc.color = float3(0.0f);
    acc.weight = 0.0f;
    acc = fsr_easu_tap(acc, float2(0.0f, -1.0f) - frac, dir, len2, lob, clp, b);
    acc = fsr_easu_tap(acc, float2(1.0f, -1.0f) - frac, dir, len2, lob, clp, c);
    acc = fsr_easu_tap(acc, float2(-1.0f, 1.0f) - frac, dir, len2, lob, clp, i);
    acc = fsr_easu_tap(acc, float2(0.0f, 1.0f) - frac, dir, len2, lob, clp, j);
    acc = fsr_easu_tap(acc, float2(0.0f, 0.0f) - frac, dir, len2, lob, clp, f);
    acc = fsr_easu_tap(acc, float2(-1.0f, 0.0f) - frac, dir, len2, lob, clp, e);
    acc = fsr_easu_tap(acc, float2(1.0f, 1.0f) - frac, dir, len2, lob, clp, k);
    acc = fsr_easu_tap(acc, float2(2.0f, 1.0f) - frac, dir, len2, lob, clp, l);
    acc = fsr_easu_tap(acc, float2(2.0f, 0.0f) - frac, dir, len2, lob, clp, h);
    acc = fsr_easu_tap(acc, float2(1.0f, 0.0f) - frac, dir, len2, lob, clp, g);
    acc = fsr_easu_tap(acc, float2(1.0f, 2.0f) - frac, dir, len2, lob, clp, o);
    acc = fsr_easu_tap(acc, float2(0.0f, 2.0f) - frac, dir, len2, lob, clp, n);

    float3 pix = min(max4, max(min4, acc.color * fsr_safe_rcp(acc.weight)));
    return float4(pix, 1.0f);
}

fragment float4 pc_fsr_rcas_fragment(UpscalerVertex in [[stage_in]],
                                     constant UpscalerParams &params [[buffer(0)]],
                                     texture2d<float> source [[texture(0)]],
                                     sampler clamp_point [[sampler(0)]]) {
    int2 sp = int2(floor(in.position.xy));
    float2 size = params.input_size;

    float3 b = fsr_load_texel(source, clamp_point, size, sp + int2(0, -1));
    float3 d = fsr_load_texel(source, clamp_point, size, sp + int2(-1, 0));
    float3 e = fsr_load_texel(source, clamp_point, size, sp);
    float3 f = fsr_load_texel(source, clamp_point, size, sp + int2(1, 0));
    float3 h = fsr_load_texel(source, clamp_point, size, sp + int2(0, 1));

    float3 mn4 = min(min(min(b, d), f), h);
    float3 mx4 = max(max(max(b, d), f), h);

    /* Limiters: where the sharpened value would clip beyond {0,1}, solve for the largest lobe that does not.
     * A zero denominator has a zero numerator here (a black ring max or a white ring min), so the guarded reciprocal
     * keeps the exact limit. */
    float3 hit_min;
    hit_min.r = min(mn4.r, e.r) * fsr_safe_rcp(4.0f * mx4.r);
    hit_min.g = min(mn4.g, e.g) * fsr_safe_rcp(4.0f * mx4.g);
    hit_min.b = min(mn4.b, e.b) * fsr_safe_rcp(4.0f * mx4.b);
    float3 hit_max;
    hit_max.r = (1.0f - max(mx4.r, e.r)) * fsr_safe_rcp(4.0f * mn4.r - 4.0f);
    hit_max.g = (1.0f - max(mx4.g, e.g)) * fsr_safe_rcp(4.0f * mn4.g - 4.0f);
    hit_max.b = (1.0f - max(mx4.b, e.b)) * fsr_safe_rcp(4.0f * mn4.b - 4.0f);

    float3 lobe = max(-hit_min, hit_max);
    float limit = 0.25f - 1.0f / 16.0f;
    float lobe_scalar = max(-limit, min(max(lobe.r, max(lobe.g, lobe.b)), 0.0f)) * params.sharpness;

    /* 5-tap cross filter: e + lobe*(b+d+f+h), normalised by 4*lobe+1. */
    float rcp_l = fsr_safe_rcp(4.0f * lobe_scalar + 1.0f);
    float3 pix = (lobe_scalar * (b + d + h + f) + e) * rcp_l;
    return float4(pix, 1.0f);
}
