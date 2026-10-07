#ifndef PC_GPUSOFT_SCENES_H
#define PC_GPUSOFT_SCENES_H

/* The scenes exported for the comparison with PCSX-Redux (tools/pc/redux_vram.py; docs/pc-redux.md, "Comparing with
 * PCSX-Redux"). A scene is a program for the GPU: the exact GP0/GP1 words it receives, starting with a GPU reset and a
 * clear of the whole VRAM. The recorder here taps gpu_soft's ports, so whatever drives gpu_soft (direct GP0 calls, the
 * libgpu HLE, DrawOTag through the sink) is recorded as the hardware would see it; at the end of the scene the VRAM
 * gpu_soft produced is saved next to it.
 *
 * Files written under <dir>: scenes.bin (format in tools/pc/redux_vram.py: parse_scenes) and ours/NNNN.vram (the 1 MiB
 * VRAM, little-endian halfwords, row-major). */
#include "common.h"

#include <stddef.h>

/* The GP0 words the recorded reset sends after GP1(00h): four GP0(02h) fills of 512 x 256 (colour 0) covering the VRAM. Returns
 * the word count, `*words` the words (static). gpu_soft_reset's own memset is what the exported VRAM starts from, so replaying
 * these on a dirty gpu_soft must give the same all-zero VRAM (tested in gpusoft.c). */
u32 scenes_reset_fills(const u32 **words);

/* Opens <dir>, <dir>/ours; installs the tap. 0 on success. */
int scenes_open(const char *dir);

/* Starts a scene: resets gpu_soft (recorded as GP1(00h) and `scenes_reset_fills`). `cell_w` x `cell_h` > 0 says the
 * scene is a grid of independent shapes of that cell size (the comparison then also counts differing cells). */
void scenes_begin(const char *name, u32 cell_w, u32 cell_h);

/* Ends it: saves the VRAM and the words. A scene that leaves a transfer pending, overruns a packet or is bigger than the
 * player's input buffer is an error (reported, counted). */
void scenes_end(void);

/* Writes scenes.bin and removes the tap. Returns the number of errors (0 = fine). */
int scenes_close(void);

/* A GP0(C0h) read of the w x h rectangle at (x, y) (the fields as the command takes them: sizes are masked by psx-spx's
 * copy rule), then reads every word of it through gpu_soft_gpuread: the words are recorded in the scene as GPUREAD
 * chunks, for the player to read and the comparison to check. Returns the word count read. */
u32 scenes_read(u32 x, u32 y, u32 w, u32 h);

/* Every sweep scene (everything but the two the test program owns). */
void scenes_sweeps(void);

/* ---- playing scene files back through gpu_soft (playscenes.c) ----------------------------------------------------- */

/* Plays the chunk stream `words[0..n)` (tools/pc/redux_vram.py: Scene.chunks) into gpu_soft as it stands: kind 0 and 2 through
 * gpu_soft_gp0, kind 1 word by word through gpu_soft_gp1, kind 3 as that many gpu_soft_gpuread calls. 0, or -1 with a message (a bad
 * chunk header, a chunk running past the end). */
int scenes_play_words(const u32 *words, u32 n, char *err, size_t err_size);

/* Called after each scene of a file has been played (gpu_soft holds its VRAM). */
typedef void (*ScenePlayed)(u32 index, const char *name, u32 nwords, void *user);

/* Plays every scene of a `GPUSCN02` image (the scenes.bin of --export-scenes, or a gpucap_write file), each after gpu_soft_reset. 0, or -1
 * with a message (not a scenes file, truncated, trailing bytes, a bad chunk). */
int scenes_play_image(const u8 *data, size_t size, ScenePlayed done, void *user, char *err, size_t err_size);

/* `pc_gpusoft --play-scenes FILE DIR`: scenes_play_image on the file, VRAM of scene i written to DIR/NNNN.vram (1 MiB, little-endian
 * halfwords, as `--export-scenes` writes ours/NNNN.vram) and one line per scene on stdout. Returns 0, or 2 on a problem. */
int scenes_play_file(const char *file, const char *dir);

#endif /* PC_GPUSOFT_SCENES_H */
