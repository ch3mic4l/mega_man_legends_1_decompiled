/* PS1 RAM image, scratchpad, and the address translation of docs/PLAN.md 2.7 (decision D10).
 * The rules are in docs/pc-port.md, "Address translation". */
#include "finalizer.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef __APPLE__
/* The Mach-O arena object (src/pc/runtime/arena_macho.s; the generated syms.s includes the same provider when linked) defines
 * ps1ram, g_scratch, the guard page and g_arena/g_arena_end with .zerofill sections: the data-symbol assembly places its
 * symbols at offsets from _ps1ram/_g_scratch, which the assembler only resolves relative to a base defined in the same file.
 * runtime.h declares both arrays. */
#else
/* Both live in the arena (arena.ld): ps1ram first. PC_NOBITS_SECTION (ps1ptr.h) makes the section NOBITS from the compiler on, so
 * the 2 MiB do not enter the object file or the executable. 4096-aligned so the arena starts on a page. */
u8 ps1ram[PS1_RAM_SIZE] __attribute__((PC_NOBITS_SECTION("ps1ram"), aligned(4096)));

u8 g_scratch[PS1_SCRATCH_SIZE] __attribute__((aligned(64)));
#endif

static Ps1FatalHook fatal_hook;

Ps1FatalHook ps1_set_fatal_hook(Ps1FatalHook hook) {
    Ps1FatalHook old = fatal_hook;
    fatal_hook = hook;
    return old;
}

Ps1FatalHook ps1_fatal_hook(void) {
    return fatal_hook;
}

void ps1_fatal(const char *fmt, ...) {
    char msg[320];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    if (fatal_hook != NULL) {
        fatal_hook(msg);   /* a test's way out: nothing is printed */
    }
    pc_runtime_signal_finalize();   /* abort() runs no atexit function: the WAV's sizes (finalizer.h) */
    fprintf(stderr, "ps1: %s\n", msg);
    fflush(stderr);
    abort();
}

void *ps1_to_host(u32 addr) {
    if (addr == 0) {
        return NULL;
    }
    /* KSEG0 (cached) and KSEG1 (uncached) are two views of the same RAM, each with the RAM mirrored four times through its first 8 MB
     * (PS1_RAM_MIRROR_SIZE, psx-spx). Past 8 MB is fatal. KUSEG is not accepted: see pc-port.md. */
    if (addr - PS1_KSEG0_BASE < PS1_RAM_MIRROR_SIZE) {
        return ps1ram + (addr & PS1_RAM_MASK);
    }
    if (addr - PS1_KSEG1_BASE < PS1_RAM_MIRROR_SIZE) {
        return ps1ram + (addr & PS1_RAM_MASK);
    }
    if (addr - PS1_SCRATCH_BASE < PS1_SCRATCH_SIZE) {
        return g_scratch + (addr - PS1_SCRATCH_BASE);
    }
    ps1_fatal("ps1_to_host: address 0x%08x is not in PS1 RAM (KSEG0/KSEG1, 8 MB with the mirrors) or the scratchpad", addr);
}

/* PS1_P_LOW: an address the original follows without a null test. 0 and the rest of the KUSEG RAM mirror (below PS1_RAM_SIZE: a cursor
 * of 0 stepped by an entry, address 4) are the bottom of the image, as on the PS1; any other address translates as PS1_P does. */
void *ps1_to_host_low(u32 addr) {
    return addr < PS1_RAM_SIZE ? (void *)(ps1ram + addr) : ps1_to_host(addr);
}

u32 ps1_from_host_low(const void *p) {
    return p == (const void *)ps1ram ? 0 : ps1_from_host(p);
}

u32 ps1_from_host(const void *p) {
    uintptr_t a = (uintptr_t)p;

    if (a == 0) {
        return 0;
    }
    /* an unsigned difference below the size: inside (a pointer below the object wraps to a huge value) */
    if (a - (uintptr_t)ps1ram < PS1_RAM_SIZE) {
        return PS1_KSEG0_BASE + (u32)(a - (uintptr_t)ps1ram);
    }
    if (a - (uintptr_t)g_scratch < PS1_SCRATCH_SIZE) {
        return PS1_SCRATCH_BASE + (u32)(a - (uintptr_t)g_scratch);
    }
    /* %#llx, not %p: the same `0x...` text on every C library (MinGW's %p prints no 0x; docs/pc-windows.md) */
    ps1_fatal("ps1_from_host: host pointer %#llx is not inside ps1ram or g_scratch", (unsigned long long)a);
}

u32 ps1_arena_off(const void *p) {
    uintptr_t off = (uintptr_t)p - (uintptr_t)g_arena;

    if (off >= (uintptr_t)(g_arena_end - g_arena) || off >= PS1_ARENA_LIMIT) {
        ps1_fatal("ps1_arena_off: host pointer %p is not inside the arena [%p, %p)", p, (const void *)g_arena,
                  (const void *)g_arena_end);
    }
    return (u32)off;
}
