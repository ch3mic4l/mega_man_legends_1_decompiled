#ifndef PC_GPU_SELECT_H
#define PC_GPU_SELECT_H

#include "common.h"

#include <stddef.h>
#include <stdio.h>

#include "gpu_soft.h"
#include "vk/framelist.h"
#include "vk/vk_backend.h"   /* GpuVkCorner */

/* The sink switch of the 2.0 renderer (docs/design-2.0/renderer-plan.md, row V8): the one place the game's GPU input passes on its
 * way to a renderer. The Psy-Q HLE (src/pc/psyq/libgpu.c) sends its GP0 and GP1 words and its GPUREAD reads here, the ordering-table
 * walker's sink is installed here, and the picture's reader (src/pc/game/frontend.c) takes its VRAM here. Not game-facing.
 *
 * Three modes:
 *   GPU_SELECT_SOFT    (the default) every call is the software GPU's call of the same name and nothing else: gpu_soft_gp0,
 *                      gpu_soft_gp1, gpu_soft_gpuread, gpu_soft_install, gpu_soft_vram. The Vulkan renderer is not started.
 *   GPU_SELECT_VULKAN  the drawing goes to the Vulkan GPU (gpu_vk, scale 1) and the software GPU rasterizes nothing. The software
 *                      GPU still gets every call of the three ports, whole, with its drawing off (gpu_soft_set_drawing): it is the
 *                      one keeper of the GPU's state (the drawing environment and what a textured polygon does to it, a transfer
 *                      half sent or half read, the latch, the status, the display state, its counters, its tap), none of which
 *                      costs a pixel. A GP0(C0h) read is answered by the software GPU from pixels fetched from the Vulkan VRAM; a
 *                      GP0(80h) copy and a GP0(A0h) upload are done here on the Vulkan VRAM (read, mask rules, write, on the
 *                      CPU: the report counts them). The picture is a copy of the Vulkan VRAM, read back when
 *                      it is asked for (gpu_select_vram); the input since then is kept (the journal).
 *   GPU_SELECT_SHADOW  for developers: the software GPU runs exactly as in GPU_SELECT_SOFT and stays what the game and the picture
 *                      see; the Vulkan GPU gets the same input beside it, and every `every`-th frame the two VRAMs are compared
 *                      after each call that draws. The first difference is printed with its primitive class, the totals per class
 *                      by gpu_select_report. Every drawing kind is judged, lines, texture windows and dithered polygons too.
 *
 * THE ONE RULE (renderer-plan.md, "Who touches the drawing"): a feature that listens to the drawing or changes pixels does so
 * through this file ("the listeners" below), never past it with a call of gpu_soft.h or gpu_classic.h of its own: only so does it
 * reach the renderer that draws, in every mode and across a change of mode.
 *
 * A frame, here, ends at a GP1(05h) word (the display start: the game's PutDispEnv, once per drawn frame).
 *
 * A change of mode, by gpu_select_set_mode or by a failure, may fall on any word of the input: between two commands, inside an
 * upload's data, between two GPUREAD reads. From there on the picture and the port reads are the uninterrupted original renderer's,
 * but for the pixels the Vulkan GPU drew before (the tolerance of renderer-plan.md), because the state is never moved: it is the
 * software GPU's all along, and only pixels cross.
 *
 * If the Vulkan GPU reports a failure while it draws, the switch goes back to the software GPU with one line on stderr: the
 * software VRAM becomes the last picture that was read back, the software GPU draws the journal over it, and the game goes on
 * (gpu_select_mode then says GPU_SELECT_SOFT). */

typedef enum {
    GPU_SELECT_SOFT = 0,
    GPU_SELECT_VULKAN = 1,
    GPU_SELECT_SHADOW = 2
} GpuSelectMode;

/* Changes the mode, at any point of the input: going to GPU_SELECT_VULKAN or GPU_SELECT_SHADOW from GPU_SELECT_SOFT starts the
 * Vulkan GPU if needed and gives it the software GPU's VRAM and drawing environment; leaving GPU_SELECT_VULKAN writes the Vulkan
 * VRAM into the software GPU's. `every` (shadow mode):
 * compare each `every`-th frame, 0 = 30. Returns 0, or -1 with the reason in `why` and the mode unchanged (so a failure to start
 * Vulkan leaves the software GPU in charge; so does GPU_SELECT_VULKAN while gpu_select_hold_soft_pixels holds). */
