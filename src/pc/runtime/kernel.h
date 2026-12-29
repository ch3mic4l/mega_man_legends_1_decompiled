#ifndef PC_KERNEL_H
#define PC_KERNEL_H

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"

#include <stddef.h>

/* The kernel HLE's state that the tests and the future entry point see (src/pc/psyq/libkernel.c; docs/pc-port/kernel-and-events.md, "Kernel and
 * events"). Game code goes through include/psyq/libapi.h only. */

/* handles (psx-spx): a thread is TH_HANDLE(its TCB index) (include/psyq/libapi.h; the main thread is index 0), an event EVENT_BASE +
 * its table index */
#define PC_KERNEL_EVENT_BASE 0xF1000000u

/* The game's TCB table has this many entries: the main thread and 3 more (the disc's SYSTEM.CNF names 4 TCBs). The game's own slot
 * set-up loop does not tell the count: Thread_init_slots writes SR at TCB base + 0xC0 * k + 0x94 for k = 1..4, so the main thread's SR is
 * left alone and the last write lands one TCB past the table (what the real kernel keeps there is not known; nothing reads it back).
 * The HLE block reserves that TCB-sized slot, so the write stays inside the block and touches no other state. */
#define PC_KERNEL_THREADS 4
#define PC_KERNEL_TCB_SIZE 0xC0
#define PC_KERNEL_TCB_RESERVED 1

/* events open at once: the game keeps at most 9 (the exception event and the memory card's 8) [A: the real kernel's table size is
 * not known here; a full table is a loud failure] */
#define PC_KERNEL_EVENTS 32

/* The process control block, 0x10 bytes at PS1_KERNEL_BLOCK; the word at KUSEG 0x108 points to it. Only word 0 is read by the game
 * (the exception callback copies the TCB it names). */
typedef struct {
    u32 current_tcb;     /* +0x00: the PS1 address of the running thread's TCB */
    u32 reserved[3];
} PcPcb;

/* A thread control block, 0xC0 bytes; the word at KUSEG 0x110 points to the table (TCB i at base + 0xC0 * i). The offsets the game's
 * own code uses are measured; the other names follow psx-spx's order [A] and are not read by anything. */
typedef struct {
    u32 status;          /* +0x00: 0x4000 in use, 0x1000 free [A] */
    u32 w04;
    u32 reg[32];         /* +0x08: r0..r31; the game reads gp (+0x78) of the current thread */
    u32 epc;             /* +0x88: read by the exception callback */
    u32 w8c;
    u32 w90;
    u32 sr;              /* +0x94: the game's slot set-up writes 0x40000404 here (before it opens the threads); OpenTh/CloseTh leave it */
    u32 cause;           /* +0x98: read by the exception callback */
    u32 pad[9];
} PcTcb;

PS1_LAYOUT(PcPcb, 0x10);
PS1_LAYOUT(PcTcb, PC_KERNEL_TCB_SIZE);
/* the block at PS1_KERNEL_BLOCK: the PCB, the TCB table, the reserved slot after it */
#define PC_KERNEL_BLOCK_SIZE (0x10 + (PC_KERNEL_THREADS + PC_KERNEL_TCB_RESERVED) * PC_KERNEL_TCB_SIZE)
STATIC_ASSERT(offsetof(PcTcb, reg[28]) == 0x78 && offsetof(PcTcb, epc) == 0x88 && offsetof(PcTcb, sr) == 0x94 &&
              offsetof(PcTcb, cause) == 0x98, layout_PcTcb_fields);

#define PC_TCB_IN_USE 0x4000u
#define PC_TCB_FREE 0x1000u

/* Sets the kernel up (the entry point calls it once, before any game code runs; a test calls it to start from nothing): the kernel
 * block in ps1ram, PC_KERNEL_BLOCK_SIZE bytes (zeroed, then the words at KUSEG 0x108 and 0x110, the PCB, the main thread's TCB in use and current), no
 * threads but the main one, no events, no critical section. Closes every thread of an earlier run (it must be called from the main
 * thread). Not done by a constructor: nothing depends on it before the entry point runs. */
void pc_kernel_init(void);

/* The TCB of thread index `i` (0..PC_KERNEL_THREADS - 1) in ps1ram, and its PS1 address. */
PcTcb *pc_kernel_tcb(u32 i);
u32 pc_kernel_tcb_addr(u32 i);

/* The handle of the running thread. */
u32 pc_kernel_current_thread(void);

/* Includes suspended threads, until CloseTh removes them. */
int pc_kernel_has_entry(void (*entry)(void));

/* Critical sections nest by a counter (they exclude nothing: the PC has no asynchronous interrupts, so game code is never preempted).
 * The depth is 0 when balanced; a test asserts it. An Exit without an Enter makes it negative (not a failure: it is the net that
 * matters, as a switch can sit between the two halves). */
s32 pc_kernel_critical_depth(void);

/* The routine behind UnDeliverEvent (include/psyq/libapi.h) for the memory-card HLE's internal resets of the hardware-class events,
 * which the original makes without going through the B vector (docs/pc-card.md, "T3: operation model and HLE"): every ready flag-mode
 * event of that class and spec becomes busy again. */
void pc_kernel_undeliver_internal(u32 desc, u32 spec);

/* The BIOS random generator, A(2Fh) `rand` and A(30h) `srand` (src/pc/psyq/libkernel.c; docs/pc-port/bios-random-generator.md, "BIOS random generator"). The game's
 * `rand` is psyq_rand (include/psyq/libc.h); the game calls no srand (a survey of main and the 44 overlays), so psyq_srand is for the
 * tests and a later caller. The state is one 32-bit value: x = x * 0x41C64E6D + 0x3039, the result is (x >> 16) & 0x7FFF. Its start
 * value is PC_RAND_SEED_INITIAL. The state is native, not in ps1ram: no game code reads it (the BIOS keeps it in the kernel area, which the RAM
 * comparison excludes), and pc_kernel_init leaves it alone (a program start does not reseed the BIOS either). */
#define PC_RAND_SEED_INITIAL 0x00AFB97Fu
int psyq_rand(void);
u32 pc_rand_state(void);
void psyq_srand(u32 seed);
/* How many times psyq_rand has been called since the program started (the Jev state line's `rand_calls`; redux/jev_probe.lua counts the entries of
 * main's `rand` wrapper the same way). Wraps at 2^32; srand does not reset it. */
u32 psyq_rand_calls(void);

#endif /* PC_KERNEL_H */
