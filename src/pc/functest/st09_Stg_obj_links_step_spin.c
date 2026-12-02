/* DATA-OK: synthetic actor images, handler addresses and handler effects. m7-d16sweep5fix r1: st09 Stg_obj_links_step_spin,
 * the path through its D16 site (the halfword +0xA = 0 over state and f0B, now STG_SET_BYTE_PAIR).
 * ASM: group flags +0x328 & 2 calls Stg_obj_links_check_hit (seeded clear here, so that same-unit call is skipped); f364 =
 * (f364 - 0x80 - byte +0x32A) & 0xFFF; calls the f09 handler of St09_linked_actor_modes (synthetic entries through pc_r4_install);
 * then reads flags and f09 again: flags & 1 sets f09 (6 -> 8, 7 -> 9, else 2), the site, flags &= 0xFFFE; fA (+0x332)
 * counts down when non-zero; flags & 0x800 (never set here) runs the timed effect. The handler checks the whole record
 * image (+0..+0x37F) at its call, then writes new flags and a new f09, so the reads after the call are tested.
 * state and f0B are seeded non-zero and nothing after the site writes them, so both bytes of the store are checked in
 * the final image. Negative controls where the site ran: models with the state byte kept, with f0B kept (a state-only
 * store), or with +0x8 also cleared (a word store) must each differ (each counted); runs with flags bit 0 clear keep
 * both bytes. The record window and the table entries are saved and put back. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>

void st09__Stg_obj_links_step_spin(StgRec *);
extern u32 St09_linked_actor_modes[];

#define SP_REC 0x140000u
#define SP_WIN 0x380u
#define SP_NTAB 13

static u8 sp_at_call[SP_WIN];
static u16 sp_new_flags;
static u8 sp_new_f09;
static unsigned sp_calls, sp_handler;

static u16 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }

static void sp_handle(StgRec *r, unsigned which) {
    u8 *rec = (u8 *)r;
    sp_calls++;
    FT_CHECK(rec == ps1ram + SP_REC);
    FT_CHECK(which == sp_handler);
    FT_CHECK(memcmp(rec, sp_at_call, SP_WIN) == 0);
    p16(rec, 0x328, sp_new_flags); /* PS1-layout: group flags */
    rec[0x9] = sp_new_f09;         /* PS1-layout: f09 */
}
static void sp_h0(StgRec *r) { sp_handle(r, 0); }
static void sp_h1(StgRec *r) { sp_handle(r, 1); }
static void sp_h2(StgRec *r) { sp_handle(r, 2); }
static void sp_h3(StgRec *r) { sp_handle(r, 3); }
static void sp_h4(StgRec *r) { sp_handle(r, 4); }
static const Ps1FnEntry sp_entries[] = {
    {0x1000u, (void (*)(void))sp_h0}, {0x1004u, (void (*)(void))sp_h1}, {0x1008u, (void (*)(void))sp_h2},
    {0x100Cu, (void (*)(void))sp_h3}, {0x1010u, (void (*)(void))sp_h4},
};
static const char *const sp_names[] = {"d16fix_h0", "d16fix_h1", "d16fix_h2", "d16fix_h3", "d16fix_h4"};
static const Ps1FnTable sp_table = {sp_entries, sp_names, 5, NULL, 0};

