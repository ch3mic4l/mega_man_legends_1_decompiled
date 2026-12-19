/* DATA-OK: synthetic records only. m7-d16sweep6 r1: the state/f0B halfword clears (STG_SET_BYTE_PAIR) of three st09
 * kind-actor steps in text_801059D4.c, each on the path that clears and returns:
 * - St09_step_chase_player_hop_at_drop, state 1: Hud_life_gauge_blink_once; f56 += Bearing_step_yaw(&pos, &player pos, f56, 0x20) (mod 0x1000);
 *   Actor_move_by_heading(rec, 0x80, 0, 0); mask = Contact_move_actor(rec); pos.y = Record_height_probe(rec), the word +0x20 = pos.y << 16;
 *   the halfword +0x38C = 0; when pos.y - pos2.y >= 0x21: f09 = 6, state = f0B = 0, pos = pos2, fix = fix2, return.
 * - Stg_kind_actor_wander, state 1: sub f6--, at < 0 f6 = 0x19 and f44 = 0x30; f56 += f66; Actor_move_by_heading(rec, f44, 0, 0);
 *   f44 += f4C; hit = Contact_move_actor; pos.y = Record_height_probe, fix.y = pos.y << 16; on hit & 0xF00 f56 += 0x800 and
 *   pos/fix = pos2/fix2; when pos.y - pos2.y > 0x20: pos/fix = pos2/fix2, f09 = 4, state = f0B = 0, return.
 * - Stg_kind_actor_chase, state 1: sub f4--, at < 0 f44 = 0x100 and f4 = 0xC; f56 += Bearing_step_yaw(.., 0x30);
 *   Actor_move_by_heading(rec, (u8)fA6, 0, 0); f44 += f4C; hit, pos.y and +0x20 as above; on hit & 0xF00 the turn round;
 *   when pos.y - pos2.y > 0x20: pos/fix = pos2/fix2, f09 = 4, state = f0B = 0, fAC = fAD, return (site 1); else on
 *   |pos.y - pos2.y| > 0x20 the turn round; when f80 <= 0x1E847 and Bearing_in_opposed_windows_vec(&fix, f56, 0x40, &player fix,
 *   player rot.y, 0x400) != 0: f09 = 5, state = f0B = 0, fAC = fAD, return (site 2).
 * The test hooks the callees (Hud_life_gauge_blink_once runs for real: its byte is saved and checked), checks their arguments and
 * the call order, and compares the whole record with a model built on a typed copy of it (the two cleared bytes +0xA and
 * +0xB written by offset). Every case seeds state 1 and a non-zero f0B. Negative controls: models that clear state only
 * (f0B kept) or f0B only (state kept) must each differ from the C's image (each counted); on the paths that do not
 * return, state (1) and f0B stay as they were. Saved and put back: the record, the player bytes the hooks read
 * (none are written) and the gauge byte. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st09__St09_step_chase_player_hop_at_drop(StgRec *);
void st09__Stg_kind_actor_wander(StgRec *);
void st09__Stg_kind_actor_chase(StgRec *);
extern u8 Hud_life_gauge_blink[];

#define K_REC 0x140000u
#define K_PL 0xB51B0u

enum { K_TURN = 1, K_MOVE, K_B414, K_8E6C, K_CONE };

static StgRec k_want;
static unsigned k_seq[8], k_nseq;
static s32 k_turn, k_hit, k_y, k_cone, k_lim, k_move_a;

static s16 k_get16(const void *b, unsigned o) { s16 v; memcpy(&v, (const u8 *)b + o, 2); return v; }
static void k_set16(void *b, unsigned o, s16 v) { memcpy((u8 *)b + o, &v, 2); }
static void k_note(unsigned k) { if (k_nseq < 8) k_seq[k_nseq] = k; k_nseq++; }
static StgRec *k_rec(void) { return (StgRec *)(ps1ram + K_REC); }
static PL_WORK *k_pl(void) { return (PL_WORK *)(ps1ram + K_PL); }

static s32 k_turn_hook(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    k_note(K_TURN);
    FT_CHECK(a == (SVECTOR *)&k_rec()->pos && b == (SVECTOR *)&k_pl()->pos);
    FT_CHECK(base == k_rec()->f56 && lim == k_lim);
    return k_turn;
}
static void k_move_hook(u8 *rec, s32 a, s32 b, s32 c) {
    k_note(K_MOVE);
    FT_CHECK(rec == (u8 *)k_rec() && a == k_move_a && b == 0 && c == 0);
}
static s32 k_b414_hook(u8 *rec) { k_note(K_B414); FT_CHECK(rec == (u8 *)k_rec()); return k_hit; }
static s32 k_8e6c_hook(u8 *rec) { k_note(K_8E6C); FT_CHECK(rec == (u8 *)k_rec()); return k_y; }
static s32 k_cone_hook(VECTOR *a, s32 ang, s32 c, VECTOR *d, s32 e, s32 f) {
    k_note(K_CONE);
    FT_CHECK(a == (VECTOR *)&((StgMove *)k_rec())->fix && ang == k_rec()->f56 && c == 0x40);
    FT_CHECK(d == (VECTOR *)&k_pl()->fix && e == k_pl()->rot.y && f == 0x400);
    return k_cone;
}

typedef struct {
    FtTurn *turn; FtMove *move; FtProbeRec *b414, *e6c; FtCone *cone;
    u8 rec[sizeof(StgRec)], gauge;
} KSave;
static void k_begin(KSave *s) {
    s->turn = ft_hook_Bearing_step_yaw; s->move = ft_hook_Actor_move_by_heading; s->b414 = ft_hook_Contact_move_actor;
    s->e6c = ft_hook_Record_height_probe; s->cone = ft_hook_Bearing_in_opposed_windows_vec;
    memcpy(s->rec, ps1ram + K_REC, sizeof(StgRec));
    s->gauge = Hud_life_gauge_blink[0];
    ft_hook_Bearing_step_yaw = k_turn_hook; ft_hook_Actor_move_by_heading = k_move_hook; ft_hook_Contact_move_actor = k_b414_hook;
    ft_hook_Record_height_probe = k_8e6c_hook; ft_hook_Bearing_in_opposed_windows_vec = k_cone_hook;
}
static void k_end(const KSave *s) {
    ft_hook_Bearing_step_yaw = s->turn; ft_hook_Actor_move_by_heading = s->move; ft_hook_Contact_move_actor = s->b414;
    ft_hook_Record_height_probe = s->e6c; ft_hook_Bearing_in_opposed_windows_vec = s->cone;
    memcpy(ps1ram + K_REC, s->rec, sizeof(StgRec));
    Hud_life_gauge_blink[0] = s->gauge;
}
static void k_seed(unsigned seed) {
    u8 *r = ps1ram + K_REC;
    unsigned i;
    for (i = 0; i < sizeof(StgRec); i++) {
        r[i] = (u8)(i * 37 + seed * 11 + 3);
    }
    r[0xA] = 1;                     /* PS1-layout: state 1 */
    r[0xB] = (u8)(seed * 7 + 1) | 1; /* PS1-layout: f0B non-zero */
}
static void k_turn_round(StgRec *m) {
    m->f56 = (m->f56 + 0x800) & 0xFFF;
    ((StgMove *)m)->pos = ((StgMove *)m)->pos2;
    ((StgMove *)m)->fix = ((StgMove *)m)->fix2;
}
/* the clear's image checks: the model, and the two one-byte stores it is not */
static void k_check_clear(const u8 *before, unsigned *ctl) {
    u8 alt[sizeof(StgRec)];
    ((u8 *)&k_want)[0xA] = 0; ((u8 *)&k_want)[0xB] = 0; /* PS1-layout: the D16 pair */
    FT_CHECK(memcmp(k_rec(), &k_want, sizeof(StgRec)) == 0);
    memcpy(alt, &k_want, sizeof alt); alt[0xB] = before[0xB]; /* PS1-layout: state only */
    FT_CHECK(memcmp(k_rec(), alt, sizeof alt) != 0);
    memcpy(alt, &k_want, sizeof alt); alt[0xA] = before[0xA]; /* PS1-layout: f0B only */
    FT_CHECK(memcmp(k_rec(), alt, sizeof alt) != 0);
    (*ctl)++;
}

