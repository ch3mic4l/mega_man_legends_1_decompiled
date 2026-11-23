/*
 * The call map (m7-callmap1): gcc's function-entry hooks for the call-map build of pc_game only
 * (`tools/pc/configure_pc.py --callmap`, build/pc-callmap; main's game objects compiled with -finstrument-functions).
 * This file is never part of the normal or the sanitizer build: configure_pc.py leaves src/pc/callmap/ out of every
 * source list and adds it to pc_game's link in the call-map tree alone.
 *
 * Per entered function (its code address in this program) it counts the calls, keeps the pass of the frame loop of the
 * first and the last call, the game context at the first call (Game_stage, the title-controller entry D_800C1B61[0],
 * Game_work's state and sub byte, Scene_work's active byte and its mode byte 1, which Scene_start_transition stores) and up to
 * CM_SITES distinct call sites (the return address into the caller) with their counts. The first call also keeps its own
 * ancestry (m7-callmap1fix): its call site and the CM_DEPTH - 1 frames below it on a shadow stack of hooked frames, one
 * stack per coroutine (pc_coro_current), so the caller chain of that one call never mixes in another invocation's callers.
 * A frame the hooks never saw (runtime or overlay code) leaves a gap the merge reports as unknown. At exit it writes one TSV to $PC_CALLMAP_DIR/<press file name>.callmap.tsv (no
 * table without the variable). Addresses stay raw: tools/pc/callmap.py names them from the program's symbol table.
 * Only the thread that first enters a hooked function is recorded (the game's; a call on another thread is counted
 * apart). The hooks themselves are not instrumented: this file is built without -finstrument-functions.
 */
#include "common.h"
#include "coro.h"
#include "hooks.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern s8 Game_stage;           /* main's data symbol, placed in ps1ram by syms.ld */
extern s8 D_800C1B61[];         /* the title-controller entry point, [0] */
extern u8 D_800C1B10[];         /* Game_work: byte 0 the state, byte 1 the sub-state */
extern u8 D_800C4C48[];         /* Scene_work: byte 0 the active scene flag, byte 1 the scene mode */

#define CM_SLOTS 16384          /* open addressing; main has about 2,000 functions */
#define CM_SITES 16
#define CM_DEPTH 8              /* first-call ancestry: the call site and 7 frames below it */
#define CM_STACKS 64            /* shadow stacks, one per coroutine */
#define CM_SHADOW 512           /* hooked frames kept per stack (deeper ones are counted, not kept) */

typedef struct {
    uintptr_t fn;
    uint64_t count;
    u32 first_pass, last_pass;
    s32 stage, area, gmode, step, scene, smode;
    u32 nanc;                            /* anc_site[0] is the first call's site; anc_fn/anc_site[k > 0] the frames below */
    uintptr_t anc_fn[CM_DEPTH], anc_site[CM_DEPTH];
    u32 nsites;
    uint64_t site_over;                  /* calls from sites past the first CM_SITES */
    uintptr_t site[CM_SITES];
    uint64_t site_count[CM_SITES];
} CmEntry;

static CmEntry cm_table[CM_SLOTS];
static u32 cm_used, cm_full;
static uint64_t cm_other_thread;
static pthread_t cm_thread;
static int cm_thread_set;
static char cm_leg[256];

typedef struct {
    const PcCoro *owner;
    u32 depth;                           /* may exceed CM_SHADOW: only the first CM_SHADOW frames are kept */
    uintptr_t fn[CM_SHADOW], site[CM_SHADOW];
} CmStack;

static CmStack cm_stacks[CM_STACKS];
static u32 cm_nstacks, cm_stacks_peak;
static uint64_t cm_no_stack, cm_unwind_miss, cm_stacks_freed;

/* m7-callmap1fix2: the coroutine runtime's free hook. A coroutine destroyed mid-frame (the game closes a running thread before it
 * switches out) leaves hooked frames on its stack; the slot goes with the coroutine, so a new coroutine at the same address starts
 * empty and the pool holds the live coroutines only. The last slot moves into the freed one (the slots' order means nothing). */
