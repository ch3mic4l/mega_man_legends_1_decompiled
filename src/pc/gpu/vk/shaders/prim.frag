#version 450
/* The one fragment shader (src/pc/gpu/vk/gpu_vk.c). It works in the PS1's integers: 5-bit channels and the mask bit,
 * stored in the RGBA8 VRAM image as c / 31 and 0 or 1. A pixel that is blended (the four semi-transparency modes) or
 * tested ("check mask before draw") reads the old pixel from the copy of VRAM that textures are read from: gpu_vk.c
 * brings the copy up to date before such a primitive, and the pipeline has no blending of its own. The rules and their names (R9, R10, R15) are
 * src/pc/gpu/gpu_soft.c's. */
layout(push_constant) uniform Push {
    float scale;
    int clip_x0;
    int clip_x1;
    float view_lo;
    float view_size;
    int ink;
} pc;

layout(set = 0, binding = 0) uniform sampler2D u_vram[3];  /* 0, 1: the copy of VRAM that textures, CLUTs and old pixels are read from; 2: the sharp pictures (gpu_vk_pictures) */

layout(location = 0) in vec3 v_col;
layout(location = 1) in vec2 v_uv;
layout(location = 2) flat in uint v_flags;
layout(location = 3) flat in uvec4 v_tex;
layout(location = 4) flat in ivec4 v_tri01;
layout(location = 5) flat in ivec2 v_tri2;
layout(location = 6) flat in uint v_mode;
layout(location = 7) flat in ivec4 v_uv01;     /* a sprite's four texture coordinates; else what the triangle's corners hold (round_at) */
layout(location = 8) flat in ivec4 v_uv23;

#ifdef DEPTH_PICTURE
layout(location = 9) in float inverse_z;
layout(location = 0) out float o_depth;
#elif defined(VELOCITY_PICTURE)
layout(location = 9) in vec2 v_motion;
layout(location = 10) flat in float v_class;
layout(location = 0) out vec4 o_velocity;
#elif defined(REACTIVE_PICTURE)
layout(location = 0) out vec4 o_cover;
#else
layout(location = 0) out vec4 o_color;
#endif

const uint FLAG_TEXTURED = 1u;
const uint FLAG_RAW = 2u;
const uint FLAG_SET_MASK = 4u;
/* bits 4-5: the texture's colour depth (0 = 4-bit CLUT, 1 = 8-bit CLUT, 2 = 15-bit); 3 on a sprite: a 4-bit cell of the font page with a
 * sharp picture, which the pass at scale draws in its place */
const uint PICTURE = 0x39u;

const uint MODE_SEMI = 1u;          /* a semi-transparent command; bits 1-2: the mode (0 B/2+F/2, 1 B+F, 2 B-F, 3 B+F/4) */
const uint MODE_MASK_CHECK = 8u;    /* "check mask before draw": a pixel whose bit 15 is set stays */
const uint MODE_PAIRS = 16u;        /* R10: a textured Gouraud polygon without dither takes its colour once per two pixels */
const uint MODE_SPAN = 32u;         /* a polygon without dither: R15's lone pixel exists (v_tri* hold the triangle) */

const uint MODE_DITHER = 64u;
const uint MODE_OFF_GRID = 128u;    /* the corners drawn are not the whole pixels of v_tri* (prim.vert) */
const int matrix4[16] = int[16](-4, 0, -3, 1, 2, -2, 3, -1, -3, 1, -4, 0, 3, -1, 2, -2);

uint word16(vec4 t) {
    uvec3 c = uvec3(t.rgb * 31.0 + 0.5);

    return c.r | (c.g << 5) | (c.b << 10) | (t.a > 0.5 ? 0x8000u : 0u);
}

/* the 16-bit VRAM word at PS1 position p (wrapping as VRAM does), from the native snapshot */
uint vram16(ivec2 p) {
    return word16(texelFetch(u_vram[1], ivec2(p.x & 1023, p.y & 511), 0));
}

