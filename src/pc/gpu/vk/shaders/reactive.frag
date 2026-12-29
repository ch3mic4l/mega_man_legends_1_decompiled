#version 450
/* The two masks for what has no motion data; the definition is in reactive.h. */
layout(push_constant) uniform Push {
    vec4 value[5];      /* none, known, no record, lost, semi-transparent: reactive still, moved; transparency still, moved */
    float low, high, gain;
    float narrow;       /* 1: `reactive` takes the least "changed" of the pixel and its eight neighbours; 2: only beside a wide change */
    ivec2 place;        /* this picture's corner in the drawing pictures */
    ivec2 size;
    int kept;           /* there is a last picture */
    int deep;           /* there are depth pictures */
} pc;

layout(set = 0, binding = 0) uniform sampler2D u_from[6];   /* colour, velocity, the last picture's two; depth, the last picture's (1/SZ, 0 unknown) */

layout(location = 0) out float o_reactive;
layout(location = 1) out float o_transparency;

/* "changed" of the pixel p */
float changed_at(ivec2 p) {
    vec3 now = texelFetch(u_from[0], p + pc.place, 0).rgb;
    vec4 v = texelFetch(u_from[1], p + pc.place, 0);
    ivec2 q = p + ivec2(floor(v.xy + 0.5));
    float veil = min(v.b * pc.gain, 1.0);
    float changed = 1.0;

    if (pc.kept != 0 && all(greaterThanEqual(q, ivec2(0))) && all(lessThan(q, pc.size))) {
        vec3 least = vec3(1.0), most = vec3(0.0);
        vec3 least_now = vec3(1.0), most_now = vec3(0.0);   /* of the nine around p in this picture */
        float thin = 1.0, thick = 0.0;
        float least_veil = 1.0, most_veil = 0.0;    /* over both nines */
        int with = 0;       /* how many of the nine had a vector */
        float more = 0.0;   /* the cover of the nine around p less that of the nine of the last picture */
        int with_now = 0;
        float far = 1.0e9, near = 0.0, way = 0.0;   /* of both nines: the least and the largest 1/SZ, the longest vector's side */
        int empty = 0, solid = 0, behind = 0;   /* of both nines: nothing drawn, a vector, the backdrop */
        for (int y = -1; y <= 1; y++) {
            for (int x = -1; x <= 1; x++) {
                ivec2 at = clamp(q + ivec2(x, y), ivec2(0), pc.size - 1);
                vec3 c = texelFetch(u_from[2], at, 0).rgb;
                vec4 past = texelFetch(u_from[3], at, 0);
                float was = min(past.b * pc.gain, 1.0);
                vec4 here = texelFetch(u_from[1], clamp(p + ivec2(x, y), ivec2(0), pc.size - 1) + pc.place, 0);
                vec3 c_now = texelFetch(u_from[0], clamp(p + ivec2(x, y), ivec2(0), pc.size - 1) + pc.place, 0).rgb;
                float is = min(here.b * pc.gain, 1.0);
                more += is - was;
                with_now += int(here.a + 0.5) == 1 ? 1 : 0;
                least_veil = min(least_veil, min(is, was));
                most_veil = max(most_veil, max(is, was));
                with += int(past.a + 0.5) == 1 ? 1 : 0;
                empty += (int(here.a + 0.5) == 0 ? 1 : 0) + (int(past.a + 0.5) == 0 ? 1 : 0);
                solid += (int(here.a + 0.5) == 1 ? 1 : 0) + (int(past.a + 0.5) == 1 ? 1 : 0);
                behind += (abs(here.a - 2.25) < 0.125 ? 1 : 0) + (abs(past.a - 2.25) < 0.125 ? 1 : 0);
                if (pc.deep != 0) {
                    float deep = texelFetch(u_from[4], clamp(p + ivec2(x, y), ivec2(0), pc.size - 1) + pc.place, 0).r;
                    float deep_was = texelFetch(u_from[5], at, 0).r;
                    far = min(far, min(deep, deep_was));
                    near = max(near, max(deep, deep_was));
                }
                vec2 most_way = max(abs(here.xy), abs(past.xy));
                way = max(way, max(most_way.x, most_way.y));
                least = min(least, c);
                most = max(most, c);
                least_now = min(least_now, c_now);
                most_now = max(most_now, c_now);
                thin = min(thin, was);
                thick = max(thick, was);
            }
        }
        vec3 d = max(least - now, now - most);
        changed = clamp((max(d.r, max(d.g, d.b)) - pc.low) / (pc.high - pc.low), 0.0, 1.0);
        changed = max(changed, max(thin - veil, veil - thick));
        if (with == (int(v.a + 0.5) == 1 ? 0 : 9)) changed = 1.0;
        changed = max(changed, clamp(abs(more) - 5.0 * (most_veil - least_veil), 0.0, most_veil - least_veil));
        if (abs(with_now - with) >= 6) changed = 1.0;
        /* an edge between what has a vector and nothing drawn, and nothing else near */
        if (empty > 0 && solid > 0 && empty + solid == 18 && most_veil == 0.0) changed = 0.0;
        /* an edge between what stands still and the backdrop, there in both pictures */
        if (behind > 0 && with_now > 0 && with > 0 && empty + behind + solid == 18 && most_veil == 0.0 && way < 0.0625) changed = 0.0;
        /* an edge in depth of what stands still */
        if (pc.deep != 0 && solid == 18 && most_veil == 0.0 && way < 0.0625 && far > 0.0 && near > 1.25 * far) changed = 0.0;
        /* texels narrower than a pixel on what stands still, and the two nines share their colours */
        vec3 apart = max(least_now - most, least - most_now);
        if (v.a > 1.125 && v.a < 1.375 && solid == 18 && most_veil == 0.0 && way < 0.0625 && max(apart.r, max(apart.g, apart.b)) <= pc.low) changed = 0.0;
    }
    return changed;
}

void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    vec4 v = texelFetch(u_from[1], p + pc.place, 0);
    float veil = min(v.b * pc.gain, 1.0);
    float changed = changed_at(p);
    float least = changed;      /* of the nine; past the picture's edge there is no neighbour */
    if (pc.narrow != 0.0) {
        float c[25];            /* "changed" of the 5 x 5 around p; -1 past the picture's edge */
        for (int y = -2; y <= 2; y++) {
            for (int x = -2; x <= 2; x++) {
                ivec2 at = p + ivec2(x, y);
                c[(y + 2) * 5 + x + 2] = all(greaterThanEqual(at, ivec2(0))) && all(lessThan(at, pc.size)) ? changed_at(at) : -1.0;
            }
        }
        float core = 0.0;       /* the largest of the nine pixels' own least: what the library's widening brings back to p */
        for (int y = -1; y <= 1; y++) {
            for (int x = -1; x <= 1; x++) {
                float mid = c[(y + 2) * 5 + x + 2], low = mid;
                if (mid < 0.0) continue;
                for (int j = -1; j <= 1; j++) {
                    for (int i = -1; i <= 1; i++) {
                        float one = c[(y + j + 2) * 5 + x + i + 2];
                        if (one >= 0.0) low = min(low, one);
                    }
                }
                core = max(core, low);
                if (x == 0 && y == 0) least = low;
            }
        }
        if (pc.narrow == 2.0 && core < changed) least = changed;    /* a thin change: no wide one beside it brings the mark back */
    }
    int kind = min(int(v.a + 0.5), 3);
    vec4 value = mix(pc.value[kind], pc.value[4], veil);
    o_reactive = mix(value.x, value.y, least);
    o_transparency = mix(value.z, value.w, changed);
}
