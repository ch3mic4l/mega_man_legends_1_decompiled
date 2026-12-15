#ifndef PC_GPU_FRONT_H
#define PC_GPU_FRONT_H

#include "common.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Renderer-neutral GPU front end for the R1 GPU renderer (docs/design-2.0/renderer-macos.md, "P3/R1"):
 *  - a GP0 command decoder independent of any rasterizer (src/pc/gpu/gpu_front.c);
 *  - the GP0(E1h..E6h) environment and GP1 display state it tracks;
 *  - VRAM scaling rules (N = 1..8, capped by texture size and memory budget);
 *  - the port router used by the libgpu HLE: with no opt-in renderer installed every call is exactly today's
 *    gpu_soft call; with a backend installed the software GPU remains the 1x CPU shadow and gets the same stream.
 * No SDL, Metal or game types here. */

#define GPU_FRONT_VRAM_W 1024u
#define GPU_FRONT_VRAM_H 512u
#define GPU_FRONT_SCALE_MIN 1
#define GPU_FRONT_SCALE_MAX 8
#define GPU_FRONT_DEFAULT_SCALE 4

/* ---- command decode ----------------------------------------------------------------------------------------- */

typedef enum {
    GPU_FRONT_GP0_NOP = 0,
    GPU_FRONT_GP0_UNKNOWN,
    GPU_FRONT_GP0_IRQ,
    GPU_FRONT_GP0_FILL,
    GPU_FRONT_GP0_POLYGON,
    GPU_FRONT_GP0_LINE,         /* single segment */
    GPU_FRONT_GP0_POLYLINE,
    GPU_FRONT_GP0_RECT,
    GPU_FRONT_GP0_COPY,         /* 80h VRAM -> VRAM */
    GPU_FRONT_GP0_UPLOAD,       /* A0h header */
    GPU_FRONT_GP0_UPLOAD_DATA,  /* words of a pending A0h */
    GPU_FRONT_GP0_READ,         /* C0h header */
    GPU_FRONT_GP0_ENV,          /* E1h..E6h */
    GPU_FRONT_GP0_OVERRUN       /* command ran past the end of the call: nothing executed */
} GpuFrontGp0Kind;

typedef struct {
    int wr_active;              /* GP0(A0h) waiting for data */
    u32 wr_x, wr_y, wr_w, wr_h, wr_idx;
} GpuFrontXfer;

typedef struct {
    GpuFrontGp0Kind kind;
    const u32 *words;           /* command words, or data words for UPLOAD_DATA; valid during the call only */
    u32 nwords;                 /* words consumed (UPLOAD_DATA: the data words used) */
    u32 code;                   /* command byte */
    u8 gouraud, quad, textured, semi, raw, polyline, rect_size;
    u8 r, g, b;
    u32 x, y, w, h;             /* transfers: masked rectangle (copy_w/copy_h rule) */
    u32 color;                  /* FILL: low 24 bits of word 0 (r | g<<8 | b<<16) */
    int pending_after;          /* the step left a GP0(A0h) waiting for data */
} GpuFrontStep;

/* One step of the GP0 stream: consumes a command, one UPLOAD_DATA chunk, or reports OVERRUN (consuming the rest of
 * the call). Mirrors gpu_soft's length rules and transfer masking. Returns the words consumed from `words`. */
u32 gpu_front_step_gp0(GpuFrontXfer *x, const u32 *words, u32 count, GpuFrontStep *out);

/* ---- state -------------------------------------------------------------------------------------------------- */

typedef struct {
    u32 draw_mode, tex_window;
    u32 area_tl, area_br, offset_raw;
    s32 area_x1, area_y1, area_x2, area_y2;
    s32 off_x, off_y;
    u32 mask_set, mask_check;
    u16 start_x, start_y;
    u16 hrange_x1, hrange_x2;
    u16 vrange_y1, vrange_y2;
    u8 mode, display_off, dma_dir, irq;
    u32 gpuread;
} GpuFrontState;

