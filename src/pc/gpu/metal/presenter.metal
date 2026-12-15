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