static void cm_coro_freed(const PcCoro *c) __attribute__((no_instrument_function));
static void cm_coro_freed(const PcCoro *c) {
    u32 i;

    for (i = 0; i < cm_nstacks; i++) {
        if (cm_stacks[i].owner == c) {
            cm_nstacks--;
            if (i != cm_nstacks) {
                cm_stacks[i] = cm_stacks[cm_nstacks];
            }
            cm_stacks[cm_nstacks].owner = NULL;
            cm_stacks[cm_nstacks].depth = 0;
            cm_stacks_freed++;
            return;
        }
    }
}

/* the shadow stack of the running coroutine, or NULL when every slot is taken */
static CmStack *cm_stack(void) __attribute__((no_instrument_function));
static CmStack *cm_stack(void) {
    const PcCoro *self = pc_coro_current();
    u32 i;

    for (i = 0; i < cm_nstacks; i++) {
        if (cm_stacks[i].owner == self) {
            return &cm_stacks[i];
        }
    }
    if (cm_nstacks == CM_STACKS) {
        cm_no_stack++;
        return NULL;
    }
    cm_stacks[cm_nstacks].owner = self;
    cm_stacks[cm_nstacks].depth = 0;
    cm_nstacks++;
    if (cm_nstacks > cm_stacks_peak) {
        cm_stacks_peak = cm_nstacks;
    }
    return &cm_stacks[cm_nstacks - 1];
}

static void cm_write(void) __attribute__((no_instrument_function));
static void cm_write(void) {
    const char *dir = getenv("PC_CALLMAP_DIR");
    char path[1024];
    FILE *f;
    u32 i, k;
    int bad;

    if (dir == NULL || *dir == '\0') {
        return;
    }
    snprintf(path, sizeof(path), "%s/%s.callmap.tsv", dir, cm_leg[0] != '\0' ? cm_leg : "run");
    f = fopen(path, "w");
    if (f == NULL) {
        fprintf(stderr, "pc_game: callmap: cannot write %s\n", path);
        return;
    }
    /* stacks: the most shadow stacks live at once; stacks_freed: those released with their coroutine (m7-callmap1fix2) */
    fprintf(f, "# callmap 2 leg=%s functions=%u table_full=%u other_thread=%llu passes=%u stacks=%u no_stack=%llu unwind_miss=%llu"
            " stacks_freed=%llu\n",
            cm_leg[0] != '\0' ? cm_leg : "run", (unsigned)cm_used, (unsigned)cm_full, (unsigned long long)cm_other_thread,
            (unsigned)pc_hooks_frames_completed(), (unsigned)cm_stacks_peak, (unsigned long long)cm_no_stack,
            (unsigned long long)cm_unwind_miss, (unsigned long long)cm_stacks_freed);
    fprintf(f, "fn\tcount\tfirst_pass\tlast_pass\tstage\tarea\tgmode\tstep\tscene\tsmode\tsite_over\tsites\tancestry\n");
    for (i = 0; i < CM_SLOTS; i++) {
        const CmEntry *e = &cm_table[i];

        if (e->fn == 0) {
            continue;
        }
        fprintf(f, "%lx\t%llu\t%u\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%llu\t", (unsigned long)e->fn, (unsigned long long)e->count,
                (unsigned)e->first_pass, (unsigned)e->last_pass, (int)e->stage, (int)e->area, (int)e->gmode, (int)e->step,
                (int)e->scene, (int)e->smode, (unsigned long long)e->site_over);
        for (k = 0; k < e->nsites; k++) {
            fprintf(f, "%s%lx:%llu", k ? "," : "", (unsigned long)e->site[k], (unsigned long long)e->site_count[k]);
        }
        /* ancestry: the first call's site, then fn:site of each frame below it, innermost first */
        fputc('\t', f);
        for (k = 0; k < e->nanc; k++) {
            if (k == 0) {
                fprintf(f, "%lx", (unsigned long)e->anc_site[0]);
            } else {
                fprintf(f, ",%lx:%lx", (unsigned long)e->anc_fn[k], (unsigned long)e->anc_site[k]);
            }
        }
        fputc('\n', f);
    }
    /* a failed write (a full disk, an I/O error) leaves no table: the merge then names the leg as missing, never a short table */
    bad = ferror(f);
    if (fclose(f) != 0 || bad) {
        fprintf(stderr, "pc_game: callmap: write of %s failed; table removed\n", path);
        remove(path);
    }
}

