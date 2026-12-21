/* DATA-OK: synthetic record images and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's St05_init_offset_actor (hoppers_and_offset_actors.c): the record set-up. Modelled from the asm, in its order:
 * lbu/ori 2/sb +0; jal Table_lookup_entry_stage(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0x4210 at +0x15E, sh 0 at +0x368,
 * sw 0 at +0x36C; the words +0x1C..+0x28 (read after the call) to a stack buffer; 8 bytes +0x14..+0x1B copied to +0x374;
 * jal Position_add_rotated_offset(rec + 0x374, buffer, lh +0x56, 0x100, 0, 0); sh 0x80 at +0x6E/+0xB0/+0xB2, sw &St05_offset_actor_collision_bounds at +0x78, sw 0 at
 * +0x10, sh 0 at +0x54/+0x58, sw 0 at +0x44/+0x48, sb 1 at +8, sb 0 at +9, sh 0 at +0xA; jal Actor_anim_select_yaw_pose(rec, 0, 0);
 * jal St05_offset_actor_frame_update(rec). All four callees are recording doubles (order, arguments, the record at each call; Position_add_rotated_offset through
 * its own hook, which copies the stack buffer); Table_lookup_entry_stage rewrites the fields read after it (+0x14..+0x2B, +0x56) and each
 * callee writes junk over the fields stored after it, so a read hoisted or a store moved across a call shows. Cases: angle signs,
 * the 24-byte block's ends. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st05__St05_init_offset_actor(StgRec *);
#define REC 0x1a0000u

enum { K_FFC4 = FTG_N };
typedef struct { u16 off, size; u32 val; } St;

/* the stores after Table_lookup_entry_stage and after Position_add_rotated_offset, in asm order (&St05_offset_actor_collision_bounds set at run time) */
static const St s1[] = {{0x158, 4, 0x02000200u}, {0x15C, 4, 0x200}, {0x15E, 2, 0x4210}, {0x368, 2, 0}, {0x36C, 4, 0}};
static St s2[] = {{0x6E, 2, 0x80}, {0xB0, 2, 0x80}, {0xB2, 2, 0x80}, {0x78, 4, 0}, {0x10, 4, 0}, {0x54, 2, 0}, {0x58, 2, 0},
                  {0x44, 4, 0}, {0x48, 4, 0}, {8, 1, 1}, {9, 1, 0}, {0xA, 2, 0}};
#define NS(a) (sizeof(a) / sizeof((a)[0]))

static void put(u8 *p, const St *s, unsigned n, int junk) {
    unsigned i;
    for (i = 0; i < n; i++) {
        u32 v = junk ? 0xA5C3E1F7u ^ (s[i].off * 0x9E37u) : s[i].val;
        if (s[i].size == 4) ftc_put32(p, s[i].off, v);
        else if (s[i].size == 2) ftc_put16(p, s[i].off, v);
        else p[s[i].off] = (u8)v;
    }
}

static u8 e14[0x18];
static u16 e56;
static s32 ffc4_a, ffc4_b, ffc4_c;
static u8 ffc4_fix[16];

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: the fields read after the call (+0x14..+0x2B, +0x56); junk over the later stores */
        memcpy(r + 0x14, e14, sizeof e14);
        ftc_put16(r, 0x56, e56);
        put(r, s1, NS(s1), 1);
        put(r, s2, NS(s2), 1);
    } else if (n == 1 && kind == K_FFC4) {
        put(r, s2, NS(s2), 1); /* PS1-layout: junk over the later stores */
    } else if (n == 2 && kind == FTG_22A8) {
        put(r, s2, NS(s2), 1); /* PS1-layout: junk, so a store moved below Actor_anim_select_yaw_pose shows */
    }
    return 0;
}

static void h_ffc4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    ffc4_a = a;
    ffc4_b = b;
    ffc4_c = c;
    memcpy(ffc4_fix, fix, sizeof ffc4_fix); /* a stack buffer: copied here, its address not compared */
    ftc_hook(K_FFC4, (long long)(intptr_t)pos, 0, ang);
}

void functest_st05_St05_init_offset_actor(void) {
    static const u16 hv[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned i, k, n = 0;
    memcpy(saved, r, sizeof saved);
    s2[3].val = PS1_A(ps1ram + 0x130B18u); /* &St05_offset_actor_collision_bounds (overlay data lives in ps1ram) */
    ft_hook_Position_add_rotated_offset = h_ffc4;
    for (i = 0; i < 6; i++) for (k = 0; k < 4; k++, n++) {
        for (unsigned q = 0; q < sizeof e14; q++) e14[q] = (u8)(0x31 * n + 7 * q + 1 + (k == 3 ? 0x80 : 0));
        e56 = hv[i];
        ftc_fill(init, sizeof init, n);
        init[0] = (u8)(k & 1 ? init[0] | 2 : init[0] & ~2); /* PS1-layout */
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* Table_lookup_entry_stage's effect, then the stores before Position_add_rotated_offset */
        memcpy(at2 + 0x14, e14, sizeof e14);
        ftc_put16(at2, 0x56, e56);
        put(at2, s1, NS(s1), 1);
        put(at2, s2, NS(s2), 1);
        put(at2, s1, NS(s1), 0);
        memcpy(at2 + 0x374, e14, 8);
        memcpy(ex, at2, sizeof ex); /* Position_add_rotated_offset's effect, then the stores before Actor_anim_select_yaw_pose */
        put(ex, s2, NS(s2), 1);
        put(ex, s2, NS(s2), 0);
        memcpy(r, init, sizeof init);
        ffc4_a = ffc4_b = ffc4_c = -1;
        ftc_begin(REC);
        ftc_effect = effect;
        st05__St05_init_offset_actor((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 4);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, K_FFC4, ftc_p(REC + 0x374), 0, (s16)e56));
        FT_CHECK(ffc4_a == 0x100 && ffc4_b == 0 && ffc4_c == 0);
        FT_CHECK(memcmp(ffc4_fix, e14 + 8, 16) == 0);
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(3, FTG_ST05_BD0C, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, ex, sizeof ex) == 0);
        /* Actor_anim_select_yaw_pose's junk lands after the last store: the record at St05_offset_actor_frame_update and at the end holds it */
        put(ex, s2, NS(s2), 1);
        FT_CHECK(memcmp(ftc_log[3].snap, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    ft_hook_Position_add_rotated_offset = NULL;
    memcpy(r, saved, sizeof saved);
}