int gpu_select_set_mode(GpuSelectMode mode, u32 every, char *why, size_t why_size);

GpuSelectMode gpu_select_mode(void);
/* Report the current mode immediately and each subsequent change, including fallback. */
typedef void (*GpuModeChanged)(GpuSelectMode);
void gpu_select_on_mode(GpuModeChanged changed);

/* The scale the Vulkan GPU draws at (docs/design-2.0/scale-play.md): the 3D scene is drawn `scale` times as large in each
 * direction; what the game reads, copies and gets back from this file stays the 1024 x 512 words of the original size. May be
 * called at any point of the input; the callers use the edge between two frames. In GPU_SELECT_SOFT the number is kept for
 * the next start of the Vulkan GPU. A device without the memory gets the largest scale below that it has room for:
 * gpu_select_scale says which. Returns 0, or -1 with the reason: a number out of range, GPU_SELECT_SHADOW with a scale
 * above 1 (it compares at the original size; nothing changes), or a Vulkan GPU that failed (the fallback of every failure
 * has then been made). */
#define GPU_SELECT_MAX_SCALE 8u
int gpu_select_set_scale(u32 scale, char *why, size_t why_size);

/* The same for "Smooth edges" (docs/design-2.0/smooth-edges.md): the scene drawn `shrink` times larger still than `scale` and
 * shrunk to `scale` by the window's presenter. scale x shrink is at most GPU_SELECT_MAX_SCALE. A device without the memory for
 * the larger picture gets `scale` with a shrink of 1: gpu_select_shrink says which. gpu_select_set_scale(N) is (N, 1). */
int gpu_select_set_picture(u32 scale, u32 shrink, char *why, size_t why_size);

/* Depth, motion and masks for FSR 2.3 and 3.1 (vk/gpu_vk.h, gpu_vk_inputs): from the next gpu_select_set_picture on.
 * gpu_select_inputs_made: the Vulkan GPU draws with them now. */
void gpu_select_inputs(int on);
int gpu_select_inputs_made(void);

/* The scale in force, the one the picture is shown at: 1 unless the Vulkan GPU draws (GPU_SELECT_VULKAN); and how many times
 * larger than that it is drawn. */
u32 gpu_select_scale(void);
u32 gpu_select_shrink(void);

/* gpu_soft_reset, and the Vulkan GPU's reset when it runs */
void gpu_select_reset(void);

/* DrawOTag renders from then on: gpu_soft_install in GPU_SELECT_SOFT, else this file's sink (with a packet listener: this file's
 * sink in every mode). */
void gpu_select_install(void);

/* the three ports, as gpu_soft_gp0 / gpu_soft_gp1 / gpu_soft_gpuread */
u32 gpu_select_gp0(const u32 *words, u32 count);
void gpu_select_gp1(u32 word);
u32 gpu_select_gpuread(void);

/* The 1024x512 VRAM the picture is read from, as gpu_soft_vram: the software GPU's own, or in GPU_SELECT_VULKAN a copy of the Vulkan
 * VRAM brought up to date by this call (valid until the next call of this file). */
const u16 *gpu_select_vram(void);

/* Nobody sees the frame buffers from now on (Skip cutscene; 0: they are seen again). In GPU_SELECT_SOFT and GPU_SELECT_VULKAN a polygon,
 * line or rectangle whose draw area lies in the frame buffers is then decoded and not drawn, by the one rule gpu_soft_unseen_at; all
 * other input (uploads, copies, fills, reads, drawing elsewhere in VRAM) is carried out, and state and counters are as ever.
 * GPU_SELECT_SHADOW draws everything: it compares full pictures. The flag outlives a reset, a change of mode and a fallback. */
void gpu_select_set_unseen(int on);

/* 1 while the display shows a frame buffer that was not cleared since the flag above went off: it holds a picture from before the run, or one
 * drawn over it. */
int gpu_select_picture_old(void);

/* gpu_soft_vram_hash over gpu_select_vram() */
u32 gpu_select_vram_hash(void);

/* ---- the listeners: how a feature hears the drawing or writes pixels of its own -------------------------------------------- */

