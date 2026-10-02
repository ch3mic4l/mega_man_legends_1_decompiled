#ifndef MEMMAP_H
#define MEMMAP_H

/* Fixed addresses of the PS1 memory map. Every entry is an integer constant, never a pointer: a pointer-typed
 * value changes how cc1 orders the operands of an address add. Code that has to dereference one converts it
 * at the point of use with MEMMAP_PTR, so the native port can redefine that one macro to translate the
 * address instead of casting it. */

#ifdef VERSION_PC
#include "ps1ptr.h"
/* the native port translates: ps1_to_host covers both the RAM image and the scratchpad range (docs/PLAN.md 2.7) */
#define MEMMAP_PTR(addr) ps1_to_host((u32)(addr))
#else
#define MEMMAP_PTR(addr) ((void *)(addr))
#endif

/* the 1 KB data cache used as scratchpad RAM */
#define SCRATCHPAD(off) (0x1F800000 + (off))

/* LOGO.EXE's streaming buffers (src/logo/main.c) */

/* two banks of 0x25800 bytes (a 320x240 16bpp frame each), loaded in 20 strips of 0x1E00 */
#define LOGO_FRAME_BUF 0x80140000
/* two run-length buffers of 0x10000 bytes (bitstream for DecDCTvlc, input of DecDCTin), alternating */
#define LOGO_MDEC_BUF 0x80120000
/* four banks of 0x8000 bytes: the sectors of one frame are gathered here */
#define LOGO_STRIP_BUF 0x80100000
/* one CD sector (2048 bytes) is read here: a 32-byte header, then 2016 bytes of data */
#define LOGO_SECTOR_BUF 0x800F0000

#endif /* MEMMAP_H */
