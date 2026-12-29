#ifndef PC_VK_VELOCITY_H
#define PC_VK_VELOCITY_H

#include "depth.h"
#include <stdlib.h>
#include <string.h>

/* The velocity picture (docs/design-2.0/motion-vectors.md; renderer-plan.md, row P6): beside the depth picture, the same
 * size, R16G16B16A16_SFLOAT. Per pixel, for the last solid write in GP0 order (depth.c's rules, by the same shader):
 *   r, g  where the surface point shown here was in the previous GAME frame MINUS where it is now, in pixels of this image
 *         (drawing pixels: PS1 pixels times the drawing scale; x to the right, y down). (0, 0) when not known.
 *   b     0, or with MML_VK_REACTIVE=1 what lies over the pixel half transparent (reactive.h, "cover")
 *   a     the class (PcMotionClass in src/pc/features/interp/motion.h): 0 nothing drawn here since the last clear, 1 a known
 *         vector, 2.. the reason there is none. 1.25: a known vector on a texture whose texels are narrower than a pixel of
 *         this image (more than 1.01 of them to a pixel along u or v, the steps to the right and down added up): the sample
 *         point decides which of them is seen (reactive.h). 2.25: no record, and drawn before anything 3D since the page's
 *         clear (known while the text layer is kept apart, gpu_vk_layers): the backdrop. velocity_unpack gives the class alone.
 * Developer switch, fixed for the life of the process. Off: no image, no buffer, no draw. */
static inline int vk_velocity_requested(void) {
    const char *value = getenv("MML_VK_VELOCITY");
    return value && !strcmp(value, "1");
}

/* one per vertex, at the same index as the colour draw's vertex */
typedef struct {
    float dx, dy;       /* previous place minus this one, in PS1 pixels */
    float cls;          /* the class, the same on a triangle's three vertices */
    float spare;
} VkVelocityVertex;

#ifdef MML_VK
/* depth_draw with the velocity vertices bound beside the colour draw's (binding 1) */
void velocity_draw(VkDepthPicture *p, VkCommandBuffer cmd, VkBuffer motion, unsigned first, unsigned count);
/* `count` pixels of four 16-bit floats, as depth_read left them in the staging buffer, to four floats each */
void velocity_unpack(const void *halves, float *out, size_t count);
#endif
#endif
