#ifndef PC_GPU_TEMPORAL_H
#define PC_GPU_TEMPORAL_H

#include "common.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Shared temporal-upscaler inputs for the Metal R1/R2 path (docs/design-2.0/renderer-macos.md, P6):
 * camera-motion reprojection from depth + the previous GTE camera matrix, moving-object motion keyed by
 * (object record, model vertex source), Halton sub-pixel jitter, reactive-mask classification and history
 * reset policy. Pure C, no SDL/Metal types; the renderer applies jitter and motion, never the GTE or game
 * memory. The MetalFX Temporal path consumes the same math in its MSL input shader. */

/* History reset reasons (bits). */
#define PC_TEMPORAL_RESET_FIRST   0x0001u
#define PC_TEMPORAL_RESET_LOAD    0x0002u
#define PC_TEMPORAL_RESET_CUT     0x0004u
#define PC_TEMPORAL_RESET_RESIZE  0x0008u
#define PC_TEMPORAL_RESET_OPTION  0x0010u
#define PC_TEMPORAL_RESET_AREA    0x0020u
#define PC_TEMPORAL_RESET_SCENE   0x0040u
#define PC_TEMPORAL_RESET_FORCE   0x0080u

/* Camera snapshot in GTE form: row-major world->camera rotation (RT, 4.12 fixed-point values already divided by
 * 4096), translation (TR, signed 32-bit GTE units), focal length H in pixels and OFX/OFY in pixels (control
 * registers 24/25, 16.16 fixed-point divided by 65536). valid = 1 when the snapshot can project (H > 0). */
typedef struct {
    double rot[9];
    double tr[3];
    double h, ofx, ofy;
    int valid;
} PcTemporalCamera;

/* Result of reprojecting one pixel to the previous frame. x/y are the MetalFX motion vector in PS1 screen
 * pixels: previous screen position minus current screen position (an object moving right has a negative x).
 * valid = 0 for a near/behind-camera/invalid depth or camera; the caller marks the pixel reactive. */
typedef struct {
    double x, y;
    double prev_x, prev_y;
    int valid;
} PcTemporalMotion;

void pc_temporal_camera_init(PcTemporalCamera *c);
/* Fill from a GTE control register file (cop2r32..63 layout, C_RT=0..4, C_TR=5..7, C_OFX=24, C_OFY=25, C_H=26). */
void pc_temporal_camera_from_ctrl(PcTemporalCamera *c, const uint32_t ctrl[32]);
/* Capture the camera from the game's scratchpad MATRIX words at 0x08 (RT/TR) plus the GTE control register file
 * (H/OFX/OFY at control 26/24/25). This is the stable game camera snapshot even after a model draw left a joint
 * matrix in the GTE rotation registers. Pure C: the caller passes the GTE control words. */
void pc_temporal_capture_camera_matrix(PcTemporalCamera *c, const uint32_t matrix_words[8], const uint32_t ctrl[32]);

/* Camera-motion reprojection: (sx, sy) is the current projected screen pixel (PS1 screen coordinates) and
 * depth = SZ3 / 65535 (0 near, 1 far, the R2 depth attachment value). Returns 1 and fills *out on a valid
 * previous screen point, or 0 (out->valid = 0) for a fallback/far/behind-camera depth or an invalid camera. */
int pc_temporal_camera_motion(const PcTemporalCamera *cur, const PcTemporalCamera *prev, double sx, double sy,
                              double depth, PcTemporalMotion *out);
/* Scale a PS1 screen-pixel delta into display/input pixels (`input_size` / `display_size`). */
double pc_temporal_motion_to_pixels(double delta_ps1, uint32_t input_size, uint32_t display_size);
/* 1 when the camera/projection jumped enough to be a cut (large rotation/translation/H change), or a camera is
 * invalid. Normal per-pass camera motion returns 0. */
int pc_temporal_camera_discontinuity(const PcTemporalCamera *cur, const PcTemporalCamera *prev);

/* Halton(2,3) sub-pixel jitter, centred in [-0.5, 0.5), taken as a normalized input-pixel offset. The renderer
 * turns it into PS1 screen pixels for pc_metal_gpu_set_jitter and passes it as the scaler's jitterOffset. */
