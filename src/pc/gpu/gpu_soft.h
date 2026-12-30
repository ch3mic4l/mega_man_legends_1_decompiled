#ifndef PC_GPU_SOFT_H
#define PC_GPU_SOFT_H

#include "common.h"

#include <stdint.h>

/* The software GPU of the native port (docs/pc-port/software-gpu.md, "Software GPU"): a 1024x512 16-bit VRAM, the GP0 command
 * decoder, the GP1 state and a rasterizer. Not game-facing. Written from psx-spx (public hardware documentation)
 * only; where that is ambiguous the choice is a comment in gpu_soft.c and a line in docs/pc-port.md.
 *
 * Input is the word stream the hardware sees: gpu_walk_ot hands each primitive's words to gpu_soft_sink, which feeds
 * gpu_soft_gp0 (the GP0 port); gpu_soft_gp1 is the GP1 port. Nothing is presented yet. */

#define GPU_SOFT_VRAM_W 1024
#define GPU_SOFT_VRAM_H 512

/* What the decoder has seen since gpu_soft_reset / gpu_soft_stats_reset. `commands` counts every GP0 command
 * decoded (a NOP, an unknown one and a skipped one included, a command that ran past its packet not); the classes
 * below add up to it. */
typedef struct {
    u32 commands;
    u32 nops;               /* 00h, 04h..1Eh, E0h, E7h..EFh, and 01h (clear cache: no cache here) */
    u32 unknown;            /* 03h, F0h..FFh: one word, ignored */
    u32 irqs;               /* 1Fh: sets the IRQ flag */
    u32 polygons;           /* 20h..3Fh */
    u32 lines;              /* 40h..5Fh (a polyline counts once) */
    u32 rects;              /* 60h..7Fh */
    u32 fills;              /* 02h */
    u32 transfers;          /* 80h..DFh */
    u32 env;                /* E1h..E6h */
    u32 textured;           /* textured polygons and rectangles (also counted in `polygons` / `rects`) */
    u32 dropped_size;       /* polygon/line beyond the hardware's size limit (1023 x 511 per edge): not drawn */
    u32 overrun;            /* a command whose words ran past the end of the call: skipped, nothing drawn */
    u32 gp1_unknown;        /* GP1 commands without an effect here (09h, 0Bh, 20h, ...) */
} GpuSoftStats;

/* Display-side state (GP1 05h..08h, 03h, 04h, 02h); nothing is presented yet, a presenter reads this. */
typedef struct {
    u16 start_x, start_y;       /* GP1(05h): top-left of the display area in VRAM (y 9 bits: 1 MB VRAM) */
    u16 hrange_x1, hrange_x2;   /* GP1(06h): 12-bit video-clock units */
    u16 vrange_y1, vrange_y2;   /* GP1(07h): 10-bit scanlines */
    u8 mode;                    /* GP1(08h) bits 0..6: HDS 0-1, VDS 2, NPB 3, LBS 4, IRS 5, HDS2 6 */
    u8 display_off;             /* GP1(03h): 1 = blanked */
    u8 dma_dir;                 /* GP1(04h) 0..3 */
    u8 irq;                     /* GP0(1Fh) sets, GP1(02h) clears */
} GpuSoftDisplay;

/* The drawing environment as the GP0(E1h..E6h) words that set it (the command byte included), what GP0 holds between two primitives:
 * E1 the draw mode (a textured primitive's own texture-page attribute updates it too), E2 the texture window, E3/E4 the drawing
 * area's corners, E5 the offset, E6 the mask settings. Playing the six words back into a fresh gpu_soft (or another renderer)
 * reproduces the state that decides how the next primitive draws; the capture of a frame's GPU input starts from it
 * (src/pc/gpu/gpucap.h). */
typedef struct {
    u32 e[6];       /* e[0] = GP0(E1h) word ... e[5] = GP0(E6h) word */
} GpuSoftEnv;

