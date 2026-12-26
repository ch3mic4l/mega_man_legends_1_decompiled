#version 450
/* The presenter's picture straight from the Vulkan GPU's VRAM image (src/pc/gpu/vk/present.c, "the game's picture"): the
 * display area, sample for sample, as the 8-bit colours the window shows. A 5-bit channel c is stored as c / 31 and shown as
 * (c << 3) | (c >> 2), the rule of src/pc/gpu/display.c, in integers. The area wraps at VRAM's edges as the display does. */
layout(push_constant) uniform Push {
    ivec4 place;    /* 0, 0 and the picture's size in samples */
    ivec2 window;   /* the same size (present.vert) */
    ivec2 origin;   /* the area's first sample in the image */
    int scale;      /* the image is 1024 scale x 512 scale */
} pc;

layout(set = 0, binding = 0) uniform sampler2D u_picture;

layout(location = 0) out vec4 o_color;

void main() {
    ivec2 at = (pc.origin + ivec2(gl_FragCoord.xy)) % (ivec2(1024, 512) * abs(pc.scale));
    vec4 sample_color = texelFetch(u_picture, at, 0);
    if (pc.scale < 0) { o_color = sample_color; return; }
    ivec3 c = ivec3(sample_color.rgb * 31.0 + 0.5);

    o_color = vec4(vec3((c << 3) | (c >> 2)) / 255.0, 1.0);
}
