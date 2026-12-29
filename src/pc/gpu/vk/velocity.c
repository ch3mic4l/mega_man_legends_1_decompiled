/* The velocity picture: a second VkDepthPicture, drawn, cleared and read by depth.c's functions under depth.c's rules (the
 * last solid write in GP0 order; holes, mask refusals and blended fragments leave the pixel alone; fills, uploads and copies
 * clear their footprint to "nothing drawn"). What a pixel holds: velocity.h. The vector is the triangle's three corner
 * vectors weighted as the colour draw weights its texture coordinates (in screen space, as the PS1 does), so it says where
 * the texel shown here was shown before. */
#ifdef MML_VK
#include "velocity.h"
#include <math.h>
#include <stdint.h>

void velocity_draw(VkDepthPicture *p, VkCommandBuffer cmd, VkBuffer motion, unsigned first, unsigned count) {
    VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(cmd, 1, 1, &motion, &zero);
    depth_draw(p, cmd, first, count);
}

static float half(uint16_t h) {
    int e = (h >> 10) & 31, m = h & 1023;
    float v = e == 0 ? ldexpf((float)m, -24) : e == 31 ? (m ? NAN : INFINITY) : ldexpf((float)(m + 1024), e - 25);
    return h & 0x8000 ? -v : v;
}

void velocity_unpack(const void *halves, float *out, size_t count) {
    const uint16_t *in = halves;
    for (size_t i = 0; i < 4 * count; ++i) out[i] = half(in[i]);
    /* the quarter of a fine texture is for the mask alone */
    for (size_t i = 0; i < count; ++i) if (out[4 * i + 3] == 1.25f || out[4 * i + 3] == 2.25f) out[4 * i + 3] -= 0.25f;
}
#else /* !MML_VK */
typedef int velocity_not_built;
#endif