void functest_st09_Stg_obj_links_step_spin(void) {
    static const u8 f09s[] = {0, 2, 6, 7, 9};          /* the selected entries (handler i at index f09s[i]) */
    static const u8 post_f09s[] = {6, 7, 2, 0, 0xC};    /* f09 the handler leaves */
    static const u16 init_flags[] = {0x0001, 0x0000, 0x0011, 0xF7FD}; /* bit 1 and 0x800 clear */
    static const u16 post_flags[] = {0x0000, 0x0001, 0x0021, 0x0010, 0xF7FF, 0xF7FE}; /* 0x800 clear */
    static const s16 fas[] = {0, 1, -0x8000};
    static const s16 f364s[] = {0, 0x7F, 0x0FFF, -1};
    u8 saved[SP_WIN], want[SP_WIN], alt[SP_WIN];
    u32 saved_tab[SP_NTAB];
    unsigned h, pf, fl, pfl, a, s, i, seed = 0, sites = 0, kept = 0, st_ctl = 0, b_ctl = 0, w_ctl = 0;

    memcpy(saved, ps1ram + SP_REC, SP_WIN);
    memcpy(saved_tab, St09_linked_actor_modes, sizeof saved_tab);
    for (h = 0; h < 5; h++) St09_linked_actor_modes[f09s[h]] = sp_entries[h].addr;
    pc_r4_install(&sp_table);
    for (h = 0; h < 5; h++)
    for (pf = 0; pf < 5; pf++)
    for (fl = 0; fl < 4; fl++)
    for (pfl = 0; pfl < 6; pfl++)
    for (a = 0; a < 3; a++)
    for (s = 0; s < 4; s++) {
        u8 *rec = ps1ram + SP_REC;
        u16 flags;
        s16 fa;
        seed++;
        for (i = 0; i < SP_WIN; i++) rec[i] = (u8)(i * 29 + seed * 13 + 1) | 1; /* every byte non-zero */
        rec[0x9] = f09s[h];                  /* PS1-layout: f09 */
        p16(rec, 0x328, init_flags[fl]);     /* PS1-layout: group flags */
        p16(rec, 0x332, (u16)fas[a]);        /* PS1-layout: group fA */
        p16(rec, 0x364, (u16)f364s[s]);      /* PS1-layout: f364 */
        memcpy(want, rec, SP_WIN);
        p16(want, 0x364, (u16)(s16)((g16(want, 0x364) - 0x80 - want[0x32A]) & 0xFFF));
        memcpy(sp_at_call, want, SP_WIN);
        sp_handler = h; sp_new_flags = post_flags[pfl]; sp_new_f09 = post_f09s[pf]; sp_calls = 0;
        p16(want, 0x328, sp_new_flags); want[0x9] = sp_new_f09;
        flags = g16(want, 0x328);
        if (flags & 1) {
            want[0x9] = want[0x9] == 6 ? 8 : want[0x9] == 7 ? 9 : 2;
            want[0xA] = 0; want[0xB] = 0; /* the site */
            p16(want, 0x328, (u16)(flags & 0xFFFE));
        }
        fa = (s16)g16(want, 0x332);
        if (fa != 0) p16(want, 0x332, (u16)(fa - 1));
        st09__Stg_obj_links_step_spin((StgRec *)rec);
        FT_CHECK(sp_calls == 1);
        FT_CHECK(memcmp(rec, want, SP_WIN) == 0);
        if (flags & 1) {
            sites++;
            memcpy(alt, want, SP_WIN); alt[0xA] = sp_at_call[0xA]; /* the state byte kept (seeded non-zero) */
            FT_CHECK(memcmp(rec, alt, SP_WIN) != 0); st_ctl++;
            memcpy(alt, want, SP_WIN); alt[0xB] = sp_at_call[0xB]; /* f0B kept: a state-only store */
            FT_CHECK(memcmp(rec, alt, SP_WIN) != 0); b_ctl++;
            memcpy(alt, want, SP_WIN); alt[0x8] = 0; /* a word store over +0x8..+0xB (f09 is rewritten anyway) */
            FT_CHECK(memcmp(rec, alt, SP_WIN) != 0); w_ctl++;
        } else {
            FT_CHECK(rec[0xA] != 0 && rec[0xB] != 0); kept++; /* PS1-layout: state, f0B */
        }
    }
    FT_CHECK(sites > 0 && kept > 0 && st_ctl == sites && b_ctl == sites && w_ctl == sites);
    pc_r4_install(NULL);
    memcpy(St09_linked_actor_modes, saved_tab, sizeof saved_tab);
    memcpy(ps1ram + SP_REC, saved, SP_WIN);
}
