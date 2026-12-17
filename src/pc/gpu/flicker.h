#ifndef PC_GPU_FLICKER_H
#define PC_GPU_FLICKER_H

#include "common.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* P5 flicker fixes (docs/design-2.0/renderer-macos.md, "Flicker fixes (F1 near clipping, F2 depth-tested opaque 3D)"):
 * renderer-neutral option parsing, CPU near-plane clipping and classification, and the PC-side list of rejected
 * primitives captured by game PC_HOOKs. Nothing here reads or writes ps1ram, ordering tables or game state. */

#define PC_FLICKER_OFF 0u
#define PC_FLICKER_F1 1u   /* near-plane clipping of rejected/saturated primitives */
#define PC_FLICKER_F2 2u   /* depth-tested opaque 3D (painter order kept for semi-transparent and 2D) */
#define PC_FLICKER_ON (PC_FLICKER_F1 | PC_FLICKER_F2)

#define PC_FLICKER_NAME_MAX 16
#define PC_FLICKER_MAX_WORDS 12u
#define PC_FLICKER_MAX_VERTS 4u
#define PC_FLICKER_MAX_CAPTURES 512u

/* Renderer-side constants: clip against one SZ3 depth step above the camera plane, and pull depth-tested opaque
 * surfaces a small step forward so coplanar decals/shadows win their LessEqual test. */
#define PC_FLICKER_CLIP_NEAR (1.0 / 65535.0)
#define PC_FLICKER_DEPTH_BIAS (1.0 / 65535.0)

/* "off", "on" (also "all"/"both"): both fixes; "f1", "f2": one sub-option. Also accepts 0/1/true/false.
 * 0, or -1 for an unknown name/NULL. */
int pc_flicker_parse(const char *text, u32 *out);
const char *pc_flicker_name(u32 mode);
/* CLI (non-empty, valid) wins over config; invalid values fall back to off. */
u32 pc_flicker_select(const char *config_value, const char *cli_value);

/* Active option for the game-side hooks (installed by the frontend only when Metal + R2 are available). Off by
 * default, so every hook is a no-op in 1.0 mode and on the software/headless paths. */
void pc_flicker_set_active(u32 mode);
u32 pc_flicker_active(void);

/* ---- CPU classification and clipping (pure functions; tests drive them without game data) ------------------- */

typedef struct {
    double x, y;        /* raw projected PS1 screen pixel coordinates (before 11-bit clamping/wrapping) */
    double depth;       /* per-vertex normalized depth: SZ3 / 65535 (0 near, 1 far = Metal NDC z) */
    double hx, hy, hz;  /* homogeneous clip coordinates (screen = hx/hz, hy/hz; depth = hz, linear in camera space
                         * and may be <= 0 for a vertex behind the camera); hw_valid = 0 falls back to x*depth */
    int hw_valid;
} PcFlickerRaw;

typedef struct {
    double x, y;        /* raw projected screen x/y */
    double depth;       /* normalized depth [0,1] */
    double hx, hy, hz;  /* homogeneous clip coordinates (see PcFlickerRaw) */
    int hw_valid;
    double u, v;        /* texture coordinates (PS1 0..255 units); interpolated at clipped vertices */
    float r, g, b;      /* colour 0..255; interpolated at clipped vertices */
} PcFlickerVertex;

/* Classification reason bits (rejection/why a primitive is a flicker candidate). */
#define PC_FLICKER_REASON_NONE 0u
#define PC_FLICKER_REASON_NEAR 1u        /* a vertex depth is below the near threshold */
#define PC_FLICKER_REASON_SATURATED 2u   /* a raw coordinate is outside the GTE 11-bit screen range */
#define PC_FLICKER_REASON_TOO_BIG 4u     /* an edge spans more than 1023 x or 511 y pixels */
#define PC_FLICKER_REASON_WINDING 8u     /* caller's NCLIP/winding test was nonpositive */
#define PC_FLICKER_REASON_WINDOW 16u     /* screen window test rejected the projected position */
#define PC_FLICKER_REASON_NEAR_REJECT 32u/* game's whole-primitive depth threshold dropped it */

/* Fill *out with the reason bits for a polygon's raw vertices. `winding_nonpositive` is nonzero when the game's
 * winding test rejected the face; `near_threshold` is the game/site near reject value (0 to ignore depth). */
void pc_flicker_classify(const PcFlickerRaw *v, u32 n, double near_threshold, int winding_nonpositive, u32 *out);
/* The effect/model screen-window test: (u16)(floor(x) + 0x160) > 0x400 or (u16)(floor(y) + 0x88) > 0x400. */
int pc_flicker_outside_window(double x, double y);
/* 1 when a triangle edge of the primitive spans more than 1023 x or 511 y units (gpu_soft/Metal's polygon size
 * rejection: triangles 0,1,2 for a triangle and 0,1,2 plus 1,2,3 for a quad, matching gpu_soft.c). */
int pc_flicker_too_big(const PcFlickerRaw *v, u32 n);

/* Clip a triangle against the near plane depth >= near_depth on the CPU. Vertices carry homogeneous camera-space
 * clip coordinates (hx, hy, hz; screen x = hx/hz, y = hy/hz, normalized depth = hz) when hw_valid is set, which
 * clips vertices behind the camera exactly; otherwise (hx, hy, hz) are built as (x*depth, y*depth, depth).
 * Attributes are interpolated linearly in camera-space Z (perspective-correct). Returns the number of output
 * triangles (0..2) written to out[0..1] (three vertices each); each output vertex has x/y/depth filled and its
 * hx/hy/hz updated. */
int pc_flicker_clip_triangle(const PcFlickerVertex in[3], double near_depth, PcFlickerVertex out[2][3]);

/* ---- PC-side capture list (filled by PC_HOOKs, drained by the Metal backend on DrawOTag end) ----------------- */

typedef struct {
    u32 words[PC_FLICKER_MAX_WORDS]; /* GP0 primitive words (tag excluded), copied out of game memory */
    u32 nwords;
    PcFlickerRaw verts[PC_FLICKER_MAX_VERTS]; /* R2 raw vertices (raw projection without clamping) */
    u32 nverts;
    u32 reason;
    int semi;                        /* primitive has the semi-transparency command bit */
    double sort_depth;               /* mean vertex depth, for diagnostics/stats */
} PcFlickerCapture;

/* Appends a capture when F1 is active; a no-op returning 0 when off/F2-only or the list is full. */
int pc_flicker_capture_polygon(const u32 *words, u32 nwords, const PcFlickerRaw *verts, u32 nverts, u32 reason);
u32 pc_flicker_capture_count(void);
const PcFlickerCapture *pc_flicker_capture_at(u32 index);
void pc_flicker_clear_captures(void);
u32 pc_flicker_capture_dropped(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_GPU_FLICKER_H */
