#ifndef PC_VK_REACTIVE_H
#define PC_VK_REACTIVE_H

#include "velocity.h"

/* The mask for what has no motion data (docs/design-2.0/upscalers-plan.md, "The mask"; plan row U2-6): two pictures of one
 * byte a pixel (R8_UNORM), the size of the drawn picture, that a temporal upscaler takes beside colour, depth and motion:
 * `reactive` and `transparency`. Definition, for the pixel p of the picture just drawn:
 *   cover    how much the semi-transparent fragments since the last solid write changed the pixel: the sum over them of the
 *            largest channel's change, 0..1 a fragment. It lies in the velocity picture's third channel (prim.frag,
 *            REACTIVE_PICTURE), which is 0 while this switch is off.
 *   changed  0..1: how far p's colour lies outside the colours the last picture had in the 3 x 3 pixels around the place the
 *            vector names (p itself without a vector): the largest channel's distance to their range, 0 up to `low`, 1 from
 *            `high` on. 1 when there is no last picture or the place is outside it.
 *            Or, if that is more, how far min(cover * gain, 1) lies outside the values it had in the same 3 x 3 pixels: a veil
 *            that came or went is a change also where the grain under it hides the colour.
 *            And 1 where p has a vector and none of the 3 x 3 pixels had one, or the other way round: a thing without motion data
 *            came or went, whatever its colour.
 *            The nine places allow for a sample point that moves by up to a pixel, and hide the first pixel of an edge that
 *            moved. So the nine around p in this picture are held against them too, as a whole: 1 where the number that have a
 *            vector differs by 6 or more, and for min(cover * gain, 1), with r the range of its values in both nines, the
 *            difference of the two sums less 5 r, at least 0 and at most r. An edge that moved by one pixel differs by 3 of 9
 *            (a corner by 5), by two pixels 6.
 *            But 0, whatever the above says, at an edge against nothing: where all eighteen pixels of the two nines have a vector
 *            or nothing drawn in them (REACTIVE_NONE), both kinds are there, and no veil. The upscaler has depth and motion for
 *            both sides of such an edge and needs no mark; the moving sample point makes a wall seen edge-on, a pixel wide or
 *            less, come and go there while nothing moves, and a mark each time takes its past away: it flickers.
 *            And 0 at an edge of what stands still against the backdrop: where all eighteen have a vector, none of them 1/16 of a
 *            drawn pixel long, or nothing drawn, or the backdrop in them (no record, and drawn before anything 3D: velocity.h),
 *            a vector in each of the two nines, the backdrop in one, and no veil. A crack between two walls,
 *            thinner than a pixel, shows the sky at some sample points and not at others. Where the standing thing itself went,
 *            one nine has no vector: marked.
 *            And 0 at an edge in depth of what stands still, for the same reason: where all eighteen have a vector, none of them
 *            1/16 of a drawn pixel long in x or y, and a depth, the largest 1/SZ over 1.25 times the least, and no veil. Without
 *            the depth picture (MML_VK_DEPTH, a developer's choice) this rule does not exist.
 *            And 0 on a texture finer than the picture, where it stands still: p has a known vector and texels narrower than a
 *            pixel (the velocity picture's fourth channel, velocity.h), all eighteen have a vector, none of them 1/16 of a drawn
 *            pixel long, no veil, and the two nines share their colours: in no channel is the least of the one more than `low` over
 *            the largest of the other. Texels at least a pixel wide are always somewhere in a nine, wherever the sample point is;
 *            narrower ones come and go with it, and a mark each time takes their past away.
 *   value    for each picture and each class a pair (still, moved): still + (moved - still) * changed. The class is the
 *            velocity picture's; REACTIVE_SEMI's pair is mixed in by cover * gain (at most 1).
 *   narrow   1: `reactive` takes, in place of "changed", the least "changed" of the pixel and its eight neighbours (those
 *            inside the picture). FSR 3.1 gives each pixel the largest `reactive` of the nine around it and takes the pixel's
 *            gathered past away for about four pictures (its prepare-reactivity pass: DilateReactiveMasks, UpdateAccumulation):
 *            a mark as wide as the change costs the unchanged pixels beside it their past. One pixel narrower, the library's
 *            own widening ends where the change ends. `transparency`, which it reads as it is, is not narrowed.
 *            2: the same, but only where that widening brings the mark back: where the largest "least" of the nine around the
 *            pixel is under the pixel's own "changed" (a change under three pixels wide: the strip a slow thing leaves, a
 *            line), the pixel keeps "changed". With 1 such a change has no mark at all and its ghost stays.
 * The last picture is a copy this file keeps, never the game's other display buffer.
 * Developer switch, fixed for the life of the process; needs the velocity picture. Off: no image, no pipeline, no draw. */