/* ceil(n / d) for d > 0, on non-negative operands only (the rounding of a negative integer division is not relied on) */
int ceil_div(int n, int d) {
    return n >= 0 ? (n + d - 1) / d : -((-n) / d);
}

/* The first and the last pixel of the triangle on row y, inside the draw area: gpu_soft.c's coverage rule (a pixel on a
 * top or left edge is inside, on a bottom or right edge not) solved for x. Empty rows give first > last. */
ivec2 row_span(int y, ivec2 a, ivec2 b, ivec2 c) {

    int lo = pc.clip_x0, hi = pc.clip_x1;

    if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) < 0) {
        ivec2 t = b;

        b = c;
        c = t;
    }
    for (int k = 0; k < 3; k++) {
        ivec2 p = k == 0 ? b : k == 1 ? c : a;      /* the edge from p to q; inside is where its function is positive */
        ivec2 q = k == 0 ? c : k == 1 ? a : b;
        int ex = q.x - p.x, ey = q.y - p.y, n = ex * (y - p.y);

        if (ey < 0) {
            lo = max(lo, p.x + ceil_div(-n, -ey));       /* a left edge: on it counts as inside */
        } else if (ey > 0) {
            hi = min(hi, p.x + ceil_div(n, ey) - 1);     /* a right edge: on it counts as outside */
        }
    }
    return ivec2(lo, hi);
}

/* psx-spx, "Semi-transparency", as gpu_soft.c's blend: per 5-bit channel, B the old pixel, F the new one */
ivec3 blend(ivec3 b, ivec3 f, uint abr) {
    if (abr == 0u) {
        return (b + f) >> 1;
    }
    if (abr == 1u) {
        return min(b + f, ivec3(31));
    }
    if (abr == 2u) {
        return max(b - f, ivec3(0));
    }
    return min(b + (f >> 2), ivec3(31));
}

int cross2(ivec2 a, ivec2 b) {
    return a.x * b.y - a.y * b.x;
}

/* floor(v + half / 2) of a value v that is linear over the triangle and a, b, c at its corners, at the scaled pixel p, exactly: a tie
 * goes up on every card, whichever way the value runs, as in gpu_soft.c's R9. The card's v, a hair off to either side, only says which
 * whole number to measure from; the distance from it is taken in integers. That distance times twice the area is below 2^31 for any
 * triangle, however thin (renderer-plan.md, "Ties"), so the products may wrap: their sum is right modulo 2^32. */
ivec3 round_at(vec3 v, int half_, ivec3 a, ivec3 b, ivec3 c, ivec2 p) {
    ivec3 e = ivec3(floor(v + 0.5 * float(half_)));

    if ((v_flags & 8u) != 0u || (v_mode & MODE_OFF_GRID) != 0u) {
        return e;
    }
    if (a == b && b == c) {
        return a;
    }
    int n = int(pc.scale);
    ivec2 pa = v_tri01.xy * n - p, pb = v_tri01.zw * n - p, pc_ = v_tri2 * n - p;
    int wa = cross2(pb, pc_), wb = cross2(pc_, pa), wc = cross2(pa, pb), area = wa + wb + wc;
    ivec3 over = 2 * (wa * a + wb * b + wc * c) - (2 * e - half_) * area;

    if (area < 0) {
        over = -over;
        area = -area;
    }
    /* floor(over / (2 area)): divide only what is not negative, then restore the sign */
    ivec3 q = max(over, -1 - over) / (2 * max(area, 1));
    return e + ivec3(mix(q, -1 - q, lessThan(over, ivec3(0))));
}