static const s32 k_ds[] = {-0x41, -0x21, -0x20, 0, 0x20, 0x21, 0x22, 0x100, 0x7FFF};

void functest_st09_St09_step_chase_player_hop_at_drop(void) {
    KSave sv;
    u8 before[sizeof(StgRec)];
    unsigned seed, a, h, ctl = 0, kept = 0;
    k_begin(&sv);
    for (seed = 0; seed < 16; seed++)
    for (a = 0; a < sizeof k_ds / sizeof k_ds[0]; a++)
    for (h = 0; h < 2; h++) {
        StgRec *r = k_rec(), *m = &k_want;
        unsigned want_seq[] = {K_TURN, K_MOVE, K_B414, K_8E6C};
        k_seed(seed * 2 + h);
        k_y = (s16)(seed * 0x123 - 0x400);
        ((StgMove *)r)->pos2.y = (s16)(k_y - k_ds[a]);
        k_turn = (s32)(seed * 0x51 - 0x300); k_hit = h ? 0xF00 : 0x1000; k_lim = 0x20; k_move_a = 0x80;
        memcpy(before, r, sizeof before);
        memcpy(m, r, sizeof(StgRec));
        m->f56 = (m->f56 + k_turn) & 0xFFF;
        m->pos.y = k_y;
        m->f20 = (u32)(s32)m->pos.y << 16;
        k_set16(m, 0x38C, 0); /* PS1-layout: the tail halfword f44 at +0x38C */
        Hud_life_gauge_blink[0] = 0x5A;
        k_nseq = 0;
        st09__St09_step_chase_player_hop_at_drop(r);
        FT_CHECK(Hud_life_gauge_blink[0] == 1);
        FT_CHECK(k_nseq == 4 && memcmp(k_seq, want_seq, sizeof want_seq) == 0);
        if (m->pos.y - ((StgMove *)m)->pos2.y >= 0x21) {
            m->f09 = 6;
            ((StgMove *)m)->pos = ((StgMove *)m)->pos2;
            ((StgMove *)m)->fix = ((StgMove *)m)->fix2;
            k_check_clear(before, &ctl);
        } else {
            FT_CHECK(((u8 *)r)[0xA] == 1 && ((u8 *)r)[0xB] == before[0xB]); /* PS1-layout: no clear */
            kept++;
        }
    }
    FT_CHECK(ctl > 0 && kept > 0);
    k_end(&sv);
}

