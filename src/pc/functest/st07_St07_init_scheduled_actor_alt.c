/* DATA-OK: synthetic record bytes and table addresses, no game data.
 * The st07 scheduled-actor inits St07_init_scheduled_actor_alt and St07_init_scheduled_actor (asm, same
 * shape): F9C4(r, 0), 22A8(r, 0, 0), words +0x158 = 0x02000200 and +0x15C =
 * 0x42100200; then the signed byte D_800C1B62 (read after both calls) == 6
 * picks the table pair stored into two overlay words (80103EDC: St07_vertex_track_10_11_trigger_cursor /
 * St07_vertex_track_12_13_trigger_cursor = &St07_vertex_tracks_10_13_selector_6_triggers twice, else &St07_vertex_track_10_11_default_triggers / &St07_vertex_track_12_13_default_triggers; 80103460:
 * St07_vertex_track_0F_10_trigger_cursor / St07_vertex_track_11_12_trigger_cursor = &St07_vertex_track_0F_10_selector_6_triggers / &St07_vertex_track_11_12_selector_6_triggers, else &St07_vertex_track_0F_10_default_triggers /
 * &St07_vertex_track_11_12_default_triggers); f08 += 1 (byte) and the handler (Stg_step_scheduled_actor_alt
 * or Stg_step_scheduled_actor) last, with the record and both words checked. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st07__St07_init_scheduled_actor_alt(StgRec *);
void st07__St07_init_scheduled_actor(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
#define O_B62 0x000C1B62u /* D_800C1B62 (s8) */
typedef struct {
    int tail;
    u32 w0, w1;               /* ps1ram offsets of the two overlay words */
    u32 six0, six1, oth0, oth1; /* PS1 addresses stored when D_800C1B62 is / is not 6 */
} Case;
static const Case cases_tab[] = {
    {FTG_ST07_SCHEDALT, 0x108C38u, 0x108C3Cu, (PS1_KSEG0_BASE | 0x106B7Cu), (PS1_KSEG0_BASE | 0x106B7Cu), (PS1_KSEG0_BASE | 0x106B0Cu), (PS1_KSEG0_BASE | 0x106B20u)},
    {FTG_ST07_SCHED, 0x108C20u, 0x108C24u, (PS1_KSEG0_BASE | 0x10687Cu), (PS1_KSEG0_BASE | 0x1068ACu), (PS1_KSEG0_BASE | 0x10682Cu), (PS1_KSEG0_BASE | 0x106844u)},
};
static u8 expected[WIN];
static const Case *cur;
static unsigned phase, f08v;
static u8 stage;
static u32 ew0, ew1;
static u32 get32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(get32(cur->w0) == ew0 && get32(cur->w1) == ew1);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4);
        expected[8] = ps1ram[REC + 8] = 0xa7;
        expected[0x15d] = ps1ram[REC + 0x15d] = 0x31;
    } else if (phase == 1) {
        FT_CHECK(kind == FTG_22A8);
        /* f08 and the stage byte are read after this call */
        expected[8] = ps1ram[REC + 8] = (u8)f08v;
        ps1ram[O_B62] = stage;
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15c, 0x42100200);
        expected[8] = (u8)(f08v + 1);
        ew0 = (s8)stage == 6 ? cur->six0 : cur->oth0;
        ew1 = (s8)stage == 6 ? cur->six1 : cur->oth1;
    } else {
        FT_CHECK(kind == cur->tail && phase == 2);
    }
    phase++;
    return 0;
}
static void exercise(const Case *k, void (*run)(StgRec *), u8 st, unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed);
    memcpy(ps1ram + REC, expected, WIN);
    ew0 = 0x11223344u ^ seed; ew1 = 0x55667788u ^ seed;
    put32(ps1ram + k->w0, ew0); put32(ps1ram + k->w1, ew1);
    ps1ram[O_B62] = (u8)(st ^ 0x40);
    cur = k; phase = 0; f08v = f08; stage = st;
    run((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 3 && memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(get32(k->w0) == ew0 && get32(k->w1) == ew1 && ps1ram[O_B62] == st);
}
void functest_st07_St07_init_scheduled_actor_alt(void) {
    static const u8 stages[] = {0, 5, 6, 7, 0x86, 0xff};
    u8 saved[WIN], savedw[2][4][4], savedb;
    FtGenHook *oldhook = ft_gen_hook;
    unsigned n, s, v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    for (n = 0; n < 2; n++) {
        memcpy(savedw[n][0], ps1ram + cases_tab[n].w0, 4);
        memcpy(savedw[n][1], ps1ram + cases_tab[n].w1, 4);
    }
    savedb = ps1ram[O_B62];
    ft_gen_hook = call;
    for (s = 0; s < 6; s++) for (v = 0; v < 256; v += 51) {
        exercise(&cases_tab[0], st07__St07_init_scheduled_actor_alt, stages[s], v, s * 13 + v); cases++;
        exercise(&cases_tab[1], st07__St07_init_scheduled_actor, stages[s], v, 97 + s * 13 + v); cases++;
    }
    FT_CHECK(cases == 72);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
    for (n = 0; n < 2; n++) {
        memcpy(ps1ram + cases_tab[n].w0, savedw[n][0], 4);
        memcpy(ps1ram + cases_tab[n].w1, savedw[n][1], 4);
    }
    ps1ram[O_B62] = savedb;
}
