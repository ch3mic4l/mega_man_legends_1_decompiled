#version 450
/* The presenter's filter (src/pc/gpu/vk/present.c). The sharp one works in integers, so which pixel of the picture a window
 * pixel shows never depends on a GPU's rounding. */
layout(push_constant) uniform Push {
    ivec4 place;
    ivec2 window;
    ivec2 picture;
    int smooth_filter;
} pc;

layout(set = 0, binding = 0) uniform sampler2D u_picture;

layout(location = 0) out vec4 o_color;

void main() {
    ivec2 i = ivec2(gl_FragCoord.xy) - pc.place.xy;

    if (pc.smooth_filter != 0) {
        o_color = vec4(textureLod(u_picture, (vec2(i) + 0.5) / vec2(pc.place.zw), 0.0).rgb, 1.0);
    } else {
        o_color = vec4(texelFetch(u_picture, ((2 * i + 1) * pc.picture) / (2 * pc.place.zw), 0).rgb, 1.0);
    }
}
