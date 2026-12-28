#ifndef PC_UPSCALE_H
#define PC_UPSCALE_H

#ifdef __cplusplus
extern "C" {
#endif

struct VkDev;
struct VkImage_T;
struct VkCommandBuffer_T;

typedef enum { UPSCALE_23, UPSCALE_31 } UpscaleVersion;
typedef struct {
    unsigned width, height, output_width, output_height;
} UpscaleSize;

/* One renderer thread, one history. All four images belong to the open device.
 * Single mip/layer, sampled RGBA8 UNORM, R32F (1/SZ, unknown = 0), RG32F
 * (previous minus current, in drawn pixels), in shader read layout.
 * Output is storage RGBA8 UNORM in GENERAL. Supply a recording command buffer
 * outside a render pass. Complete previous submissions before the next call. */
typedef struct {
    struct VkCommandBuffer_T *commands;
    struct VkImage_T *colour, *depth, *motion, *output;
    float jitter_x, jitter_y, milliseconds, projection_h;
    int reset;
    /* The masks for what has no motion data (src/pc/gpu/vk/reactive.h), both or neither: R8 UNORM, drawn size, in shader
     * read layout, of this same picture. NULL: the library takes them as empty. */
    struct VkImage_T *reactive, *transparency;
} UpscaleFrame;

/* Query the kit before drawing. Offsets are render pixels, positive down. */
int upscale_jitter(UpscaleSize size, unsigned index, float *x, float *y);

/* NULL means success. Otherwise the returned static string explains why.
 * Probe does not replace a live history. name receives the kit's version.
 * Every open starts fresh. On run failure discard the entire command buffer
 * and output. On submission failure call close before trying again. */
const char *upscale_probe(struct VkDev *dev, UpscaleVersion version, int have_inputs, char name[32]);
const char *upscale_open(struct VkDev *dev, UpscaleVersion version, UpscaleSize size);
const char *upscale_run(const UpscaleFrame *frame);
const char *upscale_close(void);

#ifdef __cplusplus
}
#endif
#endif
