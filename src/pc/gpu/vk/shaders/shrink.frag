#version 450
/* "Smooth edges" (src/pc/gpu/vk/present.c, shrink_picture; docs/design-2.0/smooth-edges.md): one pixel of the picture shown is
 * the mean of the k x k samples drawn for it, taken in linear light (the sRGB curve), so an edge between a dark and a
 * bright face has the brightness the eye expects half way. A block of equal samples, which every flat picture is made of,
 * goes through untouched: no curve and no rounding. */
layout(push_constant) uniform Push {
    ivec4 place;    /* 0, 0 and the shrunk picture's size */
    ivec2 window;   /* the same size (present.vert) */
    int k;          /* samples a pixel in each direction */
} pc;

layout(set = 0, binding = 0) uniform sampler2D u_picture;

layout(location = 0) out vec4 o_color;

vec3 to_light(vec3 c) {
    return mix(pow((c + 0.055) / 1.055, vec3(2.4)), c / 12.92, lessThanEqual(c, vec3(0.04045)));
}

vec3 from_light(vec3 l) {
    return mix(1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, l * 12.92, lessThanEqual(l, vec3(0.0031308)));
}

void main() {
    ivec2 at = ivec2(gl_FragCoord.xy) * pc.k;
    vec3 first = texelFetch(u_picture, at, 0).rgb, sum = vec3(0.0);
    bool same = true;

    for (int y = 0; y < pc.k; y++) {
        for (int x = 0; x < pc.k; x++) {
            vec3 c = texelFetch(u_picture, at + ivec2(x, y), 0).rgb;

            same = same && c == first;
            sum += to_light(c);
        }
    }
    o_color = vec4(same ? first : floor(from_light(sum / float(pc.k * pc.k)) * 255.0 + 0.5) / 255.0, 1.0);
}
