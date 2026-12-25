#version 450
/* The overlay's items on the window (src/pc/gpu/vk/present.c, "the overlay"): an item's own pixels, one for each pixel of the
 * window it covers (so nothing is filtered: it is as sharp as it was drawn), or one flat colour for the two steps of a message
 * window's inside. The blending is the pipeline's. */
layout(push_constant) uniform Push {
    ivec4 place;    /* the item in the window's pixels (present.vert) */
    ivec2 window;
    ivec2 picture;
    int flat_fill;
    vec4 color;
} pc;

layout(set = 0, binding = 0) uniform sampler2D u_picture;

layout(location = 0) out vec4 o_color;

void main() {
    if (pc.flat_fill < 0) {
        ivec2 pixel = ivec2(gl_FragCoord.xy) - pc.place.xy;
        o_color = texelFetch(u_picture, ((2 * pixel + 1) * pc.picture) / (2 * pc.place.zw), 0);
        return;
    }
    o_color = pc.flat_fill != 0 ? pc.color : texelFetch(u_picture, ivec2(gl_FragCoord.xy) - pc.place.xy, 0);
}
