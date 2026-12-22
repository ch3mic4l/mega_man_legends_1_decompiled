#ifndef PC_GPU_FBCENSUS_H
#define PC_GPU_FBCENSUS_H

#include "common.h"

#include <stdio.h>

/* The framebuffer census (2.0 renderer row V11, docs/design-2.0/renderer-plan.md, "Framebuffer census"; tools/pc/vk_fbcensus.py): a
 * developer hook at the software GPU's input that lists where the game uses the picture itself as a texture or reads it back. A renderer
 * that draws into a VRAM image N times larger breaks at each such place unless it knows it. Off by default: nothing is installed and
 * nothing is recorded until fbcensus_begin; `pc_game` starts it only when the environment names a folder (PC_FBCENSUS_DIR).
 *
 * It observes every GP0 command and GP1 word gpu_soft receives (gpu_soft_set_observer), before the command runs, and keeps:
 *   - the frame: the number of GP1(05h) words (display start: one per PutDispEnv) seen so far;
 *   - the display buffers: the display rectangle now and the one before the last GP1(05h) that changed it;
 *   - the drawn areas of this frame and the last: the drawing area (GP0 E3h/E4h) in force at each polygon, line or rectangle, each
 *     GP0(02h) fill and each GP0(80h) copy destination. These and the display buffers are the "picture". (The head of the table
 *     lists the drawing areas and fills met; copy destinations are not listed there: each copy is a row.)
 * A case is recorded for:
 *   TEX      a textured polygon or rectangle whose sampled texels (the box of its U/V in its texture page; the whole page under a
 *            texture window) overlap the picture;
 *   TEXPAGE  one whose page overlaps the picture while its sampled box does not (the brief's wider reading; kept apart: a page is
 *            256 texels square whatever the primitive samples);
 *   CLUT     one (4- or 8-bit) whose palette row overlaps the picture;
 *   COPY     every GP0(80h) VRAM-to-VRAM copy (the target says what its source or destination overlaps, `none` if neither);
 *   READ     every GP0(C0h) VRAM read by the CPU;
 *   UPLOAD   a GP0(A0h) upload whose rectangle overlaps the picture.
 * Cases with the same key (class, command byte, route, areas, texture page and palette words, target, 4 KiB page of the packet, call
 * chain) are one row with a count, the first and last frame and pass, and the stage at the first. Rows past FBCENSUS_MAX_ROWS are
 * counted as dropped (the tool turns that into a GAP, never a clean result).
 *
 * "Who built it": for a packet from an ordering table, its address in PS1 RAM (the tool names the data symbol when the primitive is
 * static); for a command a libgpu call sent directly (LoadImage, MoveImage...), the return addresses of the call chain (glibc
 * backtrace; none on other C libraries), which the tool names from the program's symbol table. */

#define FBCENSUS_MAX_ROWS 262144u     /* a power of two; the first full run met 65,536 in three legs of the ending (one row per sampled box) */
#define FBCENSUS_CALLERS 8

/* What the census asks the program it runs in; any pointer may be NULL (the value is then 0). */
typedef struct {
    u32 (*pass)(void);          /* the frame loop's pass */
    s32 (*stage)(void);         /* the stage number, 0..255, or -1 */
} FbCensusContext;

/* Starts the census: clears its state and installs the observer. -1 with a message when one is already live. */
int fbcensus_begin(const FbCensusContext *ctx, char *err, size_t err_size);

/* 1 between fbcensus_begin and fbcensus_end */
int fbcensus_active(void);

/* Removes the observer; the rows stay readable until the next fbcensus_begin. */
void fbcensus_end(void);

/* Rows kept, and cases that found the table full. */
u32 fbcensus_rows(void);
u32 fbcensus_dropped(void);

/* Writes the table (the format tools/pc/vk_fbcensus.py reads: a `# fbcensus 1` head line, one row a line, a `# end rows=N` line
 * last). 0, or -1 when a write failed. */
int fbcensus_write(FILE *f, const char *leg);

/* The table's name from a press file's path (NULL or empty: "run"): its bare file name without `.press`. The folders before it are
 * dropped: what ends at the last `/`, and with `windows` also at the last `\`, or a drive prefix (`C:leg.press`). What is left must
 * be a plain name: an empty one, `.`, `..`, one longer than FBCENSUS_NAME_MAX, one that still holds `/`, `\`, `:` or a control
 * character (on either system) are refused: -1 with a message, `name` empty. (No rule for Windows' device names: the Windows
 * build has no writer, see fbcensus_begin_dir.)
 * pc_game passes its own system; the tests ask for both. */
#define FBCENSUS_NAME_MAX 200
int fbcensus_leg_name(const char *leg, int windows, char *name, size_t size, char *err, size_t err_size);

/* What pc_game does with PC_FBCENSUS_DIR: fbcensus_begin, and at exit the table goes to DIR/<name>.fbcensus.tsv, <name> being
 * fbcensus_leg_name's. It writes only inside DIR, which must exist and is opened here: at exit the table is written under the
 * temporary name <name>.fbcensus.tsv.tmp, created there exclusively (an existing file or link of that name, another run's or a
 * leftover, is not touched and no table is written), and renamed over the final name only when that is free or a plain file with a
 * single link, so a file with the final name is whole. A table that cannot be written is one line on stderr at exit; the exit
 * status does not change (tools/pc/vk_fbcensus.py reports the leg's missing table as a GAP). -1 with a message on failure.
 *
 * The Windows build has no writer (FBCENSUS_NO_WRITER in fbcensus.c: the census is a developer's measuring tool that runs on Linux
 * only): there this prints one line on stderr, `pc_game: fbcensus: the framebuffer census is not in the Windows build`, starts no
 * census, touches no file and returns 0, so the program goes on. */
int fbcensus_begin_dir(const char *dir, const char *leg, const FbCensusContext *ctx, char *err, size_t err_size);

#endif /* PC_GPU_FBCENSUS_H */
