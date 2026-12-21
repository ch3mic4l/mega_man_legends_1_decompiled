/* DATA-OK: synthetic record images and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's St05_init_offset_actor_b (paprika_and_talkers.c; MATCHING since m7-incview1, restored by m7-incview1fix r1 while the
 * promotion is in review): the record set-up. Modelled from the asm, in its order:
 * lbu/ori 2/sb +0; jal Table_lookup_entry_stage(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0x4210 at +0x15E, sh 0 at +0x368,
 * sw 0 at +0x36C; the words +0x1C..+0x28 (read after the call) copied to a stack buffer; 8 bytes +0x14..+0x1B copied to +0x374;
 * jal Position_add_rotated_offset(rec + 0x374, the stack buffer, lh +0x56, 0x100, 0, 0); sh 0x80 at +0x6E/+0xB0/+0xB2, sw &St05_offset_actor_b_collision_bounds at +0x78,
 * sw 0 at +0x10, sh 0 at +0x54/+0x58, sw 0 at +0x44/+0x48, sb 1 at +8, sb 0 at +9, sh 0 at +0xA; jal Actor_anim_select_yaw_pose(rec, 0, 0);
 * jal St05_offset_actor_frame_update_b(rec). All four callees are recording doubles (order, arguments, the record at each call; Position_add_rotated_offset through
 * its own hook, which copies the 16-byte buffer it is given). Table_lookup_entry_stage rewrites the fields read after it (+0x14..+0x2B, +0x56)
 * and writes junk over every later store, Position_add_rotated_offset junk over the stores after it, so a read or store moved across a call
 * shows. Cases: angle signs and the 16-bit top, the copied bytes' ends. Real-callee cases (m7-incview1fix r1, finding 2): the hook
 * records the call and forwards to the real Position_add_rotated_offset, which indexes fix[0..2] and, through Math_round_fixed_to_s16, pos[0..2] (the
 * StgPos32Arr / StgPosArr values arrays). Offset_rotate_y runs for real; its ApplyMatrixLV is hooked (the libgte HLE's sine table
 * is not in the fixture's RAM): the hook checks the local offset (0, 0, -0x100000: forward 0x100, 20.12 to 16.4, negated) and returns
 * a distinct offset per coordinate (with and without bit 15 carries), so the expected +0x374 halfwords are (fix[i] + off[i]) rounded
 * to the top half, each from its own index, and +0x37A is kept. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st05__St05_init_offset_actor_b(StgRec *);
#define REC 0x1a0000u

enum { K_FFC4 = FTG_N };
typedef struct { u16 off, size; u32 val; } St;
/* the stores after Table_lookup_entry_stage (the +0x374 copy apart) and after Position_add_rotated_offset, in asm order (S2's +0x78 set at run time) */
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

static void junk374(u8 *r) { ftc_put32(r, 0x374, 0x6B6B6B6Bu); ftc_put32(r, 0x378, 0x9C9C9C9Cu); } /* PS1-layout */

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: junk over the later stores; the fields read after the call: +0x14..+0x2B, +0x56 */
        put(r, s1, NS(s1), 1);
        put(r, s2, NS(s2), 1);
        junk374(r);
        memcpy(r + 0x14, e14, sizeof e14);
        ftc_put16(r, 0x56, e56);
    } else if (n == 1 && kind == K_FFC4) {
        put(r, s2, NS(s2), 1);
    }
    return 0;
}

void __real_Position_add_rotated_offset(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c);
static int ffc4_real; /* forward to the real callee after recording */
static const s32 real_off[2][3] = {{0x23456, -0x18000, 0x7FFF8}, {-0x10000, 0x48000, -0x2C001}};
static unsigned real_case, apply_calls;
static VECTOR *h_apply(MATRIX *m, VECTOR *in, VECTOR *out) {
    (void)m;
    apply_calls++;
    FT_CHECK(in->vx == 0 && in->vy == 0 && in->vz == -0x100000);
    out->vx = real_off[real_case][0];
    out->vy = real_off[real_case][1];
    out->vz = real_off[real_case][2];
    out->pad = 0;
    return out;
}

static void h_ffc4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    ffc4_a = a;
    ffc4_b = b;
    ffc4_c = c;
    memcpy(ffc4_fix, fix, sizeof ffc4_fix);
    ftc_hook(K_FFC4, (long long)(intptr_t)pos, 0, ang); /* the buffer is the caller's stack: its contents are compared */
    if (ffc4_real) __real_Position_add_rotated_offset(pos, fix, ang, a, b, c);
}

void functest_st05_St05_init_offset_actor_b(void) {
    static const u16 hv[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned i, k, q, n = 0;
    memcpy(saved, r, sizeof saved);
    s2[3].val = PS1_A(ps1ram + 0x13184Cu); /* &St05_offset_actor_b_collision_bounds (overlay data lives in ps1ram) */
    ft_hook_Position_add_rotated_offset = h_ffc4;
    for (i = 0; i < 8; i++) for (k = 0; k < 4; k++, n++) {
        ffc4_real = i >= 6;
        real_case = i == 7;
        ft_hook_ApplyMatrixLV = ffc4_real ? h_apply : NULL;
        apply_calls = 0;
        for (q = 0; q < sizeof e14; q++) e14[q] = (u8)(0x31 * n + 7 * q + 1);
        if (k == 1) memset(e14, 0xff, sizeof e14);
        if (k == 2) e14[0] = e14[7] = e14[8] = e14[23] = 0x80;
        e56 = i < 6 ? hv[i] : (i == 6 ? 0 : 0x400);
        ftc_fill(init, sizeof init, n);
        init[0] = (u8)(n * 0x55); /* PS1-layout: bit 1 set and clear */
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* Table_lookup_entry_stage's effect, then the stores before Position_add_rotated_offset */
        put(at2, s1, NS(s1), 1);
        put(at2, s2, NS(s2), 1);
        junk374(at2);
        memcpy(at2 + 0x14, e14, sizeof e14);
        ftc_put16(at2, 0x56, e56);
        put(at2, s1, NS(s1), 0);
        memcpy(at2 + 0x374, e14, 8);
        memcpy(ex, at2, sizeof ex); /* Position_add_rotated_offset's effect, then the stores after it */
        if (ffc4_real) { /* PS1-layout: the real callee's three rounded halfwords at +0x374, +0x376, +0x378 */
            for (q = 0; q < 3; q++) {
                s32 v = (s32)ftc_get32(e14, 8 + 4 * q);
                v += real_off[real_case][q];
                ftc_put16(ex, 0x374 + 2 * q, (u32)((v >> 16) + ((v >> 15) & 1)));
            }
        }
        put(ex, s2, NS(s2), 1);
        put(ex, s2, NS(s2), 0);
        memcpy(r, init, sizeof init);
        ffc4_a = ffc4_b = ffc4_c = -1;
        memset(ffc4_fix, 0, sizeof ffc4_fix);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__St05_init_offset_actor_b((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 4);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, K_FFC4, ftc_p(REC + 0x374), 0, (s16)e56));
        FT_CHECK(ffc4_a == 0x100 && ffc4_b == 0 && ffc4_c == 0);
        FT_CHECK(memcmp(ffc4_fix, e14 + 8, 16) == 0);
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(3, FTG_ST05_7490, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(ftc_log[3].snap, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
        FT_CHECK(apply_calls == (ffc4_real ? 1u : 0u));
    }
    ffc4_real = 0;
    ft_hook_ApplyMatrixLV = NULL;
    ft_hook_Position_add_rotated_offset = NULL;
    memcpy(r, saved, sizeof saved);
}
