#include <metal_stdlib>
using namespace metal;

/* R1 Metal GPU renderer shaders (docs/design-2.0/renderer-macos.md, P3/R1), with the R2 (P4) precise vertex
 * depth written through the vertex z (Metal NDC z 0..1: 0 near, 1 far; painter order for colour is kept by the
 * pipeline's depth compare Always while the depth attachment records z).
 *
 * Two textures at N x N VRAM resolution (1024*N x 512*N, RGBA8Unorm):
 *   raw   : each 16-bit VRAM halfword replicated N x N as R=low byte, G=high byte (exact texel/palette data)
 *   color : expanded 15-bit VRAM colour replicated/drawn at N x N, alpha = mask bit (0 or 1)
 * Primitives render into `color` at N x N with framebuffer fetch ([[color(0)]]) so mask check/set, semi-transparency
 * (ABR 0..3), dithering and 5-bit quantisation follow gpu_soft's pixel pipeline. Textures are sampled from `raw` with
 * per-fragment texel resolution: an uploaded texel spans N x N fragments and is sharp at any scale. */

struct GpuVertex {
    float4 color;   /* 0..255 per channel (already 0..255 floats) */
    float4 pos;     /* xy NDC position, z NDC depth [0,1] (Metal: 0 near, 1 far; fallback 1), w 1 */
    float2 uv;      /* 0..255 texture coordinates */
    float2 motion;  /* P6 object motion delta in PS1 screen pixels (previous minus current), 0 when not keyed */
    float has_motion; /* 1 when motion is keyed object motion, 0 to use camera reprojection */
    float pad0;
};

struct GpuVaryings {
    float4 position [[position]];
    float4 color;
    float2 uv;
    float2 motion;
    float has_motion;
};

struct GpuUniforms {
    uint scale;
    uint textured;
    uint raw;
    uint semi;
    uint dither;
    uint depth;       /* 0=4-bit CLUT, 1=8-bit CLUT, 2=15-bit direct */
    uint page_x, page_y;
    uint clut_x, clut_y;
    uint win_mask_x, win_mask_y, win_off_x, win_off_y;
    uint abr;
    uint mask_set;
    uint mask_check;
    float reactive;   /* P6 reactive-mask value for this primitive (0 opaque 3D hit, 0.5 semi, 1 2D/miss) */
    float aux_pad;
    uint rect_mode;   /* GP0 rectangles: snap texels/geometry to whole PS1 pixel blocks */
    int rect_x, rect_y;
    int rect_u, rect_v;
    uint rect_flip_x, rect_flip_y;
};

struct GpuFragmentOut {
    float4 color [[color(0)]];
    float4 aux [[color(1)]];   /* R reactive, G/B object motion (PS1 pixels), A has_motion */
};

struct FillParams {
    uint scale, x, y, w, h, color;
};

struct UploadParams {
    uint scale, x, y, w, h, npixels;
};

struct ClearParams {
    uint scale, w, h;
};

vertex GpuVaryings pc_gpu_vertex(uint vid [[vertex_id]],
                                 const device GpuVertex *verts [[buffer(0)]]) {
    GpuVaryings out;
    GpuVertex v = verts[vid];
    out.position = v.pos;
    out.color = v.color;
    out.uv = v.uv;
    out.motion = v.motion;
    out.has_motion = v.has_motion;
    return out;
}

static float4 expand5_color(uint px) {
    uint r = px & 31u;
    uint g = (px >> 5) & 31u;
    uint b = (px >> 10) & 31u;
    float3 c = float3(float((r << 3) | (r >> 2)),
                      float((g << 3) | (g >> 2)),
                      float((b << 3) | (b >> 2))) / 255.0;
    return float4(c, (px & 0x8000u) != 0u ? 1.0 : 0.0);
}

static float4 encode_raw8(uint hw) {
    return float4(float(hw & 0xFFu) / 255.0, float((hw >> 8) & 0xFFu) / 255.0, 0.0, 1.0);
}

static uint fetch_hw(texture2d<float> vram, uint x, uint y) {
    constexpr sampler s(coord::normalized, address::clamp_to_edge, filter::nearest);
    float2 p = (float2(float(x & 1023u), float(y & 511u)) + 0.5) / float2(1024.0, 512.0);
    float4 v = vram.sample(s, p);
    return uint(round(v.r * 255.0)) | (uint(round(v.g * 255.0)) << 8);
}

