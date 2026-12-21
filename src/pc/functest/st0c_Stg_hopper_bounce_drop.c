/* DATA-OK: synthetic actor images and callee results. m7-d16sweep5 r1: st0c Stg_hopper_bounce_drop (the same handler as st10 Stg_hopper_bounce_drop; this test is a copy of st10_Stg_hopper_bounce_drop.c), the path through
 * its D16 site. ASM (state 4 with mask 0x20000000 of the word +0x35C set): turn f56 by Bearing_turn_quadrant(&pos, +0x364,
 * f56, 0) (r & 0xFFFF0000: (r + 0x800) & 0xFFF, else r), store the halfword +0xA = 0 (state and f0B: since m7-mainname33 r1
 * the named pair macro STG_SET_BYTE_PAIR, one halfword store on the PS1, two byte stores on the PC), then the case 0 entry: fAC 4, f44 -0x100, f46 0x300, f0B 0, f110 7, state++, +0x350 and
 * +0x34C 0, sub flags (| 0x20) & 0xFFB3, f44 0x100, f46 -0x300, f4E 0x80, Sound_queue_command_at(0xA2, &pos); cases 1/2:
 * Actor_move_by_heading(rec, f44, f46, 0), f46 += f4E, Contact_move_actor(rec); hit mask 0xF00 turns f56 by 0x800; mask 0x1000
 * (sub flag 0x40 clear) sets 0x40 and, with 0x80 set and +0x37C < 3, +0x37C++ and Stage_pickup_drop_row(rec, &pos, 1), then
 * 0x80; then sound 0xDA, f44 0x60, f46 -0x200, state++. Always f15E = 0x190C. The test plans every call with the
 * whole record image (+0..+0x37F) at that call and the final image, so the state the store clears (0, then ++)
 * is checked against the 4 the record held. Negative controls: models where the state is not cleared (state 5 or
 * 6 at the end) or where the store also clears +0x8/+0x9 (a word store) must each differ from the C's image.
 * f0B: the case 0 entry stores 0 there again before any read or call, so the store's own f0B byte is not observable
 * on this path (the macro's f0B store is checked only as the final f0B 0). The record window is saved and put back. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st0c__Stg_hopper_bounce_drop(StgRec *);

#define HB_REC 0x140000u
#define HB_WIN 0x380u
#define HB_TURN 1
#define HB_SOUND 2
#define HB_MOVE 3
#define HB_PROBE 4
#define HB_FX 5

static u8 hb_want[HB_WIN];
static struct { int kind; s32 a, b, c; u8 img[HB_WIN]; } hb_ev[8];
static unsigned hb_planned, hb_seen;
static s32 hb_turn, hb_probe;

static u16 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }

static void hb_plan(int kind, s32 a, s32 b, s32 c) {
    unsigned n = hb_planned++;
    FT_CHECK(n < 8);
    if (n >= 8) return;
    hb_ev[n].kind = kind; hb_ev[n].a = a; hb_ev[n].b = b; hb_ev[n].c = c;
    memcpy(hb_ev[n].img, hb_want, HB_WIN);
}
static void hb_see(int kind, s32 a, s32 b, s32 c) {
    unsigned n = hb_seen++;
    FT_CHECK(n < hb_planned);
    if (n >= hb_planned) return;
    FT_CHECK(kind == hb_ev[n].kind && a == hb_ev[n].a && b == hb_ev[n].b && c == hb_ev[n].c);
    FT_CHECK(memcmp(ps1ram + HB_REC, hb_ev[n].img, HB_WIN) == 0);
}
static s32 hb_rel(const void *p) { return (s32)((const u8 *)p - (ps1ram + HB_REC)); }
static s32 hb_turn_hook(void *pos, u8 *sub, s16 angle, s32 flag) {
    hb_see(HB_TURN, hb_rel(pos), hb_rel(sub), (s32)angle * 4 + flag);
    return hb_turn;
}
static void hb_sound_hook(s16 id, void *pos) { hb_see(HB_SOUND, id, hb_rel(pos), 0); }
static void hb_move_hook(u8 *rec, s32 a, s32 b, s32 c) { hb_see(HB_MOVE, hb_rel(rec), a, b * 16 + c); }
static s32 hb_probe_hook(u8 *rec) { hb_see(HB_PROBE, hb_rel(rec), 0, 0); return hb_probe; }
static void hb_fx_hook(void *rec, void *pos, s32 arg) { hb_see(HB_FX, hb_rel(rec), hb_rel(pos), arg); }

static void hb_model(void) {
    s16 f56 = (s16)g16(hb_want, 0x56);
    u16 flags;
    hb_plan(HB_TURN, 0x14, 0x364, (s32)f56 * 4);
    f56 = (hb_turn & 0xFFFF0000) ? (s16)((hb_turn + 0x800) & 0xFFF) : (s16)hb_turn;
    p16(hb_want, 0x56, (u16)f56);
    hb_want[0xA] = 0; hb_want[0xB] = 0;            /* the macro */
    hb_want[0xAC] = 4; hb_want[0xB] = 0; hb_want[0x110] = 7; hb_want[0xA]++;
    p16(hb_want, 0x350, 0); p16(hb_want, 0x34C, 0);
    flags = (u16)((g16(hb_want, 0x348) | 0x20) & 0xFFB3); p16(hb_want, 0x348, flags);
    p16(hb_want, 0x44, 0x100); p16(hb_want, 0x46, (u16)-0x300); p16(hb_want, 0x4E, 0x80);
    hb_plan(HB_SOUND, 0xA2, 0x14, 0);
    hb_plan(HB_MOVE, 0, 0x100, -0x300 * 16);
    p16(hb_want, 0x46, (u16)(-0x300 + 0x80));
    hb_plan(HB_PROBE, 0, 0, 0);
    if (hb_probe != 0) {
        if (hb_probe & 0xF00) {
            p16(hb_want, 0x56, (u16)((g16(hb_want, 0x56) + 0x800) & 0xFFF));
        }
        if (hb_probe & 0x1000) {
            flags = g16(hb_want, 0x348);
            if (!(flags & 0x40)) {
                flags |= 0x40; p16(hb_want, 0x348, flags);
                if ((flags & 0x80) && (s16)g16(hb_want, 0x37C) < 3) {
                    p16(hb_want, 0x37C, (u16)(g16(hb_want, 0x37C) + 1));
                    hb_plan(HB_FX, 0, 0x14, 1);
                }
                p16(hb_want, 0x348, (u16)(flags | 0x80));
            }
            hb_plan(HB_SOUND, 0xDA, 0x14, 0);
            p16(hb_want, 0x44, 0x60); p16(hb_want, 0x46, (u16)-0x200); hb_want[0xA]++;
        }
    }
    p16(hb_want, 0x15E, 0x190C);
}

