#ifndef PC_PAD_H
#define PC_PAD_H

#include "common.h"

/* The controller ports (docs/pc-port/clock-and-pad.md, "Clock and pad"): port 1 is a digital pad, port 2 has none. SDL-free: the host side
 * (src/pc/sdl/pad_sdl.c, a test) hands it a button mask, and at every vertical blank (clock.c) the buffers InitPAD recorded get the
 * bytes the game reads.
 *
 * The button mask is 16 bits, 1 = pressed, in the bit order of the pad's two data bytes (psx-spx, "Controllers and Memory Cards",
 * "Digital Pad"): the low byte is the first one the pad sends, the high byte the second. On the wire (and in the game's buffer) a
 * pressed button is a 0 bit: the buffer holds the complement. */
#define PC_PAD_SELECT 0x0001u
#define PC_PAD_L3 0x0002u    /* analog pads only (psx-spx); a digital pad never sets it, the mask carries it for them */
#define PC_PAD_R3 0x0004u    /* ditto */
#define PC_PAD_START 0x0008u
#define PC_PAD_UP 0x0010u
#define PC_PAD_RIGHT 0x0020u
#define PC_PAD_DOWN 0x0040u
#define PC_PAD_LEFT 0x0080u
#define PC_PAD_L2 0x0100u
#define PC_PAD_R2 0x0200u
#define PC_PAD_L1 0x0400u
#define PC_PAD_R1 0x0800u
#define PC_PAD_TRIANGLE 0x1000u
#define PC_PAD_CIRCLE 0x2000u
#define PC_PAD_CROSS 0x4000u
#define PC_PAD_SQUARE 0x8000u

/* [P] a digital pad answers {id 0x41, 0x5A, buttons low, buttons high}; the library's buffer holds {status 0 = valid, 0x41, low,
 * high}: the id 0x41 is "digital pad, one halfword of data" ([M], the buffer bytes measured in PCSX-Redux, .team/m6-design-r2-report.md E). L3
 * and R3 are bits of an analog pad's answer; only the digital id exists here: analog and DualShock modes are out of scope. */
#define PC_PAD_STATUS_OK 0x00u
#define PC_PAD_STATUS_NONE 0xFFu    /* [M] no pad in the port */
#define PC_PAD_ID_DIGITAL 0x41u

/* The four bytes of port 1's buffer for a mask: {0x00, 0x41, ~mask & 0xFF, ~mask >> 8}. */
void pc_pad_encode(u16 mask, u8 out[4]);

/* ---- the Psy-Q layer's side (src/pc/psyq/libapi.c) ---- */

/* InitPAD: records the two buffers (host pointers, the caller translated: MEMMAP_PTR) and their lengths. Does not write to them and
 * does not start anything. A buffer of length 0 is not recorded (NULL allowed then). A length below 0 or a NULL buffer with a
 * length is a loud failure. */
void pc_pad_init(void *buf0, s32 len0, void *buf1, s32 len1);
/* StartPAD: from now on every vertical blank refreshes the buffers, and the buffers are refreshed once right away [A]. Before InitPAD it is a
 * loud failure. StopPAD: no more refreshes; the buffers keep what they hold [A]. */
void pc_pad_start(void);
void pc_pad_stop(void);
/* ChangeClearPAD(mode): 0 or 1 recorded and without effect [A]; the buffers are refreshed at every vblank, so the game cannot tell. Another value is a loud failure (the game passes 0). */
void pc_pad_set_clear_mode(s32 mode);
s32 pc_pad_clear_mode(void);

/* ---- the clock's side ---- */

/* Called at every vertical blank by clock.c. While started: if a source is installed the mask is taken from it, then port 1 gets
 * encode(mask) followed by zeros up to its length, port 2 gets 0xFF followed by zeros [M for the first four bytes of port 2; A beyond]. Never
 * writes past a recorded length: a buffer shorter than 4 gets the first bytes of its pattern. */
void pc_pad_vblank(void);
/* Refreshes the pad buffers immediately with the current mask while started, without advancing the clock or vblank counter
 * (used by the opt-in --pad-phase-trace replay option before Pads_update when Redux already sees a scripted edge). */
void pc_pad_refresh_now(void);

/* ---- the host's side ---- */

/* Returns the mask of port 1; the SDL input and the tests call these. A source, when set, is asked at every vblank and overrides set_mask. */
typedef u16 (*PcPadSource)(void);
void pc_pad_set_mask(u16 mask);
u16 pc_pad_mask(void);
PcPadSource pc_pad_set_source(PcPadSource source);    /* returns the previous one; NULL removes it */

/* Power-on: no buffers, not started, mask 0, no source, clear mode 0. */
void pc_pad_reset(void);

#endif /* PC_PAD_H */