/* The ordering-table listener (the flicker recorder): `before` is called with each packet of gpu_walk_ot just before its words
 * reach the renderer or renderers of the mode, `after` just after (either may be NULL; both NULL: no listener). It stays in place
 * across every change of mode and a fallback: the switch, not the listener, owns the walker's sink. Needs gpu_select_install. */
typedef void (*GpuSelectPacketFn)(const u32 *words, u32 count, void *user);
void gpu_select_set_packet_listener(GpuSelectPacketFn before, GpuSelectPacketFn after, void *user);

/* For a feature that reads what only the software GPU's rasterizer makes (its paint history, gpu_soft_set_history): 1 takes a hold,
 * 0 gives one back. Returns -1, and takes none, in GPU_SELECT_VULKAN (the software GPU draws nothing there); while a hold is out
 * gpu_select_set_mode refuses GPU_SELECT_VULKAN. GPU_SELECT_SHADOW is fine: the software GPU draws as ever. */
int gpu_select_hold_soft_pixels(int on);

/* The write watch (button pictures): gpu_soft_watch's reports of writes to VRAM, without the pointer: the pixels are read with
 * gpu_select_read_rect and written with gpu_select_write_rect, so they are the drawing renderer's. GPU_WATCH_START comes at once.
 * In GPU_SELECT_SOFT and GPU_SELECT_SHADOW the reports are the software GPU's own, at its own moments. In GPU_SELECT_VULKAN the
 * switch makes them from the commands, each before the Vulkan side runs the command (GPU_UPLOAD_END after the upload's pixels are
 * written): a fill's, a copy's and an upload's exactly as the software GPU reports them; a polygon's, a line's and a rectangle's
 * pixels in the watched corner (x >= 960, y >= 256) one by one, as the software GPU reports the pixels it draws: it draws that one
 * command over a copy of the Vulkan VRAM to say so (only when the command's box reaches the corner). NULL: no watch. */
typedef void (*GpuSelectWatch)(GpuWrite event, u32 x, u32 y, u32 w, u32 h);
void gpu_select_watch(GpuSelectWatch watch);

/* The w x h rectangle at (x, y) of the VRAM the picture is drawn in (no wrap: x + w <= 1024, y + h <= 512, else 0 and nothing
 * done), out of it or into it as it is (no mask rule). The write goes to every renderer that holds pixels: the software GPU's VRAM
 * (GPU_SELECT_SOFT, GPU_SELECT_SHADOW), the Vulkan VRAM (GPU_SELECT_VULKAN, GPU_SELECT_SHADOW: both alike, so shadow mode's
 * comparison does not see it; a write from a watch in the middle of a GP0 call reaches the Vulkan side of shadow mode at the same
 * place in that call, before the commands behind it), and in GPU_SELECT_VULKAN into the journal at its place in the input, so that a fallback keeps it.
 * A change of mode carries the pixels like any others. Both may be called from a watch. */
int gpu_select_read_rect(u32 x, u32 y, u32 w, u32 h, u16 *out);
int gpu_select_write_rect(u32 x, u32 y, u32 w, u32 h, const u16 *in);

/* What the switch has seen since the mode was last set. `gap_*` (the names are older than the plan's rows V4 to V6): the three
 * drawing kinds those rows brought, counted in GPU_SELECT_VULKAN and GPU_SELECT_SHADOW. */
typedef struct {
    u32 frames;             /* GP1(05h) words */
    u32 commands;           /* GP0 commands sent on to the Vulkan GPU or handled here */
    u32 gap_dither;         /* polygons drawn under dithering (GP0(E1h) bit 9; Gouraud or modulated texture) */
    u32 gap_window;         /* textured primitives under a texture window (GP0(E2h) not 0) */
    u32 gap_lines;          /* lines and polylines (40h..5Fh) */
    u32 copies;             /* GP0(80h): done here on the Vulkan VRAM */
    u32 reads;              /* GP0(C0h): answered here from the Vulkan VRAM */
    u32 frames_compared;    /* shadow mode */
    u32 calls_compared;
    u32 pixels_differing;   /* over every compared call, any class */
    u32 pixels_carried;     /* found different at the start of a compared frame behind frames that were not compared: left by those */
    u32 rows_outside;       /* classes outside the tolerance (gpu_select_report names them) */
    u32 rows_unjudged;      /* classes with differing pixels that got no verdict (gpu_select_report names them) */
    u32 pixels_unjudged;    /* those pixels: of an interpolated polygon in a call that cannot be drawn again by itself */
    u32 pixels_stray;       /* found different where a compared frame ends (its GP1(05h) word, a change of mode, the report):
                             * outside every compared call's box, so nobody judged them */
    u32 ends_unread;        /* compared frames that ended with the Vulkan VRAM unreadable (a failed read there, or the failure
                             * that ended shadow mode): their leftover pixels are not known */
    u32 patches_late;       /* a listener's writes that reached the Vulkan copy only at the end of their call (none is expected) */
    u32 fallbacks;          /* times the Vulkan GPU failed and the software GPU took over */
} GpuSelectStats;

