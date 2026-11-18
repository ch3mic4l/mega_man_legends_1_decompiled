/*
 * The call map (m7-callmap1): gcc's function-entry hooks for the call-map build of pc_game only
 * (`tools/pc/configure_pc.py --callmap`, build/pc-callmap; main's game objects compiled with -finstrument-functions).
 * This file is never part of the normal or the sanitizer build: configure_pc.py leaves src/pc/callmap/ out of every
 * source list and adds it to pc_game's link in the call-map tree alone.
 *
 * Per entered function (its code address in this program) it counts the calls, keeps the pass of the frame loop of the
 * first and the last call, the game context at the first call (Game_stage, the title-controller entry D_800C1B61[0],
 * Game_work's state and sub byte, Scene_work's active byte) and up to CM_SITES distinct call sites (the return address
 * into the caller) with their counts. At exit it writes one TSV to $PC_CALLMAP_DIR/<press file name>.callmap.tsv (no
 * table without the variable). Addresses stay raw: tools/pc/callmap.py names them from the program's symbol table.
 * Only the thread that first enters a hooked function is recorded (the game's; a call on another thread is counted
 * apart). The hooks themselves are not instrumented: this file is built without -finstrument-functions.
 */
#include "common.h"
#include "hooks.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern s8 Game_stage;           /* main's data symbol, placed in ps1ram by syms.ld */
extern s8 D_800C1B61[];         /* the title-controller entry point, [0] */
extern u8 D_800C1B10[];         /* Game_work: byte 0 the state, byte 1 the sub-state */
extern u8 D_800C4C48[];         /* Scene_work, byte 0 is the active scene flag */

#define CM_SLOTS 16384          /* open addressing; main has about 2,000 functions */
#define CM_SITES 16

typedef struct {
    uintptr_t fn;
    uint64_t count;
    u32 first_pass, last_pass;
    s32 stage, area, gmode, step, scene;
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

static void cm_write(void) __attribute__((no_instrument_function));
static void cm_write(void) {
    const char *dir = getenv("PC_CALLMAP_DIR");
    char path[1024];
    FILE *f;
    u32 i, k;

    if (dir == NULL || *dir == '\0') {
        return;
    }
    snprintf(path, sizeof(path), "%s/%s.callmap.tsv", dir, cm_leg[0] != '\0' ? cm_leg : "run");
    f = fopen(path, "w");
    if (f == NULL) {
        fprintf(stderr, "pc_game: callmap: cannot write %s\n", path);
        return;
    }
    fprintf(f, "# callmap 1 leg=%s functions=%u table_full=%u other_thread=%llu passes=%u\n", cm_leg[0] != '\0' ? cm_leg : "run",
            (unsigned)cm_used, (unsigned)cm_full, (unsigned long long)cm_other_thread, (unsigned)pc_hooks_frames_completed());
    fprintf(f, "fn\tcount\tfirst_pass\tlast_pass\tstage\tarea\tgmode\tstep\tscene\tsite_over\tsites\n");
    for (i = 0; i < CM_SLOTS; i++) {
        const CmEntry *e = &cm_table[i];

        if (e->fn == 0) {
            continue;
        }
        fprintf(f, "%lx\t%llu\t%u\t%u\t%d\t%d\t%d\t%d\t%d\t%llu\t", (unsigned long)e->fn, (unsigned long long)e->count,
                (unsigned)e->first_pass, (unsigned)e->last_pass, (int)e->stage, (int)e->area, (int)e->gmode, (int)e->step,
                (int)e->scene, (unsigned long long)e->site_over);
        for (k = 0; k < e->nsites; k++) {
            fprintf(f, "%s%lx:%llu", k ? "," : "", (unsigned long)e->site[k], (unsigned long long)e->site_count[k]);
        }
        fputc('\n', f);
    }
    fclose(f);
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
}

void __cyg_profile_func_enter(void *this_fn, void *call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_enter(void *this_fn, void *call_site) {
    uintptr_t fn = (uintptr_t)this_fn, site = (uintptr_t)call_site;
    u32 h, n, k;
    u32 pass;
    CmEntry *e;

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
    pass = pc_hooks_frames_completed() + 1;
    if (e->fn == 0) {
        e->fn = fn;
        e->first_pass = pass;
        e->stage = Game_stage;
        e->area = (u8)D_800C1B61[0];
        e->gmode = D_800C1B10[0];
        e->step = D_800C1B10[1];
        e->scene = D_800C4C48[0];
        cm_used++;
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
    (void)this_fn;
    (void)call_site;
}