void gpu_soft_env(GpuSoftEnv *out);

/* Power-on / GP1(00h) state and a cleared (all-zero) VRAM; the counters too. */
void gpu_soft_reset(void);

/* ---- VRAM --------------------------------------------------------------------------------------------------- */

/* Optional texture substitutions. Rectangles wrap at the VRAM edges. An upload
 * can span GP0 calls or be interrupted before its completion notification. */
typedef enum { GPU_WRITE, GPU_UPLOAD_BEGIN, GPU_UPLOAD_END, GPU_WATCH_START } GpuWrite;
typedef void (*GpuWriteWatch)(u16 *ram, GpuWrite event, u32 x, u32 y, u32 w, u32 h);
void gpu_soft_watch(GpuWriteWatch watch);

/* The 1024x512 VRAM, row-major (word y * 1024 + x), bit 15 the mask bit. Valid for the program's life. */
const u16 *gpu_soft_vram(void);

/* FNV-1a (32 bit) over the VRAM as bytes, little-endian words, row-major: 1 MiB. The seed number for comparisons
 * against another renderer's VRAM dump. */
u32 gpu_soft_vram_hash(void);

/* Copies the w x h rectangle at (x, y) out of VRAM into out[w * h], row-major, wrapping at the VRAM edges without
 * carry (what GP0(C0h) reads). 0 < w <= 1024, 0 < h <= 512, x < 1024, y < 512; otherwise nothing is copied and 0
 * is returned. Returns 1 on success. */
int gpu_soft_read_vram(u32 x, u32 y, u32 w, u32 h, u16 *out);

/* While on, a polygon, line or rectangle whose draw area lies in the frame buffers (left of x = 320) is decoded but not drawn: for a run nobody
 * sees (Skip cutscene). Fills, transfers and drawing elsewhere go on. The game reads no VRAM back, so its state cannot depend on it. */
void gpu_soft_set_unseen(int on);

/* The rule itself, for the Vulkan GPU too: 1 while that flag is on and a draw area with the right edge `area_x2` lies in the frame buffers. The
 * switch sets the flag (gpu_select_set_unseen). */
int gpu_soft_unseen_at(s32 area_x2);

/* The run nobody saw is over: what the two frame buffers (left of x 320, above and below y 256) hold is old, each until a fill covers it whole
 * (320 x 240); what is drawn over an old picture does not make it new. gpu_soft_picture_old: 1 while the display starts in one that is still old.
 * The same in every mode, drawing on or off. */
void gpu_soft_frames_old(void);
int gpu_soft_picture_old(void);

/* On (the default, and what gpu_soft_reset leaves alone), a polygon or line corner plus the drawing offset wraps to 11 signed bits, as in
 * PCSX-Redux (R14). Off is 2.0's "Fix flicker" (docs/design-2.0/flicker.md, F4): with the wrap a shape far below the screen comes out torn
 * across the picture while the lower display buffer is drawn. The size check comes before the offset and is the same either way. */
void gpu_soft_set_offset_wrap(int on);
int gpu_soft_offset_wrap(void);

/* ---- the GPU ports ------------------------------------------------------------------------------------------ */

/* GP0 (the draw and transfer port): decodes and executes the commands in words[0..count). Commands run back to
 * back, so one packet can hold several. A command is not split across calls, except the data phase of GP0(A0h)
 * (CPU->VRAM): its data words may follow in later calls, as on the port, and those calls feed it first (nothing
 * else is decoded until it is complete, GP1(01h) or gpu_soft_reset cancels it). A command whose words run past
 * `count` is counted in `overrun` and the rest of the call is skipped; nothing is read past the buffer. Returns the
 * number of commands executed. */
u32 gpu_soft_gp0(const u32 *words, u32 count);

/* GP1 (the control port). */
void gpu_soft_gp1(u32 word);

