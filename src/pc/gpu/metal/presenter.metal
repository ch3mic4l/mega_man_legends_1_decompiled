#include <metal_stdlib>
using namespace metal;

struct PresenterRect {
    float x0, y0, x1, y1; /* NDC corners: (x0,y0) bottom-left, (x1,y1) top-right */
};

struct PresenterVertex {
    float4 position [[position]];
    float2 ndc;
};

vertex PresenterVertex pc_presenter_vertex(uint vid [[vertex_id]]) {
    /* Fullscreen triangle; the fragment shader maps NDC through PresenterRect into the picture and blacks the bars. */
    float2 p = float2((vid << 1) & 2, vid & 2);
    PresenterVertex out;
    out.position = float4(p * 2.0 - 1.0, 0.0, 1.0);
    out.ndc = out.position.xy;
    return out;
}

fragment float4 pc_presenter_fragment(PresenterVertex in [[stage_in]],
                                      constant PresenterRect &rect [[buffer(1)]],
                                      texture2d<float> picture [[texture(0)]],
                                      sampler filter [[sampler(0)]]) {
    float2 span = float2(rect.x1 - rect.x0, rect.y1 - rect.y0);
    if (span.x <= 0.0 || span.y <= 0.0) {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    float2 t = (in.ndc - float2(rect.x0, rect.y0)) / span;
    if (t.x < 0.0 || t.x > 1.0 || t.y < 0.0 || t.y > 1.0) {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    return float4(picture.sample(filter, float2(t.x, 1.0 - t.y)).rgb, 1.0);
}

/* R1 GPU display pass: sample the scaled VRAM display area (color texture holds expanded 15-bit RGB; raw texture
 * holds the 16-bit halfwords for 24-bit packed display modes, same RGBA8 encoding as gpu.metal). */
struct GpuDisplayParams {
    float uv0_x, uv0_y, uv1_x, uv1_y;
    uint start_x, start_y, area_w, area_h;
    uint blank, depth24;
};

static uint pc_presenter_fetch_hw(texture2d<float> raw, uint x, uint y) {
    constexpr sampler s(coord::normalized, address::clamp_to_edge, filter::nearest);
    float2 p = (float2(float(x & 1023u), float(y & 511u)) + 0.5) / float2(1024.0, 512.0);
    float4 v = raw.sample(s, p);
    return uint(round(v.r * 255.0)) | (uint(round(v.g * 255.0)) << 8);
}

fragment float4 pc_presenter_gpu_fragment(PresenterVertex in [[stage_in]],
                                          constant PresenterRect &rect [[buffer(1)]],
                                          constant GpuDisplayParams &info [[buffer(2)]],
                                          texture2d<float> color [[texture(0)]],
                                          texture2d<float> raw [[texture(1)]],
                                          sampler filter [[sampler(0)]]) {
    float2 span = float2(rect.x1 - rect.x0, rect.y1 - rect.y0);
    if (span.x <= 0.0 || span.y <= 0.0) {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    float2 t = (in.ndc - float2(rect.x0, rect.y0)) / span;
    if (t.x < 0.0 || t.x > 1.0 || t.y < 0.0 || t.y > 1.0) {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    if (info.blank != 0u) {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    float2 up = float2(t.x, 1.0 - t.y);
    if (info.depth24 != 0u && info.area_w != 0u && info.area_h != 0u) {
        uint col = min(uint(floor(up.x * float(info.area_w))), info.area_w - 1u);
        uint row = min(uint(floor(up.y * float(info.area_h))), info.area_h - 1u);
        uint bi0 = col * 3u;
        uint bi1 = bi0 + 1u;
        uint bi2 = bi0 + 2u;
        uint hw0 = pc_presenter_fetch_hw(raw, info.start_x + bi0 / 2u, info.start_y + row);
        uint hw1 = pc_presenter_fetch_hw(raw, info.start_x + bi1 / 2u, info.start_y + row);
        uint hw2 = pc_presenter_fetch_hw(raw, info.start_x + bi2 / 2u, info.start_y + row);
        uint b0 = (bi0 & 1u) != 0u ? hw0 >> 8 : hw0 & 0xFFu;
        uint b1 = (bi1 & 1u) != 0u ? hw1 >> 8 : hw1 & 0xFFu;
        uint b2 = (bi2 & 1u) != 0u ? hw2 >> 8 : hw2 & 0xFFu;
        return float4(float(b0) / 255.0, float(b1) / 255.0, float(b2) / 255.0, 1.0);
    }
    float2 uv = float2(info.uv0_x, info.uv0_y) + up * float2(info.uv1_x, info.uv1_y);
    float3 c = color.sample(filter, uv).rgb;
    return float4(c, 1.0);
}