void functest_st09_Stg_kind_actor_wander(void) {
    KSave sv;
    u8 before[sizeof(StgRec)];
    unsigned seed, a, h, ctl = 0, kept = 0;
    k_begin(&sv);
    for (seed = 0; seed < 16; seed++)
    for (a = 0; a < sizeof k_ds / sizeof k_ds[0]; a++)
    for (h = 0; h < 2; h++) {
        StgRec *r = k_rec(), *m = &k_want;
        unsigned want_seq[] = {K_MOVE, K_B414, K_8E6C};
        k_seed(seed * 2 + h);
        r->sub.f6 = (s16)((seed & 3) == 0 ? 0 : seed); /* 0: the f6 reset runs */
        k_y = (s16)(seed * 0x123 - 0x400);
        ((StgMove *)r)->pos2.y = (s16)(k_y - k_ds[a]);
        k_hit = h ? 0x100 : 0x1000;
        memcpy(before, r, sizeof before);
        memcpy(m, r, sizeof(StgRec));
        m->sub.f6 = m->sub.f6 - 1;
        if (m->sub.f6 < 0) {
            m->sub.f6 = 0x19;
            m->vel_x = 0x30;
        }
        m->f56 = (m->f56 + m->f66) & 0xFFF;
        k_move_a = m->vel_x;
        m->vel_x = m->vel_x + m->accel_x;
        ((StgMove *)m)->pos.y = k_y;
        ((StgMove *)m)->fix.y = (u32)k_y << 16;
        if (k_hit & 0xF00) {
            k_turn_round(m);
        }
        k_nseq = 0;
        st09__Stg_kind_actor_wander(r);
        FT_CHECK(k_nseq == 3 && memcmp(k_seq, want_seq, sizeof want_seq) == 0);
        if (((StgMove *)m)->pos.y - ((StgMove *)m)->pos2.y > 0x20) {
            ((StgMove *)m)->pos = ((StgMove *)m)->pos2;
            ((StgMove *)m)->fix = ((StgMove *)m)->fix2;
            m->f09 = 4;
            k_check_clear(before, &ctl);
        } else {
            FT_CHECK(((u8 *)r)[0xA] == 1 && ((u8 *)r)[0xB] == before[0xB]); /* PS1-layout: no clear */
            kept++;
        }
    }
    FT_CHECK(ctl > 0 && kept > 0);
    k_end(&sv);
}