static int dither_at(int x, int y) {
    int idx = (y & 3) * 4 + (x & 3);
    const int m[16] = {-4, 0, -3, 1, 2, -2, 3, -1, -3, 1, -4, 0, 3, -1, 2, -2};
    return m[idx];
}

static uint to5(int c8, int dither, int x, int y) {
    if (dither != 0) c8 += dither_at(x, y);
    c8 = clamp(c8, 0, 255);
    return uint(c8) >> 3;
}

static uint blend5_chan(uint b, uint f, uint abr) {
    uint r;
    if (abr == 0u) r = (b + f) >> 1;
    else if (abr == 1u) r = b + f;
    else if (abr == 2u) r = b > f ? b - f : 0u;
    else r = b + (f >> 2);
    return min(r, 31u);
}

static uint dst5_chan(float v) {
    return uint(round(v * 255.0)) >> 3;
}

static float4 pc_gpu_shade(GpuVaryings in, float4 dst, constant GpuUniforms &u, texture2d<float> vram) {
    int2 orig = int2(floor(in.position.xy / float(u.scale)));
    uint dst_mask = dst.a > 0.5 ? 1u : 0u;
    if (u.mask_check != 0u && dst_mask != 0u) return dst;

    if (u.textured != 0u) {
        int iuc, ivc;
        if (u.rect_mode != 0u) {
            /* Rectangles are axis-aligned sprites: derive the texel from the PS1 pixel block, so every N x N
             * fragment of a pixel samples the same texel and adjacent tiled rectangles never bleed into each
             * other (gpu_soft samples each rectangle pixel at its integer position). */
            int dx = orig.x - u.rect_x;
            int dy = orig.y - u.rect_y;
            iuc = (u.rect_flip_x != 0u ? u.rect_u - dx : u.rect_u + dx) & 0xFF;
            ivc = (u.rect_flip_y != 0u ? u.rect_v - dy : u.rect_v + dy) & 0xFF;
        } else {
            iuc = int(floor(in.uv.x + 0.5));
            ivc = int(floor(in.uv.y + 0.5));
        }
        uint uu = (((uint(iuc) & ~u.win_mask_x) | (u.win_off_x & u.win_mask_x)) & 0xFFu);
        uint vv = (((uint(ivc) & ~u.win_mask_y) | (u.win_off_y & u.win_mask_y)) & 0xFFu);
        uint t;
        if (u.depth == 0u) {
            uint hw = fetch_hw(vram, u.page_x + uu / 4u, u.page_y + vv);
            uint idx = (hw >> ((uu & 3u) * 4u)) & 0xFu;
            t = fetch_hw(vram, u.clut_x + idx, u.clut_y);
        } else if (u.depth == 1u) {
            uint hw = fetch_hw(vram, u.page_x + uu / 2u, u.page_y + vv);
            uint idx = (hw >> ((uu & 1u) * 8u)) & 0xFFu;
            t = fetch_hw(vram, u.clut_x + idx, u.clut_y);
        } else {
            t = fetch_hw(vram, u.page_x + uu, u.page_y + vv);
        }
        if (t == 0u) return dst;

        uint src_mask = (t >> 15) & 1u;
        uint t5[3] = {t & 31u, (t >> 5) & 31u, (t >> 10) & 31u};
        int col[3] = {clamp(int(round(in.color.r)), 0, 255),
                      clamp(int(round(in.color.g)), 0, 255),
                      clamp(int(round(in.color.b)), 0, 255)};
        uint dB5[3] = {dst5_chan(dst.r), dst5_chan(dst.g), dst5_chan(dst.b)};

        if (u.semi != 0u && u.raw == 0u && src_mask != 0u) {
            /* gpu_soft's blend_modulated (R15): semi-transparent modulated texel enters the blend unsaturated. */
            uint out5[3];
            for (uint c = 0; c < 3u; c++) {
                if (u.dither != 0u) {
                    int bb = int(dB5[c] << 3);
                    int tt = int(t5[c] << 3);
                    int f = (tt * col[c]) >> 7;
                    int r;
                    if (u.abr == 0u) r = (bb + f) >> 1;
                    else if (u.abr == 1u) r = bb + f;
                    else if (u.abr == 2u) r = bb - f;
                    else r = bb + (f >> 2);
                    out5[c] = to5(r, 1, orig.x, orig.y);
                } else {
                    int bb = int(dB5[c]);
                    int tt = int(t5[c]);
                    int f = (tt * col[c]) >> 7;
                    int r;
                    if (u.abr == 0u) r = (bb + f) >> 1;
                    else if (u.abr == 1u) r = bb + f;
                    else if (u.abr == 2u) r = bb - f;
                    else r = bb + (((tt >> 2) * col[c]) >> 7);
                    out5[c] = uint(clamp(r, 0, 31));
                }
            }
            uint px = out5[0] | (out5[1] << 5) | (out5[2] << 10) | 0x8000u;
            return expand5_color(px);
        }

        uint out5[3];
        if (u.raw != 0u) {
            out5[0] = t5[0]; out5[1] = t5[1]; out5[2] = t5[2];
        } else {
            for (uint c = 0; c < 3u; c++) {
                int t8 = int(t5[c] << 3);
                int m = (t8 * col[c]) >> 7;
                out5[c] = to5(min(m, 255), int(u.dither), orig.x, orig.y);
            }
        }
        if (u.semi != 0u && src_mask != 0u) {
            for (uint c = 0; c < 3u; c++) out5[c] = blend5_chan(dB5[c], out5[c], u.abr);
        }
        uint new_mask = (u.mask_set != 0u || src_mask != 0u) ? 1u : 0u;
        uint px = out5[0] | (out5[1] << 5) | (out5[2] << 10) | (new_mask << 15);
        return expand5_color(px);
    } else {
        int col[3] = {clamp(int(round(in.color.r)), 0, 255),
                      clamp(int(round(in.color.g)), 0, 255),
                      clamp(int(round(in.color.b)), 0, 255)};
        uint out5[3];
        for (uint c = 0; c < 3u; c++) out5[c] = to5(col[c], int(u.dither), orig.x, orig.y);
        if (u.semi != 0u) {
            uint dB5[3] = {dst5_chan(dst.r), dst5_chan(dst.g), dst5_chan(dst.b)};
            for (uint c = 0; c < 3u; c++) out5[c] = blend5_chan(dB5[c], out5[c], u.abr);
        }
        uint new_mask = u.mask_set != 0u ? 1u : 0u;
        uint px = out5[0] | (out5[1] << 5) | (out5[2] << 10) | (new_mask << 15);
        return expand5_color(px);
    }
}