void gpu_front_state_init(GpuFrontState *s);
/* GP1(00h): resets the draw/display state (VRAM stays, as on the hardware). */
void gpu_front_state_gp1_reset(GpuFrontState *s);
/* GP0(E1h..E6h) if `word` is one of those; returns 1 when applied. */
int gpu_front_state_gp0_env(GpuFrontState *s, u32 word);
/* A textured polygon's own texture-page attribute updates the page/ABR/TPF/DTD/DFE/TBY2 bits of E1h. */
void gpu_front_state_polygon_tpage(GpuFrontState *s, u32 attr);
/* GP1 command including 10h..1Fh info reads and mirrors; updates the GPUREAD latch. */
void gpu_front_state_gp1(GpuFrontState *s, u32 word);
u32 gpu_front_state_status(const GpuFrontState *s);
/* Raw GP0(E1h..E6h) words that reproduce the environment (same layout as GpuSoftEnv::e). */
void gpu_front_state_env_words(const GpuFrontState *s, u32 e[6]);

/* ---- VRAM scaling ------------------------------------------------------------------------------------------- */

/* The scale N actually usable for a 1024x512x16 VRAM rendered at N x N texels (N=1..8): clamped so
 * 1024*N and 512*N fit `max_dim` (a Metal maxTextureDimension2D; 0 = no limit) and the host VRAM images
 * (1024*512*N*N bytes_per_pixel bytes) fit `budget_bytes` (0 = no limit). `why` (optional) receives a short
 * reason when N is lower than requested. Returns N (at least 1). */
int gpu_front_scale_clamp(int requested, u32 max_dim, uint64_t budget_bytes, u32 bytes_per_pixel,
                          char *why, size_t why_size);
u32 gpu_front_scale_w(int n);
u32 gpu_front_scale_h(int n);
uint64_t gpu_front_scale_bytes(int n, u32 bytes_per_pixel);

/* ---- renderer option ---------------------------------------------------------------------------------------- */

typedef enum {
    PC_GPU_RENDERER_SOFT = 0,
    PC_GPU_RENDERER_METAL = 1
} PcGpuRendererKind;

/* "auto" and "soft" (also "default") select the software GPU; "metal" the provisional Metal R1 renderer. */
int pc_gpu_renderer_parse(const char *text, PcGpuRendererKind *out);
const char *pc_gpu_renderer_name(PcGpuRendererKind kind);
PcGpuRendererKind pc_gpu_renderer_select(const char *config_value, const char *cli_value);
int pc_gpu_renderer_supported(PcGpuRendererKind kind);

/* ---- the active backend router ------------------------------------------------------------------------------ */

/* An extra renderer fed alongside the software GPU (which stays the 1x CPU shadow and the port authority). */
typedef struct {
    void (*reset)(void *user);
    void (*gp0)(const u32 *words, u32 count, void *user);
    void (*gp1)(u32 word, void *user);
    /* optional: called once at the end of each DrawOTag walk (P5 F1 drains the PC-side captured-primitive list) */
    void (*ot_end)(void *user);
} GpuFrontBackend;

/* Installs/removes (NULL) the extra backend. No backend = today's software-only path. */
void gpu_front_set_backend(const GpuFrontBackend *backend, void *user);
int gpu_front_backend_active(void);
/* Software GPU reset then the backend's reset. */
void gpu_front_reset(void);
/* GP0 port: software GPU (and its tap) then the backend. */
u32 gpu_front_gp0(const u32 *words, u32 count);
void gpu_front_gp1(u32 word);
/* End of one DrawOTag walk: calls the backend's optional ot_end hook (no backend = no-op). */
void gpu_front_ot_end(void);
u32 gpu_front_gpuread(void);
u32 gpu_front_status(void);
/* The GpuPrimSink installed by gpu_front_install(): keeps gpu_soft_sink's OT_PACKET tap and feeds the backend. */
void gpu_front_sink(const u32 *words, u32 count, void *user);
void gpu_front_install(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_GPU_FRONT_H */