void gpu_select_stats(GpuSelectStats *out);

/* ---- the packet's address (docs/design-2.0/precise-lookup.md; renderer-plan.md, row P2) ------------------------------------
 *
 * The ordering-table walker hands its sink the words of a packet where they lie in the arena (gpu_classic.h): that host address is
 * the key the exact corners are recorded under (src/pc/features/precise/record.h), and it is known only here, before any renderer
 * copies the words. A watcher is told every polygon (GP0 20h..3Fh) on its way to a renderer, in every mode, once, in input order:
 *   source  where words[0] was read from in the packet (word i of the polygon at source + i; a packet may hold several commands),
 *           or NULL: the command did not come through an ordering table (a GP0 word a library call wrote straight, such as
 *           PutDrawEnv's clear; a test card). Uploads (their data comes by DMA or by port writes, never as a polygon), fills,
 *           copies are not told at all. With Vulkan layers enabled the watcher also receives addressed
 *           lines and rectangles. For these only, record[0] is a projection hit flag, never a frame-list id.
 *   record  four words the watcher may fill, one per corner (0: nothing). The switch puts them into the polygon's entry of the
 *           kept frame list (FrameListEntry.record) when the lists are kept and the entry was; otherwise they go nowhere yet (the
 *           drawing task, plan row P3, takes them at the same place).
 * The watcher must not write through either pointer: the words are the game's. The software GPU never sees the address. A frame
 * list drawn again is not told (its polygons were, when they came). NULL (the default): nobody is told, and in GPU_SELECT_SOFT the
 * walker's sink is the software GPU's own again; with a watcher it is this file's, which tells the watcher and then calls the
 * software GPU's with the same words. */
typedef void (*GpuSelectPolygonFn)(void *user, const u32 *source, const u32 *words, u32 count, u32 record[4]);
/* Allow the presenter to separate an ordered screen-space suffix. A lost
 * projection record invalidates both pending pages until a fresh clear. */
void gpu_select_layers(int enabled);

void gpu_select_watch_polygons(GpuSelectPolygonFn fn, void *user);

/* ---- drawing with the exact corners (docs/design-2.0/steady-models.md; renderer-plan.md, row P3) ----------------------------
 *
 * The one who draws with what the watcher found. In GPU_SELECT_VULKAN only, right after the watcher was told a polygon of the
 * game's input and right before the Vulkan GPU gets it, `fn` is asked with the polygon's words and the watcher's four record
 * words. It answers 1 with `out` filled for every corner of the polygon (vk/vk_backend.h, GpuVkCorner: all corners or none), and
 * the Vulkan GPU is then given them for this one polygon (vkback_exact); or 0, and the polygon is drawn as ever. Direct draws use replay=0.
 * Kept exact polygons ask again with replay=1 and the saved record words. The software
 * GPU, whose state and answers are the game's, never hears of it. NULL (the default): nobody is asked. */
typedef int (*GpuSelectExactFn)(void *user, const u32 *words, u32 count, const u32 record[4], GpuVkCorner out[4], int replay);
void gpu_select_draw_exact(GpuSelectExactFn fn, void *user);

/* ---- the frame lists (vk/framelist.h; docs/design-2.0/renderer-plan.md, row V10) ------------------------------------------------
 *
 * `on`: from here on the switch keeps what the Vulkan renderer is given as the two frame lists of vk/framelist.h, in
 * GPU_SELECT_VULKAN and GPU_SELECT_SHADOW (in GPU_SELECT_SOFT nothing is kept: the lists are FRAMELIST_NONE). A list begins again,
 * partial, at every change of mode, at gpu_select_reset and at this call; after a failure of the Vulkan GPU both are gone. Off (the
 * default): nothing is kept and no function of framelist.c is called. Neither changes what is drawn or what the game reads.
 * `check_every` (developers; 0: never): every check_every-th list that began at a flip is drawn again when its flip comes, onto the
 * VRAM as it was when the list began, and the result is compared with the VRAM the direct run left
 * (gpu_select_framelist_check). Above 1x keep both list boundaries at drawing size even for manual checks. */
