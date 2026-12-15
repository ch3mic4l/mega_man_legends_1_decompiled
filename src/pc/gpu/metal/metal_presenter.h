#ifndef PC_GPU_METAL_PRESENTER_H
#define PC_GPU_METAL_PRESENTER_H

#include "../presenter.h"
#include "../display.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Provisional macOS Metal presenter for the existing software GPU picture (issue #18;
 * docs/design-2.0/renderer-macos.md). C-only interface: Objective-C++/Metal types stay in metal_presenter.mm.
 * The existing SDL_Renderer path in src/pc/sdl/video.c remains the default; nothing here is compiled on
 * non-Apple platforms. */

typedef struct PcMetalPresenter PcMetalPresenter;

typedef struct {
    int available;                  /* a Metal device exists */
    char device_name[128];
    char family[64];                /* highest reported GPU family, e.g. "apple9", "metal3", "mac2" */
    int metal_fx_spatial;           /* MTLFXSpatialScalerDescriptor supportsDevice: */
    int metal_fx_temporal;          /* MTLFXTemporalScalerDescriptor supportsDevice: */
    char reason[256];               /* why unavailable, or why MetalFX is off */
} PcMetalCaps;

/* Pure Metal capability probe (no window): fills `out`; never fails. */
void pc_metal_query_caps(PcMetalCaps *out);
int pc_metal_available(void);
/* Upscaler capability/choice snapshot for the Metal presenter path (issue #19): FSR 1 is the on-device MSL pass;
 * MetalFX Spatial is available only on macOS 13+ with supportsDevice:; FSR 2.3/3.1, MetalFX Temporal and DLSS are
 * listed greyed with their reasons (docs/design-2.0/renderer-macos.md). Callable without a window; never fails. */
void pc_metal_query_upscaler_caps(PcUpscalerCaps *out, PcUpscaler selected, PcUpscalerQuality quality);

/* Creates the CAMetalLayer view on an SDL_WINDOW_METAL window through SDL_Metal_CreateView/GetLayer, its render
 * pipeline (precompiled presenter.metallib if present, else the embedded MSL source) and sampler. NULL with a
 * message on failure; the caller destroys the window. */
PcMetalPresenter *pc_metal_presenter_create(void *sdl_window, const PcPresenterConfig *config, char *err, size_t err_size);
/* Sets the CAMetalLayer drawableSize in backing pixels (window resize / Retina scale change). 0, or -1. */
int pc_metal_presenter_resize(PcMetalPresenter *p, u32 width, u32 height, char *err, size_t err_size);
/* Desktop fullscreen (SDL_SetWindowFullscreen) and drawable-size sync. 0, or -1 with SDL's error. */
int pc_metal_presenter_set_fullscreen(PcMetalPresenter *p, int fullscreen, char *err, size_t err_size);
/* Uploads the RGB24 picture to a Metal texture and encodes the fullscreen-quad draw into the next drawable
 * (black clear for letterbox bars). No CPU readback. When the window has no drawable (minimised/occluded)
 * returns 0 with nothing pending and present does nothing. */
int pc_metal_presenter_render(PcMetalPresenter *p, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size);
/* R1 GPU display path: draws the display area of the Metal GPU renderer's scaled VRAM textures (color is RGBA8
 * expanded 15-bit colour, raw is the RGBA8-encoded halfword image for 24-bit modes) with the same fit/filter and
 * black letterbox as the software picture path, without any CPU upload/readback. The textures are void*
 * id<MTLTexture> handles from metal_gpu.h. 0, or -1 with a message. */
int pc_metal_presenter_render_gpu(PcMetalPresenter *p, void *color_texture, void *raw_texture, const PcDisplayArea *area,
                                  char *err, size_t err_size);
/* Commits the command buffer encoded by render and presents its drawable; waits only until scheduled. 0 or -1. */
int pc_metal_presenter_present(PcMetalPresenter *p, char *err, size_t err_size);
const char *pc_metal_presenter_device(const PcMetalPresenter *p);
/* Metal handles (void* id<MTLDevice> / id<MTLCommandQueue>) so the R1 GPU renderer can share the presenter's device
 * and queue: drawing and the display pass are then ordered on one queue. NULL when unavailable. */
void *pc_metal_presenter_device_handle(PcMetalPresenter *p);
void *pc_metal_presenter_queue_handle(PcMetalPresenter *p);
/* Releases the Metal objects and destroys the SDL Metal view (before SDL_DestroyWindow). NULL is fine. */
void pc_metal_presenter_close(PcMetalPresenter *p);

#ifdef __cplusplus
}
#endif

#endif /* PC_GPU_METAL_PRESENTER_H */
