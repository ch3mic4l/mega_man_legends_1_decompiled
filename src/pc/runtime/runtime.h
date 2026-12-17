#ifndef PC_RUNTIME_H
#define PC_RUNTIME_H

#include "common.h"
#include "memmap.h"

/* The native port's runtime state and its fatal-error path (docs/pc-port.md). Game code never includes this: it
 * goes through include/ps1ptr.h (PS1_P, PS1_A, PRIM_BUF) and include/memmap.h (MEMMAP_PTR). */

/* The PS1 RAM image: PS1_RAM_SIZE bytes at a host-chosen address (the linker places it, first in the arena; not a
 * fixed mapping). KSEG0 address 0x80000000 + n is ps1ram[n]. On Mach-O ps1ram.c declares it extern: arena_macho.S or
 * the generated syms.s defines it (and g_scratch) in its .zerofill sections. */
extern u8 ps1ram[PS1_RAM_SIZE];

/* The scratchpad: PS1_SCRATCH_SIZE bytes, PS1 address PS1_SCRATCH_BASE + n is g_scratch[n]. */
extern u8 g_scratch[PS1_SCRATCH_SIZE];

/* End of the arena (arena.ld / the Mach-O provider defines it, with g_arena in include/ps1ptr.h). */
extern u8 g_arena_end[];

/* The most the arena may hold: an ordering-table link is 24 bits. arena.ld and tools/pc/macho_arena.py check the same number. */
#define PS1_ARENA_LIMIT 0x1000000

/* Prints "ps1: <message>" to stderr and aborts, in every build type (no assert, no NDEBUG). With a hook installed the
 * hook gets the message instead of stderr and must not return (a test longjmps out of it); if it does, the message
 * is printed and the program aborts. */
void ps1_fatal(const char *fmt, ...) __attribute__((noreturn, format(printf, 1, 2)));

typedef void (*Ps1FatalHook)(const char *message);

/* Installs a hook that receives the formatted message (without the "ps1: " prefix); NULL removes it. Returns the
 * previous one. For tests of the error paths. */
Ps1FatalHook ps1_set_fatal_hook(Ps1FatalHook hook);

/* The hook installed now (NULL: none). A stop that prints its own report (missing.c) hands it to the hook instead when a test has one. */
Ps1FatalHook ps1_fatal_hook(void);

#endif /* PC_RUNTIME_H */
