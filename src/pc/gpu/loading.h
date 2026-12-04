#ifndef PC_GPU_LOADING_H
#define PC_GPU_LOADING_H

#include "common.h"

#include <stddef.h>

/* "Loading..." over the black picture of the game's start-up (docs/playing.md), in the game's own message font. Host side only: it is drawn
 * into the window's copy of the picture, never into VRAM or ps1ram. It shows from the first picture until the game's first picture that is
 * not all black, and never again after that; no timer decides it. */

/* KAIFONT.BIN, the font file on the player's disc: its first sector (the game's file table, entry 30: docs/boot-flow.md) and the sectors
 * used, the 0x800-byte chunk header and 16 blocks of 32x32 halfwords (docs/formats/archive.md, type 3). */
#define PC_LOADING_FONT_LBA 1888
#define PC_LOADING_FONT_SECTORS 17
#define PC_LOADING_FONT_SIZE (PC_LOADING_FONT_SECTORS * 0x800)

/* Takes the letters and their colours from the file's bytes and starts showing. 0, or -1 when the bytes are not that file: nothing is shown. */
int pc_loading_start(const u8 *file, size_t size);

/* Once per picture, rgb[w * h * 3]: draws the text (the dots step with `vblank`) and returns 1 while the game has shown only black, else 0. */
int pc_loading_draw(u8 *rgb, u32 w, u32 h, u32 vblank);

#endif /* PC_GPU_LOADING_H */
