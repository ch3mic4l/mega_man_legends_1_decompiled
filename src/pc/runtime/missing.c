/* What a stub of the closure does (docs/pc-port.md, "Closure"). The return addresses come from glibc's backtrace() (the unwind
 * tables are in every x86-64 object by default; no frame pointer needed) and are named through the R4 table (best effort: the native
 * code has no sizes, pc_r4_host_name says which function lies nearest below). The thread comes from the kernel HLE. */
#include "finalizer.h"
#include "kernel.h"
#include "missing.h"
#include "pc_hooks.h"
#include "psyq/libapi.h"
#include "r4.h"
#include "runtime.h"

#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BACKTRACE_DEPTH 12

/* the bounds of the section `pc_missing` (GNU ld defines __start/__stop for a section whose name is a C identifier; Mach-O ld defines
 * section$start$SEG$SECT / section$end$SEG$SECT). */
#if defined(__APPLE__)
extern const char pc_missing_start[] __asm__("section$start$__TEXT$__pc_missing");
extern const char pc_missing_end[] __asm__("section$end$__TEXT$__pc_missing");
#elif !defined(_WIN32) /* PE ld defines no section bounds; retain all Windows frames. */
extern const char __start_pc_missing[], __stop_pc_missing[];
#endif

typedef enum { MODE_UNSET, MODE_ABORT, MODE_LOG } Mode;

static Mode mode;

static Mode current_mode(void) {
    const char *env;

    if (mode != MODE_UNSET) {
        return mode;
    }
    env = getenv("MML_PC_MISSING");
    if (env == NULL || env[0] == 0 || strcmp(env, "abort") == 0) {
        mode = MODE_ABORT;
    } else if (strcmp(env, "log") == 0) {
        mode = MODE_LOG;
    } else {
        ps1_fatal("MML_PC_MISSING=%s: the values are abort (the default) and log", env);
    }
    return mode;
}

static void describe_func(const PcMissing *m) {
    fprintf(stderr, "pc_missing_func: %s (0x%08X, %u bytes asm)\n", m->name, m->addr, m->size);
}

static PC_MISSING_SECTION __attribute__((noinline)) void where(void) {
    void *frames[BACKTRACE_DEPTH];
    int n = backtrace(frames, BACKTRACE_DEPTH), i;
    u32 thread = pc_kernel_current_thread();

    fprintf(stderr, "  thread: 0x%08X%s\n", thread, thread == TH_HANDLE(0) ? " (the scheduler/main thread)" : "");
    /* the frames that lie in the section `pc_missing` (this function, pc_missing_*, a stub that was called and not tail-called) are skipped:
     * the first one named is the game function that entered the stub */
    for (i = 0; i < n; i++) {
        u32 off = 0;
        const char *name;

#if defined(__APPLE__)
        if ((const char *)frames[i] >= pc_missing_start && (const char *)frames[i] < pc_missing_end) {
            continue;
        }
#elif !defined(_WIN32)
        if ((const char *)frames[i] >= __start_pc_missing && (const char *)frames[i] < __stop_pc_missing) {
            continue;
        }
#endif
        name = pc_r4_host_name(frames[i], &off);
        if (name != NULL) {
            fprintf(stderr, "  from: %s+0x%x (nearest game function below %p)\n", name, off, frames[i]);
        } else {
#ifdef _WIN32
            char native_name[1024];
            if (pc_win_backtrace_name(frames[i], native_name, sizeof(native_name))) {
                fprintf(stderr, "  from: %s (%p)\n", native_name, frames[i]);
                continue;
            }
#endif
            fprintf(stderr, "  from: %p\n", frames[i]);
        }
    }
}

PC_MISSING_SECTION unsigned long pc_missing_func(u32 index) {
    static unsigned char *seen;
    const PcMissing *m;

    if (index >= pc_missing_func_count) {
        ps1_fatal("pc_missing_func: stub index %u is out of range (%u stubs)", index, pc_missing_func_count);
    }
    m = &pc_missing_funcs[index];
    if (current_mode() == MODE_LOG) {
        if (seen == NULL) {
            seen = calloc(pc_missing_func_count, 1);
            if (seen == NULL) {
                ps1_fatal("pc_missing_func: out of memory");
            }
        }
        if (!seen[index]) {
            seen[index] = 1;
            describe_func(m);
        }
        return 0;
    }
    pc_runtime_finalize();        /* abort() runs no atexit function: what the program owes (a card's last write-back, its notices) comes first */
    describe_func(m);
    where();
    fflush(stderr);
    abort();
}

PC_MISSING_SECTION unsigned long pc_missing_lib(u32 index) {
    if (index >= pc_missing_lib_count) {
        ps1_fatal("pc_missing_lib: stub index %u is out of range (%u stubs)", index, pc_missing_lib_count);
    }
    current_mode();      /* a bad MML_PC_MISSING is reported here too */
    pc_runtime_finalize();
    fprintf(stderr, "pc_missing_lib: %s (0x%08X, a Psy-Q library function with no HLE)\n", pc_missing_libs[index].name,
            pc_missing_libs[index].addr);
    where();
    fflush(stderr);
    abort();
}

PC_MISSING_SECTION void pc_missing_stop(const char *name, const char *why) {
    static const char prefix[] = "func_";
    const char *hex = strstr(name, prefix);
    u32 addr = hex != NULL ? (u32)strtoul(hex + strlen(prefix), NULL, 16) : 0;   /* the address after "func_" */

    if (ps1_fatal_hook() != NULL) {
        ps1_fatal("pc_missing_func: %s (0x%08X, %s)", name, addr, why);   /* a test catches the stop */
    }
    current_mode();      /* a bad MML_PC_MISSING is reported here too */
    pc_runtime_finalize();
    fprintf(stderr, "pc_missing_func: %s (0x%08X, %s)\n", name, addr, why);
    where();
    fflush(stderr);
    abort();
}

/* A PS1 symbol that is a tail of another function, entered from a stale copy of st0e's calls: a stop (pc_hooks.h). Here and not in hooks.c:
 * a test program that links hooks.o without the closure's stubs must not pull this file in. */
PC_MISSING_SECTION void pc_hook_stale_tail(const char *sym) {
    pc_missing_stop(sym, "tail entered from a stale st0e copy");
}

/* The stop of a PS1_ENTRY_ALIAS(..., STOP) line: builds "<unit>:<name>" from the C file's path (the unit is the folder the file is in)
 * and stops as above. */
PC_MISSING_SECTION void pc_hook_stale_tail_entry(const char *file, const char *name) {
    char sym[160];
    const char *end = strrchr(file, '/');
    const char *unit = end;

    if (end == NULL) {
        snprintf(sym, sizeof(sym), "%s", name);          /* no folder in the path: the name alone */
    } else {
        while (unit > file && unit[-1] != '/') {
            unit--;
        }
        snprintf(sym, sizeof(sym), "%.*s:%s", (int)(end - unit), unit, name);
    }
    pc_hook_stale_tail(sym);
}
