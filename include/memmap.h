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

/* the 2 MB of main RAM and its three mirrors (KUSEG is the physical address, KSEG0 the cached and KSEG1 the uncached
 * view; the native port's ps1_to_host takes KSEG0 and KSEG1, see docs/pc-port.md) */
#define PS1_RAM_SIZE 0x200000
#define PS1_RAM_MASK (PS1_RAM_SIZE - 1)
#define PS1_KUSEG_BASE 0x00000000
#define PS1_KSEG0_BASE 0x80000000
#define PS1_KSEG1_BASE 0xA0000000

/* the 1 KB data cache used as scratchpad RAM; the game also uses offsets above 0x400 (up to 0x1D80), so the native
 * port backs PS1_SCRATCH_SIZE bytes */
#define PS1_SCRATCH_BASE 0x1F800000
#define PS1_SCRATCH_SIZE 0x2000
#define SCRATCHPAD(off) (PS1_SCRATCH_BASE + (off))

/* The BIOS kernel's variables the game reads through KUSEG (`lw rX, 0x108($zero)`, so offsets into ps1ram, not KSEG0 addresses): the
 * word at 0x108 points to the process control block (word 0 of it: the current thread's TCB), the word at 0x110 to the table of thread
 * control blocks (the game steps through it 0xC0 bytes at a time). The native port keeps its own copy of the block at
 * PS1_KERNEL_BLOCK (docs/pc-port.md, "Kernel and events"): the PCB, then the TCB table. */
#define PS1_KVAR_PCB 0x108
#define PS1_KVAR_TCB 0x110
#define PS1_KERNEL_BLOCK 0x80000800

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