void functest_st0c_Stg_hopper_bounce_drop(void) {
    static const s32 turns[] = {0, 0x7FF, 0x800, 0xFFF, 0x1000, 0x10000, -1, 0x12340567};
    static const s32 probes[] = {0, 1, 0x100, 0xF00, 0x1000, 0x1100, 0x1F00, -1};
    static const u16 flagset[] = {0, 0x80, 0x40, 0xC0, 0xFFFF, 0x0C};
    static const s16 f34s[] = {0, 2, 3, -1, 0x7FFF};
    u8 saved[HB_WIN], alt[HB_WIN];
    FtBearingTurn *o1 = ft_hook_Bearing_turn_quadrant; FtSound *o2 = ft_hook_Sound_queue_command_at; FtMove *o3 = ft_hook_Actor_move_by_heading;
    FtProbeRec *o4 = ft_hook_Contact_move_actor; FtFx47228 *o5 = ft_hook_Stage_pickup_drop_row;
    unsigned t, p, f, k, i, seed = 0, state_ctl = 0, word_ctl = 0;

    memcpy(saved, ps1ram + HB_REC, HB_WIN);
    ft_hook_Bearing_turn_quadrant = hb_turn_hook; ft_hook_Sound_queue_command_at = hb_sound_hook; ft_hook_Actor_move_by_heading = hb_move_hook;
    ft_hook_Contact_move_actor = hb_probe_hook; ft_hook_Stage_pickup_drop_row = hb_fx_hook;
    for (t = 0; t < sizeof turns / sizeof turns[0]; t++)
    for (p = 0; p < sizeof probes / sizeof probes[0]; p++)
    for (f = 0; f < sizeof flagset / sizeof flagset[0]; f++)
    for (k = 0; k < sizeof f34s / sizeof f34s[0]; k++) {
        u8 *rec = ps1ram + HB_REC;
        u32 w35C;
        seed++;
        for (i = 0; i < HB_WIN; i++) {
            rec[i] = (u8)(i * 37 + seed * 11 + 1) | 1; /* every byte non-zero: a stray clear shows */
        }
        rec[0xA] = 4; /* PS1-layout: the state byte */
        w35C = 0x20000000u | (seed * 0x01010101u);
        memcpy(rec + 0x35C, &w35C, 4); /* PS1-layout: the word +0x35C */
        p16(rec, 0x348, flagset[f]);
        p16(rec, 0x37C, (u16)f34s[k]);
        hb_turn = turns[t]; hb_probe = probes[p];
        memcpy(hb_want, rec, HB_WIN);
        hb_planned = hb_seen = 0;
        hb_model();
        st0c__Stg_hopper_bounce_drop((StgRec *)rec);
        FT_CHECK(hb_seen == hb_planned);
        FT_CHECK(memcmp(rec, hb_want, HB_WIN) == 0);
        /* negative controls */
        memcpy(alt, hb_want, HB_WIN);
        alt[0xA] = (u8)(hb_want[0xA] + 4);          /* the state never cleared: 4 + the increments */
        FT_CHECK(memcmp(rec, alt, HB_WIN) != 0); state_ctl++;
        memcpy(alt, hb_want, HB_WIN);
        alt[0x8] = 0; alt[0x9] = 0;                  /* a word store over +0x8..+0xB */
        FT_CHECK(memcmp(rec, alt, HB_WIN) != 0); word_ctl++;
    }
    FT_CHECK(state_ctl > 0 && word_ctl > 0);
    ft_hook_Bearing_turn_quadrant = o1; ft_hook_Sound_queue_command_at = o2; ft_hook_Actor_move_by_heading = o3; ft_hook_Contact_move_actor = o4; ft_hook_Stage_pickup_drop_row = o5;
    memcpy(ps1ram + HB_REC, saved, HB_WIN);
}
