#version 450
/* The one fragment shader of the first stage (src/pc/gpu/vk/gpu_vk.c). It works in the PS1's integers: 5-bit channels
 * and the mask bit, stored in the RGBA8 VRAM image as c / 31 and 0 or 1. Opaque drawing only: semi-transparency, the
 * mask test, dithering and the texture window are later tasks (docs/design-2.0/renderer-plan.md). */
layout(push_constant) uniform Push {
    float scale;
    float uv_round;
} pc;

layout(set = 0, binding = 0) uniform sampler2D u_vram;  /* the copy of VRAM that textures and CLUTs are read from */

layout(location = 0) in vec3 v_col;
layout(location = 1) in vec2 v_uv;
layout(location = 2) flat in uint v_flags;
layout(location = 3) flat in uvec4 v_tex;

layout(location = 0) out vec4 o_color;

const uint FLAG_TEXTURED = 1u;
const uint FLAG_RAW = 2u;
const uint FLAG_SET_MASK = 4u;
/* bits 4-5: the texture's colour depth (0 = 4-bit CLUT, 1 = 8-bit CLUT, 2 = 15-bit) */

/* the 16-bit VRAM word at PS1 position p (wrapping as VRAM does), from the scaled copy's first sample of that pixel */
uint vram16(ivec2 p) {
    vec4 t = texelFetch(u_vram, ivec2(p.x & 1023, p.y & 511) * int(pc.scale), 0);
    uvec3 c = uvec3(t.rgb * 31.0 + 0.5);

    return c.r | (c.g << 5) | (c.b << 10) | (t.a > 0.5 ? 0x8000u : 0u);
}

void main() {
    uvec3 col = uvec3(clamp(floor(v_col + 0.5), 0.0, 255.0));
    uvec3 c5;
    uint mask = (v_flags & FLAG_SET_MASK) != 0u ? 1u : 0u;

    if ((v_flags & FLAG_TEXTURED) != 0u) {
        ivec2 uv = ivec2(floor(v_uv + pc.uv_round)) & 255;
        ivec2 page = ivec2(v_tex.xy);
        ivec2 clut = ivec2(v_tex.zw);
        uint depth = (v_flags >> 4) & 3u;
        uint t;

        if (depth == 0u) {
            uint hw = vram16(page + ivec2(uv.x >> 2, uv.y));

            t = vram16(clut + ivec2(int((hw >> uint((uv.x & 3) * 4)) & 15u), 0));
        } else if (depth == 1u) {
            uint hw = vram16(page + ivec2(uv.x >> 1, uv.y));

            t = vram16(clut + ivec2(int((hw >> uint((uv.x & 1) * 8)) & 255u), 0));
        } else {
            t = vram16(page + uv);
        }
        if (t == 0u) {
            discard;    /* texel 0000h is fully transparent */
        }
        c5 = uvec3(t & 31u, (t >> 5) & 31u, (t >> 10) & 31u);
        if ((v_flags & FLAG_RAW) == 0u) {
            /* modulation: (texel as 8 bits) x colour / 128, saturated, back to 5 bits */
            c5 = min(((c5 << 3) * col) >> 7, uvec3(255u)) >> 3;
        }
        mask |= t >> 15;
    } else {
        c5 = col >> 3;
    }
    o_color = vec4(vec3(c5) / 31.0, float(mask));
}
