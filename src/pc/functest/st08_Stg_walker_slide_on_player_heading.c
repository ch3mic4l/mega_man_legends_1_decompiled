/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_walker_slide_on_player_heading` of the st08 overlay (src/ovl/st08/walkers_and_painter.c; the C symbol of the PC build is st08__Stg_walker_slide_on_player_heading), 556 bytes. A per-frame handler
 * on the byte at +9 of its record (s0) with the player record Player_work only read through D_800B5206. The asm, in order:
 *   state 0: s16 f44 = f46 = 0x200; s16 +0x364 = 0x18; s16 +0x368 = 0; s16 +0x366 = 0; s16 f56 = (u16)D_800B5206 (stored in the delay slot of the call); Actor_anim_select_yaw_pose(rec, 4, 0);
 *      byte +0xB = 0; byte +9 += 1 (read again); falls into state 1.
 *   state 1: if the word at +0x354 has the bit 0x2000000: pos (8 bytes at +0x14) = pos2 (+0x2C), fix (16 bytes at +0x1C) = fix2 (+0x34); if the byte at +0xAC is not 0: Actor_anim_select_yaw_pose(rec, 0, 0),
 *      byte +0xB = 0; leaves. Otherwise: Actor_move_by_heading(rec, (s16)f44, 0, 0); hit = Contact_move_actor(rec); if hit != 0: Contact_reflect_speed(rec + 0x44, hit); the damper: spd = (s16)f44,
 *      dec = (s16)+0x364: when |dec| < |spd|, f44 = spd - dec for spd >= 0 and spd + dec otherwise; else (|dec| >= |spd|) +0x364 = 0 and f44 = 0; when Math_distance_3s16_rec(rec + 0x14, rec + 0x36C)
 *      is above 0x1000: the same pos and fix copies; Stg_walker_fall_to_ground(rec, hit); when (s8)byte +0xA7 is negative: Actor_anim_select_yaw_pose(rec, 0, 0), f48 = f46 = f44 = 0, byte +8 = 1, byte +9 = 0, byte +0xB = 0.
 *   every other state: nothing.
 *
 * Expectations. (1) `model()`: the asm above in its order on ps1ram, the callees Actor_anim_select_yaw_pose (the generic hook `ft_gen_hook`), Actor_move_by_heading, Contact_move_actor and Record_height_probe (own hooks of the
 * wraps.h; the last one is reached through the real Stg_walker_fall_to_ground) as **recording doubles** (test doubles of pc_functest only): one log record per call (callee, arguments with pointers as RAM
 * offsets, a snapshot of the record and the player at the call). Contact_reflect_speed, Math_distance_3s16_rec and Stg_walker_fall_to_ground run for real, in the model and in the C. The C's call log, and the whole of
 * ps1ram and the scratchpad afterwards, must equal the model's. (2) By construction (independent of the model): the event sequence and the fields each path leaves, the distance test on the
 * words of the initial image, the damper when no hit bounces the speed. Model-only controls (each must differ from the asm model on at least three cases): state 0 with speed 0x201, with
 * +0x364 = 0x19, not clearing +0x366, with the argument 3, not stepping, not clearing +0xB, not storing f56; the flag mask 0x1000000; the flag path copying only pos, with its +0xAC test
 * inverted, without its call, not leaving, not clearing +0xB; the move with b = 1; no bounce; the damper with < instead of <=, with the sign reversed, not clearing +0x364; the distance
 * thresholds 0x101F (the next step of the approximate square root) and 0xFFF; Stg_walker_fall_to_ground called with 0; (s8)+0xA7 <= 0; the tail with f08 = 2, not clearing f48, not clearing +0xB, without its call; state 2 handled as 1. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st08__Stg_walker_slide_on_player_heading(StgRec *rec);
void st08__Stg_walker_fall_to_ground(StgRec *r, u32 flags);
s32 Contact_reflect_speed(SVECTOR *spd, s32 mask);
s32 Math_distance_3s16_rec(u8 *a, u8 *b);

#define REC 0x001F0000u
#define SZ_R 0x400u /* the record bytes the function touches lie below +0x372 */
#define PLO 0x000B51B0u /* Player_work */
#define SZ_P 0x100u /* the player bytes the function reads lie below +0xC0 */
#define A_5206 0x000B5206u /* D_800B5206 */
#define O_F08 0x08u
#define O_F09 0x09u
#define O_F0B 0x0Bu
#define O_POS 0x14u
#define O_FIX 0x1Cu
#define O_POS2 0x2Cu
#define O_FIX2 0x34u
#define O_F44 0x44u
#define O_F46 0x46u
#define O_F48 0x48u
#define O_F56 0x56u
#define O_A7 0xA7u
#define O_AC 0xACu
#define O_FLAGS 0x354u
#define O_364 0x364u
#define O_366 0x366u
#define O_368 0x368u
#define O_TGT 0x36Cu
#define NFLAW 27
#define MAXCALL 8
#define K_MOVE 190 /* the log kind of Actor_move_by_heading (own hook) */
#define K_PROBE 191 /* Contact_move_actor */
#define K_HEIGHT 192 /* Record_height_probe */

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
    u8 pl[SZ_P];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 g_hit, g_h; /* the answers of Contact_move_actor and Record_height_probe of the case */

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static s32 ld16(const u8 *b, u32 o) { s16 h; memcpy(&h, b + o, 2); return h; }
static void st16(u8 *b, u32 o, s32 v) { s16 h = (s16)v; memcpy(b + o, &h, 2); }
static u32 rd32(const u8 *b, u32 o) { u32 w; memcpy(&w, b + o, 4); return w; }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static long long pk(u32 lo, u32 hi) {
    uint64_t h = hi;

    return (long long)((uint64_t)lo | (h << 32));
}

static void event(int kind, long long a, long long b, long long c) {
    if (curlog->n < MAXCALL) {
        Call *r = &curlog->c[curlog->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, cur_ram + REC, SZ_R);
        memcpy(r->pl, cur_ram + PLO, SZ_P);
    }
    curlog->n++;
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8)
        event(kind, hoff((const void *)(intptr_t)a), b, c);
    else
        event(kind, (u32)a & 0x1FFFFFFFu, b, c);
    return 0;
}
static void hmove(u8 *rec, s32 a, s32 b, s32 c) { event(K_MOVE, hoff(rec), a, pk((u32)b, (u32)c)); }
static s32 hprobe(u8 *rec) { event(K_PROBE, hoff(rec), 0, 0); return g_hit; }
static s32 hheight(u8 *rec) { event(K_HEIGHT, hoff(rec), 0, 0); return g_h; }

static void call22(u8 *r, s32 b) { gen(FTG_22A8, (long long)(intptr_t)r, b, 0); }

/* the asm on ps1ram; flaw 0 is the asm, 1.. the model-only controls */
static void model(Log *l, unsigned flaw) {
    u8 *r = ps1ram + REC;
    u32 hit;
    s32 spd, dec, zero, lim;
    int go;

    l->n = 0;
    curlog = l;
    cur_ram = ps1ram;
    if (r[O_F09] == 0) {
        st16(r, O_F44, flaw == 1 ? 0x201 : 0x200);
        st16(r, O_F46, flaw == 1 ? 0x201 : 0x200);
        st16(r, O_364, flaw == 2 ? 0x19 : 0x18);
        st16(r, O_368, 0);
        if (flaw != 3)
            st16(r, O_366, 0);
        if (flaw != 7)
            st16(r, O_F56, (s16)rd16(ps1ram + A_5206));
        call22(r, flaw == 4 ? 3 : 4);
        if (flaw != 6)
            r[O_F0B] = 0;
        if (flaw != 5)
            r[O_F09] += 1;
        go = 1;
    } else {
        go = r[O_F09] == 1 || (flaw == 25 && r[O_F09] == 2);
    }
    if (!go)
        return;
    if (rd32(r, O_FLAGS) & (flaw == 8 ? 0x1000000u : 0x2000000u)) {
        memcpy(r + O_POS, r + O_POS2, 8);
        if (flaw != 9)
            memcpy(r + O_FIX, r + O_FIX2, 16);
        if (flaw == 10 ? r[O_AC] == 0 : r[O_AC] != 0) {
            if (flaw != 11)
                call22(r, 0);
            if (flaw != 26)
                r[O_F0B] = 0;
        }
        if (flaw != 12)
            return;
    }
    hmove(r, ld16(r, O_F44), flaw == 13 ? 1 : 0, 0);
    hit = (u32)hprobe(r);
    if (hit != 0 && flaw != 14)
        Contact_reflect_speed((SVECTOR *)(r + O_F44), (s32)hit);
    spd = ld16(r, O_F44);
    dec = ld16(r, O_364);
    zero = flaw == 15 ? abs(spd) < abs(dec) : abs(spd) <= abs(dec);
    if (zero) {
        if (flaw != 17)
            st16(r, O_364, 0);
        st16(r, O_F44, 0);
    } else {
        st16(r, O_F44, (spd >= 0) != (flaw == 16) ? spd - dec : spd + dec);
    }
    lim = flaw == 18 ? 0x101F : flaw == 19 ? 0xFFF : 0x1000;
    if (Math_distance_3s16_rec(r + O_POS, r + O_TGT) > lim) {
        memcpy(r + O_POS, r + O_POS2, 8);
        memcpy(r + O_FIX, r + O_FIX2, 16);
    }
    st08__Stg_walker_fall_to_ground((StgRec *)r, flaw == 24 ? 0 : hit);
    if (flaw == 20 ? (s8)r[O_A7] <= 0 : (s8)r[O_A7] < 0) {
        if (flaw != 27)
            call22(r, 0);
        st16(r, O_F44, 0);
        st16(r, O_F46, 0);
        if (flaw != 22)
            st16(r, O_F48, 0);
        r[O_F08] = flaw == 21 ? 2 : 1;
        r[O_F09] = 0;
        if (flaw != 23)
            r[O_F0B] = 0;
    }
}

typedef void StepFn(StgRec *);

static u32 nx(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 16;
}

/* The smallest axis offset for which the real Math_distance_3s16_rec returns want (its square root is approximate). */
static s32 edge(s32 want) {
    u8 a[8] = {0}, b[8] = {0};
    s32 d;

    for (d = 0xF00; d < 0x1100; d++) {
        st16(b, 0, d);
        if (Math_distance_3s16_rec(a, b) == want)
            return d;
    }
    return want;
}

static int run_case(const char *what, const char *fn, StepFn *step, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r;
    static const u8 f09s[] = {0, 0, 1, 1, 1, 1, 1, 1, 2, 0x80, 1, 0, 1, 3};
    static const u8 a7s[] = {0x80, 0x00, 0x7F, 0xFF, 0x01, 0x10, 0xC0};
    static const s32 hits[] = {0, 0, 0, 0, 0x100, 0x400, 0x1000, 0x300, 0xC00, 0x3000, 0x200, 0x800, 0x500, 0x1500, 0x1500 | 0x100, 0x2000, 0x700, 0x4000 | 0x400, 0xF00, 0x1000 | 0x300};

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)nx(&s);
    for (k = 0; k < SZ_P; k++)
        ps1ram[PLO + k] = (u8)nx(&s);
    r = ps1ram + REC;
    r[O_F09] = f09s[nx(&s) % sizeof f09s];
    if (nx(&s) & 1)
        r[O_FLAGS + 3] |= 0x02;
    else
        r[O_FLAGS + 3] &= 0xFD;
    if (t % 5 == 0)
        r[O_AC] = 0;
    else if (r[O_AC] == 0)
        r[O_AC] = 1;
    r[O_A7] = a7s[nx(&s) % sizeof a7s];
    switch ((t / 7) % 4) { /* the speed against the damper */
    case 0: { /* |dec| == |spd| */
        s32 v = (s32)(nx(&s) % 0x81) - 0x40;

        st16(r, O_F44, v);
        st16(r, O_364, (nx(&s) & 1) ? v : -v);
        break;
    }
    case 1:
        st16(r, O_F44, (s32)(nx(&s) % 0x601) - 0x300);
        st16(r, O_364, (s32)(nx(&s) % 0x81) - 0x40);
        break;
    case 2: { /* |dec| == |spd| +- 1 */
        s32 v = (s32)(nx(&s) % 0x41) + 2;

        st16(r, O_F44, (nx(&s) & 1) ? v : -v);
        st16(r, O_364, (nx(&s) & 1) ? v + 1 - 2 * (s32)(nx(&s) & 1) : -(v + 1 - 2 * (s32)(nx(&s) & 1)));
        break;
    }
    default:
        st16(r, O_F44, (s32)(nx(&s) % 0x601) - 0x300);
        st16(r, O_364, (s32)(nx(&s) % 0x41) - 0x20);
        break;
    }
    st16(r, O_F46, (s32)(nx(&s) % 0x601) - 0x300);
    st16(r, O_F48, (s32)(nx(&s) % 0x601) - 0x300);
    for (k = 0; k < 3; k++)
        st16(r, O_POS + 2 * k, (s32)(nx(&s) % 0x1001) - 0x800);
    memcpy(r + O_TGT, r + O_POS, 6);
    switch (t % 6) { /* the distance against 0x1000 */
    case 0:
        break;
    case 1:
        st16(r, O_TGT, ld16(r, O_POS) + edge(0x1000));
        break;
    case 2:
        st16(r, O_TGT + 2, ld16(r, O_POS + 2) - edge(0x101F));
        break;
    case 3:
        st16(r, O_TGT + 4, ld16(r, O_POS + 4) + edge(0xFFF));
        break;
    case 4:
        st16(r, O_TGT, -0x2000);
        break;
    default:
        for (k = 0; k < 3; k++)
            st16(r, O_TGT + 2 * k, ld16(r, O_POS + 2 * k) + 0x300);
        break;
    }
    g_hit = hits[nx(&s) % (sizeof hits / sizeof hits[0])];
    g_h = (s32)(nx(&s) % 0x200) - 0x100;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    ft_gen_hook = gen;
    ft_hook_Actor_move_by_heading = hmove;
    ft_hook_Contact_move_actor = hprobe;
    ft_hook_Record_height_probe = hheight;
    model(&mlog, 0);
    memcpy(img, ps1ram, PS1_RAM_SIZE);

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    step((StgRec *)(ps1ram + REC));

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "%s (%s, seed %u): the call log differs (%d calls, model %d)\n", fn, what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", fn, what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s (%s): a scratchpad store\n", fn, what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    r = ps1ram + REC;
    {
        const u8 *q = keep_ram + REC;
        u32 s9 = q[O_F09];
        int same = memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0;
        int good = clog.n <= MAXCALL;
        int e = 0;

        if (s9 > 1) {
            good = good && same && clog.n == 0;
        } else {
            if (s9 == 0) {
                good = good && clog.n > 0 && clog.c[0].kind == FTG_22A8 && clog.c[0].v[0] == REC && clog.c[0].v[1] == 4 && clog.c[0].v[2] == 0 &&
                       ld16(clog.c[0].rec, O_F44) == 0x200 && ld16(clog.c[0].rec, O_F46) == 0x200 && ld16(clog.c[0].rec, O_364) == 0x18 && ld16(clog.c[0].rec, O_366) == 0 &&
                       ld16(clog.c[0].rec, O_368) == 0 && (u32)ld16(clog.c[0].rec, O_F56) == (u32)(s16)rd16(keep_ram + A_5206) && clog.c[0].rec[O_F0B] == q[O_F0B];
                e = 1;
            }
            if (rd32(q, O_FLAGS) & 0x2000000u) {
                int n22 = q[O_AC] != 0;

                good = good && clog.n == e + n22 && r[O_F09] == 1 && memcmp(r + O_POS, r + O_POS2, 8) == 0 && memcmp(r + O_FIX, r + O_FIX2, 16) == 0 &&
                       r[O_F0B] == (n22 || s9 == 0 ? 0 : q[O_F0B]);
                if (n22)
                    good = good && clog.c[e].kind == FTG_22A8 && clog.c[e].v[0] == REC && clog.c[e].v[1] == 0 && clog.c[e].v[2] == 0;
            } else {
                int tail = (s8)q[O_A7] < 0;
                s32 sp0 = s9 == 0 ? 0x200 : ld16(q, O_F44), dc0 = s9 == 0 ? 0x18 : ld16(q, O_364);
                                int far = Math_distance_3s16_rec((u8 *)(keep_ram + REC + O_POS), (u8 *)(keep_ram + REC + O_TGT)) > 0x1000;

                good = good && clog.n == e + 3 + tail && clog.c[e].kind == K_MOVE && clog.c[e].v[0] == REC && clog.c[e].v[1] == sp0 && clog.c[e].v[2] == 0 &&
                       clog.c[e + 1].kind == K_PROBE && clog.c[e + 1].v[0] == REC && clog.c[e + 2].kind == K_HEIGHT && clog.c[e + 2].v[0] == REC;
                good = good && ld16(r, O_POS) == ld16(far ? r + O_POS2 : q + O_POS, 0) && ld16(r, O_POS + 4) == ld16(far ? r + O_POS2 : q + O_POS, 4);
                if (far)
                    good = good && memcmp(r + O_FIX, r + O_FIX2, 4) == 0 && memcmp(r + O_FIX + 8, r + O_FIX2 + 8, 4) == 0;
                if (tail) {
                    good = good && clog.c[e + 3].kind == FTG_22A8 && clog.c[e + 3].v[0] == REC && clog.c[e + 3].v[1] == 0 && clog.c[e + 3].v[2] == 0 && ld16(r, O_F44) == 0 &&
                           ld16(r, O_F46) == 0 && ld16(r, O_F48) == 0 && r[O_F08] == 1 && r[O_F09] == 0 && r[O_F0B] == 0;
                } else {
                    good = good && r[O_F09] == 1;
                    if (g_hit == 0) {
                        if (abs(dc0) >= abs(sp0))
                            good = good && ld16(r, O_F44) == 0 && ld16(r, O_364) == 0;
                        else
                            good = good && ld16(r, O_F44) == (sp0 >= 0 ? sp0 - dc0 : sp0 + dc0) && ld16(r, O_364) == dc0;
                    }
                }
            }
        }
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field is wrong (state %u)\n", fn, what, seed, s9);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
            model(&al, f);
            if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    ft_gen_hook = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Record_height_probe = NULL;
    return ok;
}

void functest_st08_Stg_walker_slide_on_player_heading(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 2400; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, "st08 Stg_walker_slide_on_player_heading", st08__Stg_walker_slide_on_player_heading, 0x7000u + i * 7u, i, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st08 Stg_walker_slide_on_player_heading: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