void gpu_select_framelist(int on, u32 check_every);
/* Keep commands without diagnostic image snapshots. Manual scaled checks
 * return -1 in this mode and at either end of a split scaled upload. */
void gpu_select_motion_lists(void);
/* The same lists for a reader that only asks which list is which (the velocity picture's answers): nothing is copied at a
 * flip and no private picture is drawn. gpu_select_motion_lists before or after it wins. */
void gpu_select_answer_lists(void);
void gpu_select_answer_lists_off(void);
/* Plan row P6: asked for every polygon right after gpu_select_draw_exact's function, with the same words and record words
 * and with the exact corners it gave (NULL: none, the polygon is drawn whole-pixel). It fills `by` and answers the class
 * (vk/vk_backend.h, GPU_VK_MOTION_*), which the Vulkan GPU is given for this one polygon (vkback_motion). Direct draws only: a
 * list drawn again draws no velocity. NULL (the default): nobody is asked. */
typedef u32 (*GpuSelectMotionFn)(void *user, const u32 *words, u32 count, const u32 record[4], const GpuVkCorner *exact,
                                 GpuVkMotion by[4]);
void gpu_select_draw_motion(GpuSelectMotionFn fn, void *user);
/* Arm the next flip only. The callback gets a private copy of a polygon
 * and may change its position words and, for a steady polygon, its corners.
 * A NULL callback disarms replay. Pixels are for the test reader only. */
typedef void (*GpuBetweenFn)(u32 *words, const u32 record[4], GpuVkCorner *exact);
void gpu_select_between(GpuBetweenFn blend);
/* The same for a textured sprite of any size (GP0 64h..67h, four words) of an armed replay: may move it, and returns how
 * many more sprites of four words to draw right behind it, under the same state (0: none). Stays set until the next reset. */
typedef u32 (*GpuBetweenSpriteFn)(const u32 *source, u32 *words, const u32 (**extra)[4]);
void gpu_select_between_sprites(GpuBetweenSpriteFn move);
/* Polygons an armed replay draws beside its list: asked before each entry `index` of list `which` and once behind the last,
 * answers how many to draw there. Each is an entry of its own (kind, code, vertices, count, env) with its words and, if
 * `exact`, its corners. Stays set until the next reset. */
typedef struct {
    FrameListEntry entry;
    u32 words[12];
    GpuVkCorner at[4];
} GpuBetweenPolygon;
typedef u32 (*GpuBetweenFillFn)(u32 which, u32 index, const GpuBetweenPolygon **out);
void gpu_select_between_fill(GpuBetweenFillFn fill);
/* The exact corners a kept entry was drawn at; 0: none, or their records are gone. */
int gpu_select_exact_corners(const FrameListEntry *e, const u32 *words, GpuVkCorner at[4]);
int gpu_select_between_ready(void);
/* For the test reader: the armed replay could not be made because its list began or ended in the middle of an upload. */
int gpu_select_between_split(void);
int gpu_select_between_pixels(u32 *out, int live);

/* The in-between pictures of the list being drawn, for the window (features/interp/frame_rate.h). `seeds` is asked at each
 * flip (GP1(05h)) while the motion lists are kept: how many copies of the VRAM of that moment to keep, 0 to 3. Right after
 * the ordering table was walked each gpu_select_between_walk draws the list so far again, with moved corners, into the next
 * copy: 1, or 0 when it could not be drawn whole. gpu_select_between_step: 1 while the picture of walk `step` (from 1) since
 * the last flip can be shown. NULL: one copy at every flip, for gpu_select_between. */
typedef u32 (*GpuBetweenSeeds)(void);
void gpu_select_between_ahead(GpuBetweenSeeds seeds);
int gpu_select_between_walk(GpuBetweenFn blend);
int gpu_select_between_step(u32 step);
/* 0: the graphics device has no memory for the copies at this scale */
int gpu_select_between_room(void);
/* Discard the previous presentation and notify the exact-corner recorder. */
void gpu_select_reset_history(void);
/* Only the kept lists begin anew. For a change that leaves the size of the drawing: the corners' records hold, and without them the
 * picture in hand would be drawn in whole pixels, one small jump. */
