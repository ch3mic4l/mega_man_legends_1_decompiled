#version 450
/* The one vertex shader (src/pc/gpu/vk/gpu_vk.c, "the pipeline"). A vertex is a PS1 VRAM position in
 * whole pixels; the VRAM image is `scale` times larger. The PS1 samples a pixel at its integer position, Vulkan at the
 * pixel's centre: moving every vertex by half a (scaled) pixel makes the two top-left fill rules cover the same pixels. */
layout(push_constant) uniform Push {
    float scale;        /* N: the VRAM image is 1024 N x 512 N */
    int clip_x0;        /* the draw area's first and last column inside VRAM (prim.frag: the span rules) */
    int clip_x1;
    float view_lo;      /* the viewport: a square of PS1 coordinates [view_lo, view_lo + view_size) on both axes, which holds */
    float view_size;    /* every position a vertex can have, so the driver clips no triangle (gpu_vk.c, objects_make) */
    int ink;
    float jitter_x, jitter_y;
} pc;

layout(location = 0) in ivec2 a_pos;    /* VRAM x, y (drawing offset already added) */
layout(location = 1) in ivec2 a_uv;     /* texture coordinates; a rectangle's may leave 0..255 (wrapped per pixel) */
layout(location = 2) in uvec4 a_col;    /* r, g, b (8 bit), flags */
layout(location = 3) in uvec4 a_tex;    /* texture page x, y and CLUT x, y in VRAM */
layout(location = 4) in ivec4 a_tri01;  /* the triangle's first two vertices (x, y, x, y), the same on its three vertices */
layout(location = 5) in ivec2 a_tri2;   /* its third */
layout(location = 6) in uvec4 a_mode;   /* the second flag byte (prim.frag: MODE_*), three bytes of E2 */
layout(location = 7) in ivec4 a_uv01;
layout(location = 8) in ivec4 a_uv23;
layout(location = 9) in vec4 a_exact;   /* the corner's exact place (gpu_vk_exact): x, y in VRAM pixels with their fraction, the
                                         * view depth (for the depth picture, plan row P4), and 1 when set, else 0 */

layout(location = 0) out vec3 v_col;
layout(location = 1) out vec2 v_uv;
layout(location = 2) flat out uint v_flags;
layout(location = 3) flat out uvec4 v_tex;
layout(location = 4) flat out ivec4 v_tri01;
layout(location = 5) flat out ivec2 v_tri2;
layout(location = 6) flat out uint v_mode;
layout(location = 7) flat out ivec4 v_uv01;
layout(location = 8) flat out ivec4 v_uv23;

#ifdef DEPTH_PICTURE
layout(location = 9) out float inverse_z;
#endif
#ifdef VELOCITY_PICTURE
/* the velocity picture (velocity.h; plan row P6): the corner's previous place minus this one in PS1 pixels, and the class */
layout(location = 10) in vec4 a_motion;
layout(location = 9) out vec2 v_motion;
layout(location = 10) flat out float v_class;
#endif

void main() {
#ifdef DEPTH_PICTURE
    inverse_z = a_exact.z > 0.0 ? 1.0 / max(a_exact.z, 1.0) : 0.0;
#endif
#ifdef VELOCITY_PICTURE
    v_motion = a_motion.xy * pc.scale;
    v_class = a_motion.z;
#endif
    /* The exact place only in the pass at scale: the native pass (scale 1), which textures and reads use, keeps the whole pixel.
     * A whole-pixel corner x and an exact corner at x.0 give the same position. */
    vec2 at = a_exact.w != 0.0 && pc.scale != 1.0 ? a_exact.xy : vec2(a_pos);
    // Only projected corners have a depth, including whole-pixel projections.
    // Move coverage in all three passes. The motion attribute stays in the
    // unshifted coordinate system, as required by the upscaler.
    vec2 pixel = (at - pc.view_lo) * pc.scale + 0.5;
    if (a_exact.z > 0.0 && pc.ink == 0)
        pixel += vec2(pc.jitter_x, pc.jitter_y);
    vec2 p = pixel / (pc.view_size * pc.scale);

    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
    v_col = vec3(a_col.rgb);
    v_uv = vec2(a_uv);
    v_flags = a_col.a;
    v_tex = a_tex;
    v_tri01 = a_tri01;
    v_tri2 = a_tri2;
    v_uv01 = a_uv01;
    v_uv23 = a_uv23;
    /* Bit 7: the corners drawn are not those of v_tri01 and v_tri2 (an exact place off the grid, or the upscaler's shift).
     * The native pass always draws the whole ones. */
    uint mode = a_mode.x & 127u;
    if (pc.scale != 1.0 && ((a_mode.x & 128u) != 0u || (a_exact.z > 0.0 && pc.ink == 0 && (pc.jitter_x != 0.0 || pc.jitter_y != 0.0))))
        mode |= 128u;
    v_mode = mode | (a_mode.y << 8) | (a_mode.z << 16) | (a_mode.w << 24);
}