/* the leg's name: the --press-file argument's base name without `.press` (release_check.py names it after the milestone id) */
static void cm_init(int argc, char **argv) __attribute__((constructor, no_instrument_function));
static void cm_init(int argc, char **argv) {
    int i;

    for (i = 1; i + 1 < argc; i++) {
        if (strcmp(argv[i], "--press-file") == 0) {
            const char *base = strrchr(argv[i + 1], '/');
            size_t len;

            if (base != NULL) {
                base++;
            } else {
                base = argv[i + 1];
            }
            snprintf(cm_leg, sizeof(cm_leg), "%s", base);
            len = strlen(cm_leg);
            if (len > 6 && strcmp(cm_leg + len - 6, ".press") == 0) {
                cm_leg[len - 6] = '\0';
            }
        }
    }
    atexit(cm_write);
    pc_coro_set_free_hook(cm_coro_freed);
}

void __cyg_profile_func_enter(void *this_fn, void *call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_enter(void *this_fn, void *call_site) {
    uintptr_t fn = (uintptr_t)this_fn, site = (uintptr_t)call_site;
    u32 h, n, k;
    u32 pass;
    CmEntry *e;
    CmStack *st;

    if (!cm_thread_set) {
        cm_thread = pthread_self();
        cm_thread_set = 1;
    } else if (!pthread_equal(cm_thread, pthread_self())) {
        cm_other_thread++;
        return;
    }
    h = (u32)((fn >> 2) * 2654435761u) & (CM_SLOTS - 1);
    for (n = 0; n < CM_SLOTS; n++, h = (h + 1) & (CM_SLOTS - 1)) {
        if (cm_table[h].fn == fn || cm_table[h].fn == 0) {
            break;
        }
    }
    if (n == CM_SLOTS) {
        cm_full++;
        return;
    }
    e = &cm_table[h];
    st = cm_stack();
    pass = pc_hooks_frames_completed() + 1;
    if (e->fn == 0) {
        e->fn = fn;
        e->first_pass = pass;
        e->stage = Game_stage;
        e->area = (u8)D_800C1B61[0];
        e->gmode = D_800C1B10[0];
        e->step = D_800C1B10[1];
        e->scene = D_800C4C48[0];
        e->smode = D_800C4C48[1];
        e->anc_site[0] = site;
        e->nanc = 1;
        if (st != NULL) {
            u32 top = st->depth < CM_SHADOW ? st->depth : CM_SHADOW;

            /* a frame past CM_SHADOW was not kept: the chain stops at the gap (the merge reports it unknown) */
            if (st->depth <= CM_SHADOW) {
                for (k = 1; k < CM_DEPTH && k <= top; k++) {
                    e->anc_fn[k] = st->fn[top - k];
                    e->anc_site[k] = st->site[top - k];
                    e->nanc++;
                }
            }
        }
        cm_used++;
    }
    if (st != NULL) {
        if (st->depth < CM_SHADOW) {
            st->fn[st->depth] = fn;
            st->site[st->depth] = site;
        }
        st->depth++;
    }
    e->count++;
    e->last_pass = pass;
    for (k = 0; k < e->nsites; k++) {
        if (e->site[k] == site) {
            e->site_count[k]++;
            return;
        }
    }
    if (e->nsites < CM_SITES) {
        e->site[e->nsites] = site;
        e->site_count[e->nsites] = 1;
        e->nsites++;
    } else {
        e->site_over++;
    }
}

void __cyg_profile_func_exit(void *this_fn, void *call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_exit(void *this_fn, void *call_site) {
    uintptr_t fn = (uintptr_t)this_fn;
    CmStack *st;
    u32 k;

    (void)call_site;
    if (!cm_thread_set || !pthread_equal(cm_thread, pthread_self())) {
        return;
    }
    st = cm_stack();
    if (st == NULL || st->depth == 0) {
        return;
    }
    if (st->depth > CM_SHADOW) {        /* a frame not kept: trust the nesting */
        st->depth--;
        return;
    }
    /* the matching frame, normally the top; a frame left without its exit (a longjmp, a coroutine that never resumed) is dropped */
    for (k = st->depth; k > 0 && st->depth - k < CM_DEPTH; k--) {
        if (st->fn[k - 1] == fn) {
            st->depth = k - 1;
            return;
        }
    }
    cm_unwind_miss++;
}