void pc_temporal_jitter_offset(uint32_t frame, double *jx, double *jy);

typedef struct {
    PcTemporalCamera current, previous;
    int have_previous;
    uint32_t frame_index;
    uint32_t area_x, area_y, area_w, area_h;
    int32_t scene;
    int reset_requested;
    uint32_t reset_reasons;     /* reasons of the latest reset */
    int frame_reset;            /* 1 when the frame just begun must discard history */
    uint32_t reset_count;
    uint64_t frames;
    double jitter_x, jitter_y;  /* normalized input-pixel jitter for this frame */
    uint64_t serial;            /* increments on every begun frame */
} PcTemporalState;

void pc_temporal_state_init(PcTemporalState *s);
void pc_temporal_state_request_reset(PcTemporalState *s, uint32_t reason);
/* Observe one game pass: capture the camera at the pass top (the camera used to project the vertices being drawn),
 * detect first frame/display-area change/scene change/camera cut and pending load/resize/option resets. Returns 1
 * when this frame resets history; updates jitter (zero on a reset frame, Halton afterwards). */
int pc_temporal_state_begin_frame(PcTemporalState *s, const PcTemporalCamera *cam, uint32_t area_x, uint32_t area_y,
                                  uint32_t area_w, uint32_t area_h, int32_t scene);
/* External load/cut notifications (for example pc_hook_checkpoint or a renderer reset) consumed by the next
 * begin_frame. Returns and clears the pending reason bits. */
void pc_temporal_note_reset(uint32_t reason);
uint32_t pc_temporal_take_pending_reset(void);

/* Snapshot consumed by the Metal presenter/renderer (plain floats match the MSL TemporalInParams layout). */
typedef struct {
    PcTemporalCamera current, previous;
    double jitter_x, jitter_y;
    int reset;
    int valid;
    uint32_t area_x, area_y, area_w, area_h;
    uint64_t serial;
} PcTemporalFrame;

void pc_temporal_state_snapshot(const PcTemporalState *s, PcTemporalFrame *out);

/* Uniform block shared with upscaler.metal's temporal input fragment. All members are 4-byte scalars so the C
 * and MSL layouts match exactly (176 bytes); asserted in metal_presenter.mm. */
typedef struct {
    float cur_rot[9];
    float cur_tr[3];
    float cur_proj[3];      /* h, ofx, ofy */
    float prev_rot[9];
    float prev_tr[3];
    float prev_proj[3];
    float area_x, area_y, area_w, area_h;
    float vram_w, vram_h;
    float in_w, in_h;
    float jitter_x, jitter_y;
    uint32_t reset;
    uint32_t flags;         /* bit 0: reactive mask in use; bit 1: object motion */
    float pad0, pad1;
} PcTemporalUniforms;

void pc_temporal_fill_uniforms(PcTemporalUniforms *u, const PcTemporalState *s, int reset, uint32_t area_x,
                               uint32_t area_y, uint32_t area_w, uint32_t area_h, uint32_t in_w, uint32_t in_h,
                               int reactive_mask);

/* Reactive-mask policy: R2 misses, 2D/HUD primitives and moving-object history misses are fully reactive (1.0);
 * semi-transparent primitives use 0.5; opaque 3D R2 hits use 0.0. */
float pc_temporal_reactive_for(int r2_hit, int is_2d, int semi, int motion_miss);

/* Moving-object motion table keyed by (object record, model vertex source address). Each game pass calls
 * pc_temporal_object_begin_frame() once; the renderer updates each keyed vertex during the pass and gets the
 * previous-pass screen delta in PS1 pixels (previous minus current). A miss returns 0 and the vertex is reactive. */
#define PC_TEMPORAL_OBJECT_CAPACITY 8192u
void pc_temporal_object_reset(void);
void pc_temporal_object_begin_frame(void);
int pc_temporal_object_motion(const void *object_record, const void *vertex_source, double screen_x,
                              double screen_y, double depth, double *mx_ps1, double *my_ps1);
typedef struct {
    uint64_t keys, hits, misses, evictions, frames;
    uint32_t capacity, live;
} PcTemporalObjectStats;
void pc_temporal_object_stats(PcTemporalObjectStats *out);
uint32_t pc_temporal_object_capacity(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_GPU_TEMPORAL_H */