void functest_st09_Stg_kind_actor_chase(void) {
    KSave sv;
    u8 before[sizeof(StgRec)], savepl[sizeof(PL_WORK)];
    unsigned seed, a, h, c, ctl1 = 0, ctl2 = 0, kept = 0;
    k_begin(&sv);
    memcpy(savepl, ps1ram + K_PL, sizeof savepl);
    for (seed = 0; seed < 12; seed++)
    for (a = 0; a < sizeof k_ds / sizeof k_ds[0]; a++)
    for (h = 0; h < 2; h++)
    for (c = 0; c < 3; c++) {
        StgRec *r = k_rec(), *m = &k_want;
        unsigned want_seq[6], k = 0;
        s32 d;
        k_seed(seed * 6 + h * 3 + c);
        k_set16(r, 0x34C, (s16)((seed & 3) == 0 ? 0 : seed)); /* PS1-layout: the tail countdown f4 at +0x34C; 0: the reset runs */
        r->f80 = c == 2 ? 0x1E848 : (c ? 0x1E847 : (s32)(seed * 0x1000)); /* c 2: out of range */
        k_y = (s16)(seed * 0x123 - 0x400);
        ((StgMove *)r)->pos2.y = (s16)(k_y - k_ds[a]);
        k_turn = (s32)(seed * 0x51 - 0x300); k_hit = h ? 0x200 : 0x1000; k_lim = 0x30;
        k_cone = (s32)(seed & 1) ? 1 : (c == 1 ? -1 : 0);
        k_move_a = (u8)r->fA6;
        memcpy(before, r, sizeof before);
        memcpy(m, r, sizeof(StgRec));
        k_set16(m, 0x34C, (s16)(k_get16(m, 0x34C) - 1)); /* PS1-layout: the tail countdown f4 */
        if (k_get16(m, 0x34C) < 0) {
            m->vel_x = 0x100;
            k_set16(m, 0x34C, 0xC);
        }
        m->f56 = (m->f56 + k_turn) & 0xFFF;
        m->vel_x = m->vel_x + m->accel_x;
        m->pos.y = k_y;
        m->f20 = (u32)(s32)m->pos.y << 16;
        want_seq[k++] = K_TURN; want_seq[k++] = K_MOVE; want_seq[k++] = K_B414; want_seq[k++] = K_8E6C;
        if (k_hit & 0xF00) {
            k_turn_round(m);
        }
        k_nseq = 0;
        st09__Stg_kind_actor_chase(r);
        d = m->pos.y - ((StgMove *)m)->pos2.y;
        if (d > 0x20) {
            ((StgMove *)m)->pos = ((StgMove *)m)->pos2;
            ((StgMove *)m)->fix = ((StgMove *)m)->fix2;
            m->f09 = 4;
            m->anim_id = m->prev_anim_id;
            FT_CHECK(k_nseq == k && memcmp(k_seq, want_seq, k * sizeof want_seq[0]) == 0);
            k_check_clear(before, &ctl1);
            continue;
        }
        if ((d < 0 ? ((StgMove *)m)->pos2.y - m->pos.y : d) > 0x20) {
            k_turn_round(m);
        }
        if ((u32)m->f80 <= 0x1E847) {
            want_seq[k++] = K_CONE;
            if (k_cone != 0) {
                m->f09 = 5;
                m->anim_id = m->prev_anim_id;
                FT_CHECK(k_nseq == k && memcmp(k_seq, want_seq, k * sizeof want_seq[0]) == 0);
                k_check_clear(before, &ctl2);
                continue;
            }
        }
        FT_CHECK(k_nseq == k && memcmp(k_seq, want_seq, k * sizeof want_seq[0]) == 0);
        FT_CHECK(((u8 *)r)[0xA] == 1 && ((u8 *)r)[0xB] == before[0xB]); /* PS1-layout: no clear */
        kept++;
    }
    FT_CHECK(ctl1 > 0 && ctl2 > 0 && kept > 0);
    FT_CHECK(memcmp(ps1ram + K_PL, savepl, sizeof savepl) == 0);
    k_end(&sv);
}
