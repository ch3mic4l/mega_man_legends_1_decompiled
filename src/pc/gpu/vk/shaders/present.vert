#version 450
/* The presenter's quad (src/pc/gpu/vk/present.c): the picture's place in the window, in the window's pixels. */
layout(push_constant) uniform Push {
    ivec4 place;    /* x, y, width, height; x and y may be negative (a picture larger than the window) */
    ivec2 window;
    ivec2 picture;
    int smooth_filter;
} pc;

void main() {
    vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    vec2 p = (vec2(pc.place.xy) + corner * vec2(pc.place.zw)) / vec2(pc.window);

    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
