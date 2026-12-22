#ifndef PC_GPU_SELECT_H
#define PC_GPU_SELECT_H

#include "common.h"

#include <stddef.h>
#include <stdio.h>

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
 *                      GP0(80h) copy and a GP0(A0h) upload are done here on the Vulkan VRAM (read, mask rules, write: the
 *                      renderer itself skips the copy until plan row V6). The picture is a copy of the Vulkan VRAM, read back when
 *                      it is asked for (gpu_select_vram); the input since then is kept (the journal).
 *   GPU_SELECT_SHADOW  for developers: the software GPU runs exactly as in GPU_SELECT_SOFT and stays what the game and the picture
 *                      see; the Vulkan GPU gets the same input beside it, and every `every`-th frame the two VRAMs are compared
 *                      after each call that draws. The first difference is printed with its primitive class, the totals per class
 *                      by gpu_select_report.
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
 * Vulkan leaves the software GPU in charge). */
int gpu_select_set_mode(GpuSelectMode mode, u32 every, char *why, size_t why_size);

GpuSelectMode gpu_select_mode(void);

/* gpu_soft_reset, and the Vulkan GPU's reset when it runs */
void gpu_select_reset(void);

/* DrawOTag renders from then on: gpu_soft_install in GPU_SELECT_SOFT, else this file's sink. */
void gpu_select_install(void);

/* the three ports, as gpu_soft_gp0 / gpu_soft_gp1 / gpu_soft_gpuread */
u32 gpu_select_gp0(const u32 *words, u32 count);
void gpu_select_gp1(u32 word);
u32 gpu_select_gpuread(void);

/* The 1024x512 VRAM the picture is read from, as gpu_soft_vram: the software GPU's own, or in GPU_SELECT_VULKAN a copy of the Vulkan
 * VRAM brought up to date by this call (valid until the next call of this file). */
const u16 *gpu_select_vram(void);

/* gpu_soft_vram_hash over gpu_select_vram() */
u32 gpu_select_vram_hash(void);

/* What the switch has seen since the mode was last set. `gap_*`: the primitives the Vulkan GPU does not yet draw as the PS1 does
 * (the plan's rows V4 to V6), counted in GPU_SELECT_VULKAN and GPU_SELECT_SHADOW. */
typedef struct {
    u32 frames;             /* GP1(05h) words */
    u32 commands;           /* GP0 commands sent on to the Vulkan GPU or handled here */
    u32 gap_dither;         /* polygons drawn under dithering (GP0(E1h) bit 9; Gouraud or modulated texture) */
    u32 gap_window;         /* textured primitives under a texture window (GP0(E2h) not 0) */
    u32 gap_lines;          /* lines and polylines (40h..5Fh): not drawn at all */
    u32 copies;             /* GP0(80h): done here on the Vulkan VRAM */
    u32 reads;              /* GP0(C0h): answered here from the Vulkan VRAM */
    u32 frames_compared;    /* shadow mode */
    u32 calls_compared;
    u32 pixels_differing;   /* over every compared call, any class */
    u32 pixels_carried;     /* found different at the start of a compared frame: left by the frames not compared */
    u32 rows_outside;       /* classes outside the tolerance (gpu_select_report names them) */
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
 *           copies, lines and rectangles are not told at all.
 *   record  four words the watcher may fill, one per corner (0: nothing). The switch puts them into the polygon's entry of the
 *           kept frame list (FrameListEntry.record) when the lists are kept and the entry was; otherwise they go nowhere yet (the
 *           drawing task, plan row P3, takes them at the same place).
 * The watcher must not write through either pointer: the words are the game's. The software GPU never sees the address. A frame
 * list drawn again is not told (its polygons were, when they came). NULL (the default): nobody is told, and in GPU_SELECT_SOFT the
 * walker's sink is the software GPU's own again; with a watcher it is this file's, which tells the watcher and then calls the
 * software GPU's with the same words. */
typedef void (*GpuSelectPolygonFn)(void *user, const u32 *source, const u32 *words, u32 count, u32 record[4]);
void gpu_select_watch_polygons(GpuSelectPolygonFn fn, void *user);

/* ---- the frame lists (vk/framelist.h; docs/design-2.0/renderer-plan.md, row V10) ------------------------------------------------
 *
 * `on`: from here on the switch keeps what the Vulkan renderer is given as the two frame lists of vk/framelist.h, in
 * GPU_SELECT_VULKAN and GPU_SELECT_SHADOW (in GPU_SELECT_SOFT nothing is kept: the lists are FRAMELIST_NONE). A list begins again,
 * partial, at every change of mode, at gpu_select_reset and at this call; after a failure of the Vulkan GPU both are gone. Off (the
 * default): nothing is kept and no function of framelist.c is called. Neither changes what is drawn or what the game reads.
 * `check_every` (developers; 0: never): every check_every-th list that began at a flip is drawn again when its flip comes, onto the
 * VRAM as it was when the list began, and the result is compared with the VRAM the direct run left
 * (gpu_select_framelist_check); two whole-VRAM reads per checked list. */
void gpu_select_framelist(int on, u32 check_every);
int gpu_select_framelist_on(void);

/* Draws list `which` (0 current, 1 previous) again onto `begin` (a whole VRAM, as gpu_select_vram gave it when the list began)
 * and compares all 1024 x 512 pixels with `end`. The receiver is the renderer whose VRAM gpu_select_vram shows: the software GPU in
 * GPU_SELECT_SHADOW, the Vulkan GPU in GPU_SELECT_VULKAN (through the switch's own decoder, copies and uploads included). The
 * VRAM, the GPU's state, the switch's counters and the lists are afterwards as before the call. Returns 0 equal, 1 different (the
 * first differing pixel in *bad_x, *bad_y; either may be NULL), -1 not done: GPU_SELECT_SOFT, a list that is FRAMELIST_NONE or not
 * replayable, or a failure of the Vulkan GPU. */
int gpu_select_framelist_check(u32 which, const u16 *begin, const u16 *end, u32 *bad_x, u32 *bad_y);

/* the checks at the flips since the program started */
typedef struct {
    u32 checked;            /* lists drawn again and compared */
    u32 differing;          /* of those: not equal to the direct run */
    u32 not_replayable;     /* lists due for a check that were over the ceiling: not checked */
    u32 unsure;             /* checks that could not be finished (a failure of the Vulkan GPU): no verdict */
} GpuSelectListCheck;

void gpu_select_framelist_checks(GpuSelectListCheck *out);

/* Prints the totals: the gaps by class with their counts and, in shadow mode, one row per GP0 code that was compared (commands,
 * pixels the software GPU changed, pixels differing, permille, largest 5-bit step, far pixels) and the verdict line
 * `gpu_select: shadow: inside the tolerance` or `... outside the tolerance: <codes>`. The tolerance is renderer-plan.md's
 * ("Tolerance"), without the texel-distance test (that one draws each command nine times: the capture harness pc_gpuvkcmp
 * runs it): a textured polygon is judged by its share only. Returns the number of rows outside. */
u32 gpu_select_report(FILE *out);

#endif /* PC_GPU_SELECT_H */
