/* Coroutines (src/pc/runtime/coro.h; docs/pc-port.md, "Kernel and events"). The file has three parts: the bookkeeping (the records, the
 * stacks, the atexit walk), the sanitizer annotations, and the one ucontext backend section, which is the only place that knows the
 * mechanism: a fiber backend for Windows replaces that section (pc_be_prepare, pc_be_swap, the main context) and nothing above it. */
#include "coro.h"

#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

#if defined(__SANITIZE_ADDRESS__)
#define PC_CORO_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define PC_CORO_ASAN 1
#endif
#endif

#ifdef PC_CORO_ASAN
#include <sanitizer/asan_interface.h>
#include <sanitizer/common_interface_defs.h>
#endif

struct PcCoro {
    PcCoro *prev, *next;       /* every live coroutine but the main one, for the atexit walk */
    int is_main;
    void (*entry)(void);
    u8 *map;                   /* the mapping: the guard page, then the stack */
    size_t map_size;
    u8 *stack;                 /* the usable part */
    size_t stack_size;
    ucontext_t uc;             /* backend */
    void *fake;                /* ASan: the fake stack saved while this coroutine is suspended */
    const void *bottom;        /* ASan: this coroutine's stack bounds (the main one's are learnt at its first switch away) */
    size_t size;
};

static PcCoro main_coro = {.is_main = 1};
static PcCoro *current = &main_coro;
static PcCoro *live;            /* the list head */
static PcCoro *switching_from;  /* set around a swap: the coroutine that called pc_coro_switch */
static int atexit_registered;

/* ---- sanitizer annotations: no-ops without ASan ---- */

#ifdef PC_CORO_ASAN
/* An abandoned or reused stack may carry poison from frames that never returned: the region is made clean when it is handed out and
 * when it goes away (the shadow of an unmapped range would otherwise poison whatever is mapped there next). Measured: with ucontext
 * ASan's own swapcontext interceptor already clears the target stack's shadow at every switch, so the abandon-and-reuse test is silent
 * with or without this; it stays because a backend without that interceptor (fibers, a hand-written switch) needs it. */
static void san_clean(const void *p, size_t n) {
    __asan_unpoison_memory_region(p, n);
}

static void san_start(PcCoro *from, const PcCoro *to) {
    __sanitizer_start_switch_fiber(&from->fake, to->bottom, to->size);
}

/* Retires the fake stack (detect_stack_use_after_return) of a suspended coroutine that will never run again. ASan allocates one per
 * stack that ever ran a function with address-taken locals, and only start_switch_fiber(NULL, ...) called by the dying fiber frees it
 * ("when leaving a fiber definitely, NULL must be passed", sanitizer/common_interface_defs.h). A coroutine abandoned mid-function
 * cannot make that call itself and must not be resumed (its frames would run), so the survivor does the protocol on its behalf: a
 * switch to the doomed coroutine's sanitizer context (its saved fake stack, its stack bounds) that never leaves the survivor's stack,
 * the terminal switch away from it (NULL: the fake stack is destroyed) and the switch back. The survivor's own bounds are what the
 * first finish reports. */
static void san_retire(PcCoro *c) {
    void *survivor_fake;
    const void *bottom;
    size_t size;

    if (c->fake == NULL) {
        return;
    }
    __sanitizer_start_switch_fiber(&survivor_fake, c->bottom, c->size);
    __sanitizer_finish_switch_fiber(c->fake, &bottom, &size);
    __sanitizer_start_switch_fiber(NULL, bottom, size);
    __sanitizer_finish_switch_fiber(survivor_fake, NULL, NULL);
    c->fake = NULL;
}

/* The first entry of a coroutine passes no saved fake stack. What comes back is the bounds of the stack just left: that is how the
 * main coroutine's get known. */
static void san_finish(void *fake) {
    const void *bottom;
    size_t size;

    __sanitizer_finish_switch_fiber(fake, &bottom, &size);
    if (switching_from != NULL && switching_from->is_main && switching_from->bottom == NULL) {
        switching_from->bottom = bottom;
        switching_from->size = size;
    }
}
#else
static void san_clean(const void *p, size_t n) {
    (void)p;
    (void)n;
}

static void san_start(PcCoro *from, const PcCoro *to) {
    (void)from;
    (void)to;
}

