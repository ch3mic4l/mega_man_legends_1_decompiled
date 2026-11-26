/* DATA-OK: synthetic cursor words, counters, entries and low-RAM bytes; no game data.
 * The vertex-script steppers (st07, st15, st18, st1b, st1e copies of one family) read the duration halfword at +2 of each
 * cursor every frame, and a cursor is 0 until its schedule first matches. The PS1 then reads address 2 (low RAM: 0 on Redux,
 * bytes 03 00 00 00 80 0c 5a 27 there; 0 on the PC, which never writes the bottom of its image), so nothing steps and
 * nothing is called. Each copy must take that path without stopping (m7-lowcur1, m7-stagefix2): RAM unchanged, no call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <string.h>

void st07__St07_step_vertex_scripts_0F_12(StgRec *);
void st07__St07_step_vertex_scripts_10_13(StgRec *);
void st15__St15_step_vertex_scripts_0F_12(StgRec *);
void st15__St15_step_vertex_scripts_10_13(StgRec *);
void st18__Stg_step_slot5_vertex_scripts(StgRec *);
void st18__Stg_step_slot6_vertex_scripts(StgRec *);
void st1b__Stg_step_slot5_vertex_scripts(void *);
void st1b__Stg_step_slot6_vertex_scripts(StgRec *);
void st1e__Stg_step_slot5_vertex_scripts(StgRec *);
void st1e__Stg_step_slot6_vertex_scripts(StgRec *);

#define REC 0x140000u
#define ENTRY 0x180000u
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static unsigned calls;

static long long no_call(int kind, long long a, long long b, long long c, long long d) {
    (void)kind; (void)a; (void)b; (void)c; (void)d;
    calls++;
    return 0;
}

static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }

/* one copy: GLOBAL is its first cursor word; the layout is cursor +0, counter halfword +4, second cursor +8, counter +12 */
static void run(unsigned which, u32 global) {
    static const u8 redux_low[8] = {0x03, 0x00, 0x00, 0x00, 0x80, 0x0c, 0x5a, 0x27};
    static const u16 counter[] = {0, 1, 0x7fff, 0xffff};
    unsigned low, mode, c, i;

    for (low = 0; low < 2; low++) for (mode = 0; mode < 3; mode++) for (c = 0; c < 4; c++) {
        for (i = 0; i < sizeof expected; i++) {
            expected[i] = (u8)(i * 37 + 11 + which);
        }
        if (low) {
            memcpy(expected, redux_low, sizeof redux_low);
        } else {
            memset(expected, 0, 8);
        }
        /* mode 0: both cursors 0; mode 1/2: one cursor 0, the other at an entry whose duration is 0 (also no step) */
        put16(expected + ENTRY + 2, 0);
        put32(expected + global, mode == 2 ? PS1_KSEG0_BASE + ENTRY : 0);
        put16(expected + global + 4, counter[c]);
        put32(expected + global + 8, mode == 1 ? PS1_KSEG0_BASE + ENTRY : 0);
        put16(expected + global + 12, (u16)(counter[c] ^ 0x5a5a));
        memcpy(ps1ram, expected, sizeof expected);
        calls = 0;
        switch (which) {
        case 0: st07__St07_step_vertex_scripts_0F_12((StgRec *)(ps1ram + REC)); break;
        case 1: st07__St07_step_vertex_scripts_10_13((StgRec *)(ps1ram + REC)); break;
        case 2: st15__St15_step_vertex_scripts_0F_12((StgRec *)(ps1ram + REC)); break;
        case 3: st15__St15_step_vertex_scripts_10_13((StgRec *)(ps1ram + REC)); break;
        case 4: st18__Stg_step_slot5_vertex_scripts((StgRec *)(ps1ram + REC)); break;
        case 5: st18__Stg_step_slot6_vertex_scripts((StgRec *)(ps1ram + REC)); break;
        case 6: st1b__Stg_step_slot5_vertex_scripts(ps1ram + REC); break;
        case 7: st1b__Stg_step_slot6_vertex_scripts((StgRec *)(ps1ram + REC)); break;
        case 8: st1e__Stg_step_slot5_vertex_scripts((StgRec *)(ps1ram + REC)); break;
        default: st1e__Stg_step_slot6_vertex_scripts((StgRec *)(ps1ram + REC)); break;
        }
        FT_CHECK(calls == 0);
        FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
    }
}

void functest_stepper_low_cursor(void) {
    /* the first cursor word of each copy's two pairs (PS1 address & 0x1FFFFF) */
    static const u32 global[10] = {0x108C10, 0x108C28, 0x1084F4, 0x10850C, 0x1078B4, 0x1078CC, 0x113E94, 0x113EAC, 0x1098E8, 0x109900};
    FtAnimHook *oldhook = ft_hook_anim;
    unsigned which;

    memcpy(saved, ps1ram, sizeof saved);
    ft_hook_anim = no_call;
    for (which = 0; which < 10; which++) {
        run(which, global[which]);
    }
    ft_hook_anim = oldhook;
    memcpy(ps1ram, saved, sizeof saved);
}