fragment float4 pc_gpu_fragment(GpuVaryings in [[stage_in]],
                                float4 dst [[color(0)]],
                                constant GpuUniforms &u [[buffer(1)]],
                                texture2d<float> vram [[texture(0)]]) {
    return pc_gpu_shade(in, dst, u, vram);
}

fragment GpuFragmentOut pc_gpu_fragment_aux(GpuVaryings in [[stage_in]],
                                            float4 dst [[color(0)]],
                                            constant GpuUniforms &u [[buffer(1)]],
                                            texture2d<float> vram [[texture(0)]]) {
    GpuFragmentOut out;
    float has = in.has_motion > 0.5 ? 1.0 : 0.0;
    out.color = pc_gpu_shade(in, dst, u, vram);
    out.aux = float4(clamp(u.reactive, 0.0, 1.0), in.motion.x * has, in.motion.y * has, has);
    return out;
}

kernel void pc_gpu_fill(texture2d<float, access::write> color [[texture(0)]],
                        texture2d<float, access::write> raw [[texture(1)]],
                        constant FillParams &p [[buffer(0)]],
                        uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= p.w * p.scale || gid.y >= p.h * p.scale) return;
    uint i = gid.x / p.scale, j = gid.y / p.scale;
    uint sx = gid.x % p.scale, sy = gid.y % p.scale;
    uint vx = (p.x + i) & 1023u, vy = (p.y + j) & 511u;
    uint2 dst = uint2(vx * p.scale + sx, vy * p.scale + sy);
    color.write(expand5_color(p.color), dst);
    raw.write(encode_raw8(p.color), dst);
}

kernel void pc_gpu_upload(texture2d<float, access::write> color [[texture(0)]],
                          texture2d<float, access::write> raw [[texture(1)]],
                          constant UploadParams &p [[buffer(0)]],
                          const device ushort *src [[buffer(1)]],
                          uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= p.w * p.scale || gid.y >= p.h * p.scale) return;
    uint i = gid.x / p.scale, j = gid.y / p.scale;
    uint idx = j * p.w + i;
    if (idx >= p.npixels) return;
    uint sx = gid.x % p.scale, sy = gid.y % p.scale;
    uint vx = (p.x + i) & 1023u, vy = (p.y + j) & 511u;
    uint2 dst = uint2(vx * p.scale + sx, vy * p.scale + sy);
    uint hw = uint(src[idx]);
    color.write(expand5_color(hw), dst);
    raw.write(encode_raw8(hw), dst);
}