static void san_retire(PcCoro *c) {
    (void)c;
}

static void san_finish(void *fake) {
    (void)fake;
}
#endif

/* ---- ucontext backend ---- */

static void pc_be_trampoline(void) {
    PcCoro *self = current;

    san_finish(NULL);
    self->entry();
    ps1_fatal("coroutine: the entry function returned (a kernel thread never returns)");
}

/* makes `c` startable: its first pc_be_swap into it runs pc_be_trampoline on its own stack */
static void pc_be_prepare(PcCoro *c) {
    getcontext(&c->uc);
    c->uc.uc_stack.ss_sp = c->stack;
    c->uc.uc_stack.ss_size = c->stack_size;
    c->uc.uc_link = NULL;
    makecontext(&c->uc, pc_be_trampoline, 0);
}

static void pc_be_swap(PcCoro *from, PcCoro *to) {
    swapcontext(&from->uc, &to->uc);
}

/* ---- bookkeeping ---- */

static void free_stack(PcCoro *c) {
    san_retire(c);
    san_clean(c->stack, c->stack_size);
    munmap(c->map, c->map_size);
}

static void unlink_coro(PcCoro *c) {
    if (c->prev != NULL) {
        c->prev->next = c->next;
    } else {
        live = c->next;
    }
    if (c->next != NULL) {
        c->next->prev = c->prev;
    }
}

/* a coroutine the game never closed (the program ends with its threads alive): free it, so a leak report means something. The one
 * the walk is running on (exit() called from inside a coroutine) stays. */
void pc_coro_release_all(void) {
    PcCoro *c = live;

    while (c != NULL) {
        PcCoro *next = c->next;

        if (c != current) {
            unlink_coro(c);
            free_stack(c);
            free(c);
        }
        c = next;
    }
}

PcCoro *pc_coro_main(void) {
    return &main_coro;
}

PcCoro *pc_coro_current(void) {
    return current;
}

PcCoro *pc_coro_new(void (*entry)(void), size_t stack) {
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    PcCoro *c;
    u8 *map;

    if (entry == NULL) {
        ps1_fatal("pc_coro_new: no entry function");
    }
    if (stack == 0) {
        stack = PC_CORO_STACK_SIZE;
    }
    stack = (stack + page - 1) / page * page;
    map = mmap(NULL, stack + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
    if (map == MAP_FAILED) {
        ps1_fatal("pc_coro_new: cannot map a %zu-byte stack", stack);
    }
    if (mprotect(map, page, PROT_NONE) != 0) {
        munmap(map, stack + page);
        ps1_fatal("pc_coro_new: cannot protect the guard page");
    }
    c = calloc(1, sizeof(*c));
    if (c == NULL) {
        munmap(map, stack + page);
        ps1_fatal("pc_coro_new: out of memory");
    }
    c->entry = entry;
    c->map = map;
    c->map_size = stack + page;
    c->stack = map + page;
    c->stack_size = stack;
    c->bottom = c->stack;
    c->size = stack;
    san_clean(c->stack, stack);
    pc_be_prepare(c);
    c->next = live;
    if (live != NULL) {
        live->prev = c;
    }
    live = c;
    if (!atexit_registered) {
        atexit_registered = 1;
        atexit(pc_coro_release_all);
    }
    return c;
}

void pc_coro_switch(PcCoro *from, PcCoro *to) {
    if (from != current) {
        ps1_fatal("pc_coro_switch: the coroutine to suspend is not the running one");
    }
    if (to == from) {
        return;
    }
    current = to;
    switching_from = from;
    san_start(from, to);
    pc_be_swap(from, to);
    san_finish(from->fake);     /* resumed: `current` is `from` again (whoever switched back set it) */
    switching_from = NULL;
}

void pc_coro_destroy(PcCoro *c) {
    if (c == &main_coro) {
        ps1_fatal("pc_coro_destroy: the main coroutine cannot be destroyed");
    }
    if (c == current) {
        ps1_fatal("pc_coro_destroy: the running coroutine cannot be destroyed");
    }
    unlink_coro(c);
    free_stack(c);
    free(c);
}

const u8 *pc_coro_stack_low(const PcCoro *c) {
    return c->stack;
}