void gpu_select_restart_lists(void);
typedef void (*GpuHistoryReset)(void);
void gpu_select_on_history_reset(GpuHistoryReset forget);
int gpu_select_framelist_on(void);

/* Draws list `which` (0 current, 1 previous) again onto `begin` (a whole VRAM, as gpu_select_vram gave it when the list began)
 * and compares all 1024 x 512 pixels with `end`, then the full scaled attachment against the direct drawing (coordinates
 * in drawing pixels for that comparison). The receiver is the renderer whose VRAM gpu_select_vram shows: the software GPU in
 * GPU_SELECT_SHADOW, the Vulkan GPU in GPU_SELECT_VULKAN (through the switch's own decoder, copies and uploads included). The
 * VRAM, the GPU's state, the switch's counters and the lists are afterwards as before the call. Returns 0 equal, 1 different (the
 * first differing pixel in *bad_x, *bad_y; either may be NULL), -1 not done: GPU_SELECT_SOFT, a list that is FRAMELIST_NONE or not
 * replayable, GPU_SELECT_SHADOW while gpu_select_hold_soft_pixels holds (the recorder would take the commands drawn again for the
 * game's), or a failure of the Vulkan GPU. No listener (gpu_select_watch, the packet and polygon listeners) hears what is drawn again. */
int gpu_select_framelist_check(u32 which, const u16 *begin, const u16 *end, u32 *bad_x, u32 *bad_y);

/* the checks at the flips since the program started */
typedef struct {
    u32 checked;            /* lists drawn again and compared */
    u32 differing;          /* of those: not equal to the direct run */
    u32 lost;               /* exact polygons replayed at whole corners for lack of records, manual checks included */
    u32 not_replayable;     /* lists due for a check that were over the ceiling: not checked */
    u32 unsure;             /* checks not done or not finished (a recorder's hold, a failure of the Vulkan GPU): no verdict */
} GpuSelectListCheck;

void gpu_select_framelist_checks(GpuSelectListCheck *out);

/* Prints the totals: the three kinds with their counts and, in shadow mode, one row per GP0 code and kind (commands, calls
 * compared, pixels the software GPU changed, pixels differing, permille, largest 5-bit step, far pixels, pixels not judged), for
 * each of the three kinds whether it was judged, seen but never in a compared call, or `not seen` (neither is a verdict), and one
 * verdict line: `gpu_select: shadow: inside the tolerance`, `... outside the tolerance: <codes>` or `... no verdict: pixels were
 * not judged`. Every row is judged by its GP0 code as the renderer's reference test judges it (src/pc/gpuvk/vkcmp.c; the plan's
 * "Tolerance"): fills, copies, uploads, lines, rectangles and flat untextured polygons exact; a Gouraud or textured polygon pixel
 * by pixel: every differing pixel must be covered by the polygon and be near (the mask bit equal; a Gouraud colour within one
 * 5-bit step; a texture's colour that of a texel at most the polygon's step away: the software GPU draws the command again with
 * its texture coordinates moved), and the row's share of differing pixels is limited. So one wrong pixel, a wrong mask bit or an
 * arbitrary colour, fails its row in every class. What the comparison could not judge is never counted as fine: the differing
 * pixels of an interpolated polygon in a call that holds more than that one drawing command (or an upload, or a listener's write,
 * or while the software GPU's paint history is recorded), pixels found different outside every compared call, a listener's
 * write that came late and a compared frame whose end could not be read are counted, printed as `not judged`, and the verdict is
 * then `no verdict` (or `outside`), never `inside`. Pixels outside every compared call are looked for where each compared frame
 * ends, and here for the last one (no frame boundary follows it), so under `shadow:N` a frame that is not compared cannot hide them.
 * Pixels left by frames that were not compared are counted apart (`carried`): shadow mode compares every N-th frame and says so.
 * Returns the number of rows outside plus the number of things not judged: 0 only with the verdict `inside`. */
u32 gpu_select_report(FILE *out);

#endif /* PC_GPU_SELECT_H */