uint lookup(ivec2 uv) {
    uv &= 255;
    ivec2 page = ivec2(v_tex.xy);
    ivec2 clut = ivec2(v_tex.zw);
    uint depth = (v_flags >> 4) & 3u;
    uint t;

    /* E2 replaces selected bits of each byte before page addressing and CLUT packing. */
    int window = int(v_mode >> 8);
    ivec2 bits = (ivec2(window, window >> 5) & 31) << 3;
    ivec2 offset = ivec2(window >> 10, window >> 15) << 3;
    uv = (uv & ~bits) | (offset & bits);
    if (depth == 0u || depth == 3u) {
        uint hw = vram16(page + ivec2(uv.x >> 2, uv.y));

        t = vram16(clut + ivec2(int((hw >> uint((uv.x & 3) * 4)) & 15u), 0));
    } else if (depth == 1u) {
        uint hw = vram16(page + ivec2(uv.x >> 1, uv.y));

        t = vram16(clut + ivec2(int((hw >> uint((uv.x & 1) * 8)) & 255u), 0));
    } else {
        t = vram16(page + uv);
    }
    return t;
}

ivec3 channels(uint t) {
    return ivec3(int(t & 31u), int((t >> 5) & 31u), int((t >> 10) & 31u));
}

/* Filtering happens after palette expansion. Do not bleed transparent or
 * differently masked neighbours into the selected texel. */
vec3 tap(ivec2 uv, uint centre) {
    uint t = lookup(uv);
    return vec3(channels(t == 0u || ((t ^ centre) & 32768u) != 0u ? centre : t));
}