kernel void pc_gpu_clear(texture2d<float, access::write> color [[texture(0)]],
                         texture2d<float, access::write> raw [[texture(1)]],
                         constant ClearParams &p [[buffer(0)]],
                         uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= p.w * p.scale || gid.y >= p.h * p.scale) return;
    float4 c = float4(0.0, 0.0, 0.0, 0.0);
    color.write(c, gid);
    raw.write(float4(0.0, 0.0, 0.0, 1.0), gid);
}

/* P6 auxiliary temporal texture (RGBA16Float, N x N VRAM layout): R = reactive mask, G/B = object motion delta
 * in PS1 screen pixels, A = 1 when the object motion is keyed. VRAM fill/upload writes are conservatively reactive
 * (2D/background content); clear resets the auxiliary state. */
kernel void pc_gpu_aux_fill(texture2d<float, access::write> aux [[texture(0)]],
                            constant FillParams &p [[buffer(0)]],
                            uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= p.w * p.scale || gid.y >= p.h * p.scale) return;
    uint i = gid.x / p.scale, j = gid.y / p.scale;
    uint sx = gid.x % p.scale, sy = gid.y % p.scale;
    uint vx = (p.x + i) & 1023u, vy = (p.y + j) & 511u;
    aux.write(float4(1.0, 0.0, 0.0, 0.0), uint2(vx * p.scale + sx, vy * p.scale + sy));
}

kernel void pc_gpu_aux_clear(texture2d<float, access::write> aux [[texture(0)]],
                             constant ClearParams &p [[buffer(0)]],
                             uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= p.w * p.scale || gid.y >= p.h * p.scale) return;
    aux.write(float4(0.0, 0.0, 0.0, 0.0), gid);
}

/* Offscreen display capture (tests): stretch the display area of the scaled VRAM into an out_w x out_h target. */
struct CaptureParams {
    float uv0_x, uv0_y, uv1_x, uv1_y;
    uint start_x, start_y, area_w, area_h;
    uint blank, depth24;
};

struct CaptureVaryings {
    float4 position [[position]];
    float2 ndc;
};

vertex CaptureVaryings pc_gpu_capture_vertex(uint vid [[vertex_id]]) {
    float2 p = float2((vid << 1) & 2, vid & 2);
    CaptureVaryings out;
    out.position = float4(p * 2.0 - 1.0, 0.0, 1.0);
    out.ndc = out.position.xy;
    return out;
}

fragment float4 pc_gpu_capture_fragment(CaptureVaryings in [[stage_in]],
                                        constant CaptureParams &p [[buffer(0)]],
                                        texture2d<float> color [[texture(0)]],
                                        texture2d<float> raw [[texture(1)]],
                                        sampler filter [[sampler(0)]]) {
    if (p.blank != 0u) return float4(0.0, 0.0, 0.0, 1.0);
    float2 t = in.ndc * 0.5 + 0.5;
    float2 up = float2(t.x, 1.0 - t.y);
    if (p.depth24 != 0u && p.area_w != 0u && p.area_h != 0u) {
        uint col = min(uint(floor(up.x * float(p.area_w))), p.area_w - 1u);
        uint row = min(uint(floor(up.y * float(p.area_h))), p.area_h - 1u);
        uint hw0 = fetch_hw(raw, p.start_x + (col * 3u) / 2u, p.start_y + row);
        uint b0 = col & 1u ? hw0 >> 8 : hw0 & 0xFFu;
        uint hw1 = fetch_hw(raw, p.start_x + (col * 3u + 1u) / 2u, p.start_y + row);
        uint bi1 = col * 3u + 1u;
        uint b1 = bi1 & 1u ? hw1 >> 8 : hw1 & 0xFFu;
        uint bi2 = col * 3u + 2u;
        uint hw2 = fetch_hw(raw, p.start_x + bi2 / 2u, p.start_y + row);
        uint b2 = bi2 & 1u ? hw2 >> 8 : hw2 & 0xFFu;
        return float4(float(b0) / 255.0, float(b1) / 255.0, float(b2) / 255.0, 1.0);
    }
    float2 uv = float2(p.uv0_x, p.uv0_y) + up * float2(p.uv1_x, p.uv1_y);
    float3 c = color.sample(filter, uv).rgb;
    return float4(c, 1.0);
}