/* GPUSTAT as the port reads it (docs/pc-port.md says which bits are tracked). */
u32 gpu_soft_status(void);

/* The GPUREAD port: the next two pixels of a pending GP0(C0h) read (low halfword first), else the value GP1(10h)
 * last latched. */
u32 gpu_soft_gpuread(void);

/* The display-side state, for tests and the future presenter. */
void gpu_soft_display(GpuSoftDisplay *out);

/* 1 while a GP0(A0h) transfer is waiting for data words. */
int gpu_soft_xfer_pending(void);

void gpu_soft_stats(GpuSoftStats *out);
void gpu_soft_stats_reset(void);

/* ---- the tap (the comparison with another renderer: docs/pc-redux.md, "Comparing with PCSX-Redux") ---------------- */

/* A recorder of what reaches the ports and what the GPU sends back, with the framing a port-level driver needs (which word
 * is a command word, which are its parameters or image data). Called as the GPU acts:
 *   GPU_SOFT_TAP_GP0_CMD   one whole GP0 command (first word the command word, then its parameters; a polyline up to and
 *                          including its terminator; for GP0(A0h) the three command words only), once per executed command;
 *   GPU_SOFT_TAP_GP0_DATA  the image words GP0(A0h) took, in as many calls as the data arrived in;
 *   GPU_SOFT_TAP_GP1       the one word of a gpu_soft_gp1 call;
 *   GPU_SOFT_TAP_READ      the one word a pending GP0(C0h) read delivered through gpu_soft_gpuread;
 *   GPU_SOFT_TAP_RESET     (no words) gpu_soft_reset, which stands for GP1(00h) followed by GP0(02h) fills that clear the
 *                          whole VRAM with 0 (what a renderer that cannot clear its VRAM from outside must run to start
 *                          from the same state);
 *   GPU_SOFT_TAP_OT_PACKET (no words; `count` the packet's word count) gpu_soft_sink, the ordering-table walker's delivery of one packet,
 *                          called just before that packet's words reach the GPU: the only thing that tells a command that
 *                          came through DrawOTag from one a libgpu call (PutDrawEnv, LoadImage...) sent directly (gpucap.c keeps it as
 *                          metadata, outside the GP0 words).
 * NULL (the default) records nothing. */
#define GPU_SOFT_TAP_GP0_CMD 0
#define GPU_SOFT_TAP_GP1 1
#define GPU_SOFT_TAP_RESET 2
#define GPU_SOFT_TAP_GP0_DATA 3
#define GPU_SOFT_TAP_READ 4
#define GPU_SOFT_TAP_OT_PACKET 5
typedef void (*GpuSoftTap)(int kind, const u32 *words, u32 count, void *user);
void gpu_soft_set_tap(GpuSoftTap tap, void *user);

/* ---- the paint history (the flicker capture: src/pc/features/flickcap/) ---------------------------------------- */

/* Which commands painted each pixel: with a buffer of 1024 x 512 words installed, every pixel a drawing command writes (fills, copies and uploads
 * do not) shifts the current id into its word, so bits 0..15 are the last painter, 16..31 the one before it, up to four. The caller sets the
 * id before each command (the tap's GP0_CMD call comes before the command runs) and clears the buffer when it likes. NULL (the default)
 * records nothing; the picture is the same either way. */
void gpu_soft_set_history(uint64_t *history);
void gpu_soft_set_history_id(u16 id);

/* A second listener with the tap's calls, for a tool that must run beside a capture (the framebuffer census, fbcensus.h): the tap's
 * owners (gpucap.c, the scene players) replace each other's tap and never touch this one. It is called after the tap, with the same
 * arguments, except that GPU_SOFT_TAP_OT_PACKET hands it the packet's words (`words` points at the `count` words inside the arena, so
 * the packet's address is known), and it gets a second GPU_SOFT_TAP_OT_PACKET call with no words and `count` 0 when the packet's words have
 * been through the GPU (the packet's end). A GP0 command is announced before it runs: gpu_soft_env and gpu_soft_display still give the state the
 * command meets. NULL (the default) calls nothing. */