void main() {
    bool nativePass = pc.scale == 1.0;
    bool sprite = (v_flags & 8u) != 0u;
    bool exact = nativePass || sprite;
    vec2 sampleUV = v_uv;
    ivec2 pix = ivec2(gl_FragCoord.xy);
    bool dither = (v_mode & MODE_DITHER) != 0u && (exact || (v_flags & 128u) != 0u);
    ivec2 cell = (pix / int(pc.scale)) & 3;
    int bias = dither ? matrix4[cell.y * 4 + cell.x] : 0;
    vec3 fcol = v_col;
    vec3 dcol = dFdx(v_col);            /* taken before any branch or discard, where a derivative is defined */
#ifdef VELOCITY_PICTURE
    vec2 foot = fwidth(v_uv);           /* texels a drawn pixel takes in, along u and v */
#endif
    bool semi = (v_mode & MODE_SEMI) != 0u;
    uint abr = (v_mode >> 1) & 3u;
    uint mask = (v_flags & FLAG_SET_MASK) != 0u ? 1u : 0u;
    uint old = 0u;
    bool lone = false;
    ivec3 c5, b5, front = ivec3(0);

    bool picture = !nativePass && (v_flags & PICTURE) == PICTURE;
    vec4 art = vec4(0.0);

    if (picture) {
        /* whole steps of 1 / scale: a sprite's corners lie on whole PS1 pixels. Rows 48.. and 84.. of the page stand one below the other. */
        ivec2 q = ivec2(floor(v_uv * pc.scale + 0.5));

        q.y -= (q.y < 84 * int(pc.scale) ? 48 : 72) * int(pc.scale);
        art = texelFetch(u_vram[2], q, 0);
        if (art.a == 0.0) discard;
        art.rgb = min(art.rgb * v_col / 128.0, vec3(1.0));      /* as the game dims a letter */
    }
    if (picture || semi || (v_mode & MODE_MASK_CHECK) != 0u) {
        old = word16(nativePass ? texelFetch(u_vram[1], pix, 0) : texelFetch(u_vram[0], pix, 0));
        if ((v_mode & MODE_MASK_CHECK) != 0u && (old & 0x8000u) != 0u) {
            discard;
        }
    }
    b5 = ivec3(int(old & 31u), int((old >> 5) & 31u), int((old >> 10) & 31u));
    ivec2 at = pix;
    if (sprite) {
        pix /= int(pc.scale);
        if ((v_flags & FLAG_TEXTURED) != 0u) {
            /* Evaluate at the native pixel, even across the diagonal. Integer
             * weights preserve half-texel ties at odd scales and both flips. */
            ivec2 a = v_tri01.xy, b = v_tri01.zw, c = v_tri2;
            ivec2 size = abs(c - b);
            int area = size.x * size.y;
            int wb = b.x == a.x ? abs(pix.y-a.y)*size.x : abs(pix.x-a.x)*size.y;
            int wc = c.x == a.x ? abs(pix.y-a.y)*size.x : abs(pix.x-a.x)*size.y;
            int wd = max(0, wb + wc - area);
            ivec2 total = (area-wb-wc+wd)*v_uv01.xy + (wb-wd)*v_uv01.zw
                        + (wc-wd)*v_uv23.xy + wd*v_uv23.zw;
            /* floor(total/area + 1/2). Flipped rectangles can cross zero.
             * Divide only nonnegative integers, then restore the sign. */
            ivec2 num = 2 * total + area;
            ivec2 q = max(num, -1 - num) / (2 * area);
            sampleUV = vec2(mix(q, -1 - q, lessThan(num, ivec2(0))));
        }
    }
    if (exact && (v_mode & (MODE_PAIRS | MODE_SPAN)) != 0u) {
        ivec2 a = v_tri01.xy, b = v_tri01.zw, c = v_tri2;
        ivec2 span = row_span(pix.y, a, b, c);
        if (sprite && (pix.x < span.x || pix.x > span.y)) {
            /* The integer sample falls across the sprite's diagonal. */
            ivec2 sum = min(a, min(b, c)) + max(a, max(b, c));
            span = row_span(pix.y, sum - a, sum - b, sum - c);
        }
        int odd = (pix.x - span.x) & 1;

        if ((v_mode & MODE_PAIRS) != 0u && odd != 0) {
            fcol -= dcol;
            at.x--;                     /* R10: the colour of the pixel to the left (the colour is linear along the row) */
        }
        lone = (v_mode & MODE_SPAN) != 0u && pix.x == span.y && odd == 0;
    }
    /* what a polygon's corners hold (gpu_vk.c, put_vertex): bytes u, v, then r, g, then b */
    ivec4 lo = v_uv01, hi = v_uv23;
    ivec3 col = clamp(round_at(fcol, 1, ivec3(lo.w, lo.w >> 8, hi.z) & 255, ivec3(hi.x, hi.x >> 8, hi.z >> 8) & 255,
                               ivec3(hi.y, hi.y >> 8, hi.w) & 255, at), 0, 255);

    if ((v_flags & FLAG_TEXTURED) != 0u) {
        /* Polygon UVs are convex combinations of unsigned bytes. Keep
         * roundoff just below zero from wrapping to the opposite edge.
         * Rectangles, in contrast, can deliberately cross a page edge. */
        if (!exact) sampleUV = clamp(sampleUV, 0.0, 255.0);
        /* Nearest uses the same texel centres at every scale. Only the
         * four-tap filter needs the lower corner of the footprint. */
        bool filtered = !exact && (v_flags & 64u) != 0u;
        ivec2 corner = round_at(vec3(sampleUV, 0.25), filtered ? 0 : 1, ivec3(lo.x, lo.x >> 8, 0) & 255,
                                ivec3(lo.y, lo.y >> 8, 0) & 255, ivec3(lo.z, lo.z >> 8, 0) & 255, ivec2(gl_FragCoord.xy)).xy;
        ivec2 uv = corner & 255;
        uint t = lookup(uv);
        if (t == 0u && !picture) {
            discard;    /* texel 0000h is fully transparent; a sharp picture has its own edge, wider than the cell's letter */
        }
        ivec3 t5 = channels(t);
        if (filtered) {
            vec2 f = clamp(sampleUV - vec2(corner), 0.0, 1.0);
            vec3 top = mix(vec3(t5), tap(uv + ivec2(1, 0), t), f.x);
            vec3 bottom = mix(tap(uv + ivec2(0, 1), t), tap(uv + ivec2(1, 1), t), f.x);
            t5 = ivec3(mix(top, bottom, f.y) + 0.5);
        }

        semi = semi && (t & 0x8000u) != 0u;     /* the texel's bit 15 chooses per pixel */
        if ((v_flags & FLAG_RAW) != 0u) {
            front = abr == 3u ? t5 >> 2 : t5;
            c5 = semi ? blend(b5, t5, abr) : t5;
        } else if (semi && dither) {
            /* R15: blend before saturation and dithering, with three fractional bits. */
            ivec3 b = b5 << 3, f = ((t5 << 3) * col) >> 7;
            ivec3 r = abr == 0u ? (b + f) >> 1 : abr == 1u ? b + f : abr == 2u ? b - f : b + (f >> 2);

            front = abs(((r + bias) >> 3) - (abr == 0u ? b5 >> 1 : b5));
            c5 = clamp(r + bias, 0, 255) >> 3;
        } else if (semi) {
            /* R15: the modulated texel enters the blend unsaturated, only the result is saturated; a lone pixel (the last
             * of a span of odd length) keeps 5 * c fraction bits in channel c; B+F/4 quarters the texel first */
            ivec3 sh = lone ? ivec3(0, 5, 10) : ivec3(0);
            ivec3 bb = b5 << sh, tt = t5 << sh;
            ivec3 f = (tt * col) >> 7;
            ivec3 r = abr == 0u ? (bb + f) >> 1 : abr == 1u ? bb + f : abr == 2u ? bb - f : bb + (((tt >> 2) * col) >> 7);

            front = abs((r >> sh) - (abr == 0u ? b5 >> 1 : b5));
            c5 = min(max(r, ivec3(0)) >> sh, ivec3(31));
        } else {
            /* modulation: (texel as 8 bits) x colour / 128, saturated, back to 5 bits */
            c5 = clamp(min(((t5 << 3) * col) >> 7, ivec3(255)) + bias, 0, 255) >> 3;
        }
        mask |= t >> 15;
    } else {
        c5 = clamp(col + bias, 0, 255) >> 3;
        if (semi) {
            front = abr == 3u ? c5 >> 2 : c5;
            c5 = blend(b5, c5, abr);
        }
    }
    if (picture) {
        c5 = ivec3(art.rgb * 31.0 + 0.5);
        mask = art.a >= 0.5 ? mask : old >> 15;
    }
#ifdef DEPTH_PICTURE
    if (semi) discard;
    o_depth = inverse_z;
#elif defined(VELOCITY_PICTURE)
    if (semi) discard;
    /* A quarter on top of a known vector's class: the texels here are narrower than a drawn pixel (velocity.h, "a"). */
    bool fine = v_class == 1.0 && (v_flags & FLAG_TEXTURED) != 0u && max(foot.x, foot.y) > 1.01;
    o_velocity = vec4(v_class == 1.0 ? v_motion : vec2(0.0), 0.0, fine ? 1.25 : v_class);
#elif defined(REACTIVE_PICTURE)
    /* reactive.h, "cover": the pipeline adds blue to what is there times alpha, and writes blue only */
    ivec3 change = abs(c5 - b5);
    o_cover = semi ? vec4(0.0, 0.0, float(max(change.r, max(change.g, change.b))) / 31.0, 1.0) : vec4(0.0);
#else
    if (picture) {
        /* A soft edge: part picture, part what is there already. In the ink layer (below) a pixel covers as much as it holds. */
        if (pc.ink == 2) discard;
        o_color = pc.ink == 0 ? vec4(mix(texelFetch(u_vram[0], ivec2(gl_FragCoord.xy), 0).rgb, art.rgb, art.a), float(mask))
                              : vec4((128.0 * art.a + 4.0 * 31.0 * art.rgb * art.a) / 255.0, art.a);
    } else if (pc.ink == 0) {
        o_color = vec4(vec3(c5) / 31.0, float(mask));
    } else {
        if ((pc.ink == 2) != (semi && abr == 2u)) discard;
        // Bias signed colour by 128. The destination supplies k*128.
        float coverage = !semi ? 1.0 : abr == 0u ? 0.5 : 0.0;
        vec3 contribution = vec3(semi ? front : c5);
        if (semi && abr == 0u) contribution = vec3(c5) - 0.5 * vec3(b5);
        o_color = vec4((128.0 * coverage + 4.0 * contribution) / 255.0, coverage);
    }
#endif
}