static inline int vk_reactive_requested(void) {
    const char *value = getenv("MML_VK_REACTIVE");
    return value && !strcmp(value, "1") && vk_velocity_requested();
}

enum { REACTIVE_NONE, REACTIVE_KNOWN, REACTIVE_NO_RECORD, REACTIVE_LOST, REACTIVE_SEMI, REACTIVE_KINDS };

/* pushed to reactive.frag as it stands */
typedef struct VkReactiveTable {
    float value[REACTIVE_KINDS][4];     /* reactive still, moved; transparency still, moved */
    float low, high, gain;
    float narrow;
} VkReactiveTable;

/* The values in use, by UpscaleVersion (src/pc/features/upscale/upscale.h): the two versions read the pictures differently. */
extern const VkReactiveTable vk_reactive_tables[2];

#ifdef MML_VK
typedef struct {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    VkImageLayout layout;
} VkReactiveImage;

typedef struct {
    VkPipeline cover;               /* draws into the velocity picture's third channel */
    VkShaderModule cover_fs;
    VkReactiveImage image[5];       /* reactive, transparency, the last picture's colour, its velocity picture (cover and class), its depth */
    VkRenderPass pass;
    VkFramebuffer fb;
    VkDescriptorSetLayout set_layout;
    VkDescriptorPool pool;
    VkDescriptorSet set;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkShaderModule vs, fs;
    VkSampler sampler;
    VkExtent2D size;
    int deep;                       /* made with a depth picture */
    int kept;                       /* image[2] to image[4] hold a picture */
    int built;                      /* the two masks hold one */
} VkReactive;

/* The images and the pipeline for pictures of `size`; `colour`, `velocity` and `depth` (or none) are the whole drawing pictures. Adds the memory
 * taken to *allocated. A Vulkan failure is returned; what was made is still there (reactive_drop). */
VkResult reactive_make(VkReactive *r, const VkDev *dev, VkExtent2D size, VkImageView colour, VkImageView velocity, VkImageView depth,
                       VkDeviceSize *allocated);
/* everything but the cover pipeline, which lives with the other drawing pipelines */
void reactive_drop(VkReactive *r, VkDevice device);
/* Outside a render pass, colour, velocity and depth in shader-read layout. The masks end in shader-read layout. */
void reactive_build(VkReactive *r, VkCommandBuffer cmd, unsigned x, unsigned y, const VkReactiveTable *table);
/* Afterwards, with all three in transfer-source layout: keeps the picture at (x, y) as the last one. */
void reactive_keep(VkReactive *r, VkCommandBuffer cmd, VkImage colour, VkImage velocity, VkImage depth, unsigned x, unsigned y);
/* The next builds read these instead, while no command buffer that uses the masks is pending. */
void reactive_from(VkReactive *r, VkDevice device, VkImageView colour, VkImageView velocity, VkImageView depth);
/* mask 0 or 1 into the buffer, one byte a pixel; ends in shader-read layout again */
void reactive_read(VkReactive *r, VkCommandBuffer cmd, int mask, VkBuffer buffer);

/* What FSR 2.3 and 3.1 read of one display page (docs/design-2.0/upscalers-plan.md, "Live"): 320 x 240 PS1 pixels at the drawing
 * scale, taken before the first text or picture of the screen goes over the 3D world. Taken again, the page starts anew. */
typedef struct {
    VkReactiveImage colour;     /* as drawn: a 5-bit channel c is c / 31 */
    VkReactiveImage depth;      /* R32F, 1/SZ, 0 unknown */
    VkReactiveImage motion;     /* RG32F, previous minus current, drawn pixels */
    VkReactiveImage velocity;   /* the velocity picture itself, for the masks */
} VkWorldPage;

VkResult world_make(VkWorldPage *p, const VkDev *dev, VkExtent2D size, VkDeviceSize *allocated);
void world_drop(VkWorldPage *p, VkDevice device);
/* Outside a render pass, the three whole drawing pictures in transfer-source layout: the rectangle of the page's size whose
 * first line is `y`. All four end in shader-read layout. */
void world_take(VkWorldPage *p, VkCommandBuffer cmd, VkExtent2D size, VkImage colour, VkImage depth, VkImage velocity, unsigned y);
/* After reactive_build from this page: keeps it as the last picture. The page ends in shader-read layout again. */
void world_was(VkWorldPage *p, VkReactive *r, VkCommandBuffer cmd);
#endif
#endif