void gpu_soft_set_observer(GpuSoftTap observer, void *user);

/* ---- for the sink switch (src/pc/gpu/gpu_select.h) -------------------------------------------------------------- */

/* Drawing off: every GP0 and GP1 word, every GPUREAD is decoded and changes the GPU's state exactly as with drawing on (the drawing
 * environment, a textured polygon's own texture page, a transfer's progress, the latch, the IRQ flag, the counters; the tap and the
 * observer hear the same), and no pixel of the VRAM is written: no primitive, fill or copy is rasterized and a GP0(A0h) upload's
 * data is counted, not stored. This is how the software GPU stays the one keeper of the GPU's state while another renderer draws:
 * whoever takes over later only has to bring the VRAM (gpu_soft_write_vram). On (the default): the software GPU as ever. The
 * setting survives gpu_soft_reset. */
void gpu_soft_set_drawing(int on);

/* Everything the GPU holds between two commands but the VRAM (and the drawing switch above, the tap and the observer): a copy to
 * take and to put back. Opaque; valid within one run of the program. */
typedef struct {
    u32 opaque[64];
} GpuSoftState;

void gpu_soft_state_get(GpuSoftState *out);
void gpu_soft_state_set(const GpuSoftState *in);

/* A transfer that waits for its words: a GP0(A0h) upload for data, a GP0(C0h) read for GPUREAD reads. `idx` pixels of the
 * w x h rectangle at (x, y) (it wraps at the VRAM edges) are done, in row order. */
typedef struct {
    int active;
    u32 x, y, w, h, idx;
} GpuSoftXfer;

/* either pointer may be NULL */
void gpu_soft_xfers(GpuSoftXfer *upload, GpuSoftXfer *read);

/* gpu_soft_read_vram's opposite: in[w * h] into the rectangle at (x, y), wrapping at the VRAM edges, as it is (no mask rule, no
 * state read or changed, also with drawing off). */
void gpu_soft_write_vram(u32 x, u32 y, u32 w, u32 h, const u16 *in);

/* For a write watch called from inside gpu_soft_gp0: the word of that call its decoder stands at, the first word of the command
 * being run or of the upload data being taken (GPU_UPLOAD_END comes while the data that completes the upload is taken: the place
 * is that data's first word). The switch uses it to give the other renderer a listener's pixels at the same place in the input.
 * Outside a call: the place of the last one's last command or data. */
u32 gpu_soft_gp0_at(void);
/* 1: the tap and the observer hear nothing until 0 (the switch replays input they heard when it first arrived). Setting a tap or an
 * observer in between is lost at 0. */
void gpu_soft_set_quiet(int on);
/* For the comparison tools: every pixel of a textured polygon takes the texel (du, dv) away from its own, each coordinate kept
 * inside 0..255 (no wrap). (0, 0) at start; a setting like the offset's wrap: gpu_soft_reset leaves it. The game never calls it. */
void gpu_soft_set_texel_move(s32 du, s32 dv);
/* The same for the second triangle (vertices 1, 2, 3) of a quad alone, after gpu_soft_set_texel_move, which sets both: where a
 * quad's two triangles lie over each other, each has a texel at the pixel. */
void gpu_soft_set_texel_move_second(s32 du, s32 dv);

/* ---- the sink ----------------------------------------------------------------------------------------------- */

/* A GpuPrimSink (gpu_classic.h): feeds the primitive's words to gpu_soft_gp0. */
void gpu_soft_sink(const u32 *words, u32 count, void *user);

/* gpu_set_prim_sink(gpu_soft_sink, NULL); DrawOTag renders from then on. */
void gpu_soft_install(void);

#endif /* PC_GPU_SOFT_H */
