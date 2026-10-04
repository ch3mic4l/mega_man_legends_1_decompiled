#ifndef PC_GPU_GPUCAP_H
#define PC_GPU_GPUCAP_H

#include "common.h"

#include <stdio.h>

/* A capture of the GPU's input over a stretch of the game (docs/pc-port.md, "GPU input capture"; `pc_game --dump-gpu-at`): the VRAM and the
 * state of the GPU when it starts, and every GP0/GP1 word the software GPU (gpu_soft.c) receives after that, in the scene format that
 * `tools/pc/redux_vram.py` plays through PCSX-Redux and `pc_gpusoft --play-scenes` plays through gpu_soft again. It answers one question:
 * do two renderers draw the same words differently, or was one of them given other words?
 *
 * The scene it writes (one scene in a `GPUSCN01` file, tools/pc/redux_vram.py: parse_scenes) is:
 *   1. GP1(00h) and four GP0(02h) fills of 512 x 256 in colour 0 (both renderers start from the same state, as every scene);
 *   2. the VRAM as it stood at gpucap_begin: GP0(A0h) at (0,0), 1024 x 512, and its 262,144 words;
 *   3. the drawing environment, the six GP0(E1h..E6h) words (gpu_soft_env), and the display state, GP1(08h), (06h), (07h), (05h), (03h);
 *   4. the words gpu_soft was given from then on, framed as the tap delivers them (gpu_soft.h): one chunk per GP0 command, the image
 *      words of a GP0(A0h), the GP1 words, the GPUREAD words of a GP0(C0h) read, and a gpu_soft_reset as step 1 again. Before each
 *      packet the ordering-table walker delivers there is one GP0(00h) NOP, GPUCAP_OT_MARK | the packet's word count: a NOP changes
 *      nothing in any GPU, and it is how a reader tells the commands that came through DrawOTag from the ones libgpu sent directly
 *      (PutDrawEnv, LoadImage...): the commands of the next `count` words are the packet's. These markers are the only words in the
 *      scene the game's GPU would not have received.
 * Playing 1..4 in order leaves a renderer in the state gpu_soft had when the capture ended, as far as the renderer follows the words.
 * Nothing here is game-specific, but its output is game data (the VRAM holds the game's textures): it stays under build/,
 * never committed. */

/* The NOP that precedes an ordering-table packet in a capture: 0x0054nnnn, nnnn the packet's word count. A GP0(00h) NOP ignores its
 * low 24 bits; the 0x54 distinguishes it from a NOP the game itself might send. */
#define GPUCAP_OT_MARK 0x00540000u

/* Words of one capture beyond the snapshot: the stretch is a few frames; more than this is an error (gpucap_write fails). */
#define GPUCAP_MAX_EVENT_WORDS (64u * 1024u * 1024u)

/* Starts a capture now: copies VRAM and the GPU state, installs the tap (gpu_soft_set_tap; any other tap is replaced). Only one capture
 * is live. -1 with a message when a capture is already live or a GP0(A0h) upload is waiting for data (the state would not be the words').
 * 0 on success. */
int gpucap_begin(char *err, size_t err_size);

/* 1 between a successful gpucap_begin and gpucap_end */
int gpucap_active(void);

/* Stops the capture (removes the tap); the recorded words stay readable until the next gpucap_begin. */
void gpucap_end(void);

/* Words recorded since gpucap_begin (after step 4's start), and the commands among them that drew: polygons, lines, rectangles. */
u32 gpucap_event_words(void);
u32 gpucap_primitives(void);

/* Writes the scene as a one-scene `GPUSCN01` file called `name` (ASCII, at most 95 characters) to `f`. 0, or -1 with a message (the
 * capture overflowed GPUCAP_MAX_EVENT_WORDS, a write failed, no capture was begun). */
int gpucap_write(FILE *f, const char *name, char *err, size_t err_size);

/* The scene's words from step 1 on, in memory: for the tests and for a caller that plays them without a file. The returned buffer is
 * malloc'd (the caller frees it), *n its length in words. NULL with a message on failure. */
u32 *gpucap_scene_words(u32 *n, char *err, size_t err_size);

#endif /* PC_GPU_GPUCAP_H */
