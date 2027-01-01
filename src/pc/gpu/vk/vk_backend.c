/* The Vulkan GPU behind a header without Vulkan types (vk_backend.h): gpu_vk.h's calls in a build with MML_VK, the answer "not in
 * this build" in any other. */
#include "vk_backend.h"

#include <stdio.h>
#include <string.h>

#include "gpu_vk.h"
#ifdef MML_VK
#include "gpu_vk_share.h"
#endif

static const char *injected;

int vkback_upscaler(struct VkDev **device, unsigned *generation) {
    *device = NULL;
    *generation = 0;
#ifdef MML_FSR
    if (!injected) *device = vkdev_find(gpu_vk_on, generation);
    return 1;
#else
    return 0;
#endif
}

#ifdef MML_VK
void vkback_layers(int enabled) { gpu_vk_layers(enabled); }
void vkback_projected(int any) { gpu_vk_projected(any); }
void vkback_between_discard(void) { gpu_vk_between_discard(); }
int vkback_between_seeds(u32 count) { return !injected && gpu_vk_between_seeds(count); }
int vkback_between_ready(u32 step) { return !injected && gpu_vk_between_ready(step); }
int vkback_between_room(void) { return gpu_vk_between_room(); }
int vkback_between_begin(void) { return !injected && gpu_vk_between_begin(); }
void vkback_between_extra(int on) { gpu_vk_between_extra(on); }
int vkback_between_end(void) { return !injected && gpu_vk_between_end(); }
int vkback_between_pixels(u32 *out) { return !injected && gpu_vk_between_pixels(out); }
int vkback_depth_aside(int on) { return !injected && gpu_vk_depth_aside(on); }
void vkback_inputs(int on) { gpu_vk_inputs(on); }
int vkback_inputs_made(void) { return !injected && gpu_vk_inputs_made(); }
u32 vkback_generation(void) { return gpu_vk_generation(); }
u32 vkback_page_clears(int page) { return gpu_vk_page_clears(page); }
int vkback_page_world(int page) { return gpu_vk_world_at(0, page ? 256 : 0, 320, 240); }
void vkback_unshifted(void) { (void)gpu_vk_jitter(0, 0); }
#else
void vkback_layers(int enabled) { (void)enabled; }
void vkback_projected(int any) { (void)any; }
void vkback_between_discard(void) {}
int vkback_between_seeds(u32 count) { (void)count; return 0; }
int vkback_between_ready(u32 step) { (void)step; return 0; }
int vkback_between_room(void) { return 1; }
int vkback_between_begin(void) { return 0; }
void vkback_between_extra(int on) { (void)on; }
int vkback_between_end(void) { return 0; }
int vkback_between_pixels(u32 *out) { (void)out; return 0; }
int vkback_depth_aside(int on) { (void)on; return 0; }
void vkback_inputs(int on) { (void)on; }
int vkback_inputs_made(void) { return 0; }
u32 vkback_generation(void) { return 0; }
u32 vkback_page_clears(int page) { (void)page; return 0; }
int vkback_page_world(int page) { (void)page; return 0; }
void vkback_unshifted(void) {}
#endif

int vkback_picture_pixels(u32 *pixels, int write) {
#ifdef MML_VK
    return injected == NULL && gpu_vk_picture_pixels(pixels, write);
#else
    (void)pixels;
    (void)write;
    return 0;
#endif
}

void vkback_inject_failure(const char *why) {
    injected = why;
}

#ifdef MML_VK

int vkback_built(void) {
    return 1;
}

int vkback_start(u32 scale, char *err, size_t err_size) {
    injected = NULL;
    return gpu_vk_init(scale, NULL, err, err_size);
}

void vkback_stop(void) {
    gpu_vk_shutdown();
}

const char *vkback_device(void) {
    return gpu_vk_device_name();
}

void vkback_reset(void) {
    gpu_vk_reset();
}

u32 vkback_gp0(const u32 *words, u32 count) {
    return injected != NULL ? 0 : gpu_vk_gp0(words, count);
}

void vkback_exact(u32 corners, const GpuVkCorner *at) {
    if (injected == NULL) {
        gpu_vk_exact(corners, at);
    }
}

void vkback_motion(u32 corners, u32 cls, const GpuVkMotion *by) {
    if (injected == NULL) {
        gpu_vk_motion(corners, cls, by);
    }
}

void vkback_exact_counts(u32 out[3]) {
    GpuVkStats stats;

    memset(&stats, 0, sizeof(stats));
    gpu_vk_stats(&stats);
    out[0] = stats.exact;
    out[1] = stats.exact_wrapped;
    out[2] = stats.exact_refused;
}

void vkback_gp1(u32 word) {
    gpu_vk_gp1(word);
}

void vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint) {
    gpu_vk_pictures(list, count, paint);
}

int vkback_read(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    return injected != NULL ? 0 : gpu_vk_read_vram(x, y, w, h, out);
}

int vkback_write(u32 x, u32 y, u32 w, u32 h, const u16 *in) {
    return injected != NULL ? 0 : gpu_vk_write_vram(x, y, w, h, in);
}

const char *vkback_error(void) {
    return injected != NULL ? injected : gpu_vk_error();
}

int vkback_set_picture(u32 shown, u32 shrink, char *err, size_t err_size) {
    return gpu_vk_set_picture(shown, shrink, err, err_size);
}

u32 vkback_shrink(void) {
    return gpu_vk_shrink();
}

u32 vkback_scale(void) {
    return gpu_vk_scale();
}

#else /* !MML_VK */

int vkback_built(void) {
    return 0;
}

int vkback_start(u32 scale, char *err, size_t err_size) {
    (void)scale;
    snprintf(err, err_size, "this build has no Vulkan renderer");
    return -1;
}

void vkback_stop(void) {
}

const char *vkback_device(void) {
    return "";
}

void vkback_reset(void) {
}

u32 vkback_gp0(const u32 *words, u32 count) {
    (void)words;
    (void)count;
    return 0;
}

void vkback_exact(u32 corners, const GpuVkCorner *at) {
    (void)corners;
    (void)at;
}

void vkback_motion(u32 corners, u32 cls, const GpuVkMotion *by) {
    (void)corners;
    (void)cls;
    (void)by;
}

void vkback_exact_counts(u32 out[3]) {
    out[0] = out[1] = out[2] = 0;
}

void vkback_gp1(u32 word) {
    (void)word;
}

void vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint) {
    (void)list;
    (void)count;
    (void)paint;
}

int vkback_read(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)out;
    return 0;
}

int vkback_write(u32 x, u32 y, u32 w, u32 h, const u16 *in) {
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)in;
    return 0;
}

const char *vkback_error(void) {
    return injected != NULL ? injected : "this build has no Vulkan renderer";
}

int vkback_set_picture(u32 shown, u32 shrink, char *err, size_t err_size) {
    (void)shown;
    (void)shrink;
    snprintf(err, err_size, "this build has no Vulkan renderer");
    return -1;
}

u32 vkback_shrink(void) {
    return 1;
}

u32 vkback_scale(void) {
    return 1;
}

#endif /* MML_VK */
