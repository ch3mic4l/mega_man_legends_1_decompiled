/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `Stg_turn_shoot_substate` of the st05 overlay (src/ovl/st05/companion_attackers.c, MATCHING since m7-swfix15; the C symbol of the PC build is st05__Stg_turn_shoot_substate): the turn-and-shoot sub-state
 * (entry 3 of the sub-state table St05_chase_substate_handlers) of a stage object, on the record O (the sub-record S = O + 0x328). The expectation comes from the original asm, read instruction by instruction
 * (Stg_turn_shoot_substate.s of the matching build's split and the jump table jtbl_8010045C):
 *
 *   - First, always: the word S+0x54 = 0x800B51B0 (the player's record). Then the step byte O+0xA (lbu) selects: 0..4 below, else nothing.
 *   - 0: O+0xA = 1; the halfword S+8 = 0; the halfword S+0 (lhu) | 4 stored (both BEFORE the call); Chase_reset(S + 0x24); the halfword S+6 = 0x5A (after it); then, for each of the words
 *     St05_paired_companions, St05_paired_companion_1, St05_paired_companion_2 (each read just before its use), bit 0 of the byte at +0xF of the record it points at is set. Falls into 1.
 *   - 1: r = Bearing_step_yaw(O + 0x14, [S+0x54] + 0x14, the halfword O+0x56, 0x800): r >= 0 (signed): the halfword S+0x3A = 5 and the word S+0x3C = S + 0x42, else 3 and S + 0x40; O+0xA = 2. Falls into 2.
 *   - 2: y = Bearing_step_yaw(O + 8 * [S+0x3A] + 0x180, [S+0x54] + 0x3E8, O+0x56, 0x20); O+0x56 = (O+0x56 + y) & 0xFFF (lhu, read after the call); p = Bearing_step_pitch(O + 8 * [S+0x3A] + 0x180
 *     (the halfword read again), [S+0x54] + 0x3E8, the halfword at [S+0x3C], 0x10) (all read after the first call); the halfword at [S+0x3C] (the pointer read again) = (that + p) & 0xFFF. Then when the halfword
 *     S+0x38 is 0, |(s16)y| < 0x20 and |(s16)p| < 0x10: O+0xA = 3 and the halfword S+4 = St05_turn_shoot_delays[the byte O+3].
 *   - 3: the pitch turn and angle update as in 2 (no yaw); then, when the word St05_shooting_turn_kind equals the byte O+3, S+0x38 is 0 and the word O+0x80 is not above 0xC7FFFF (unsigned): q = Pool_take_class60_actor(); the word
 *     S+0x50 = q; q != 0: the byte q+0 = 1, q+2 = 0x2E, q+3 = 0x40 (S+0x3A == 3) or 0x41, the halfword q+0x64 = O+0x56, q+0x66 = ([S+0x3C] halfword + 0x400) & 0xFFF, the 8 bytes at q+0x14 = the 8 bytes at
 *     O + 8 * [S+0x3A] + 0x180 (both loaded before either is stored), the words q+0x1C / 0x20 / 0x24 = the halfwords q+0x14 / 0x16 / 0x18 << 16 (each read back from memory, q read again from S+0x50 each time),
 *     the halfword S+0x38 = 5 (before the call), Sound_queue_command_at(0xE3, O + 0x14). Then the halfword S+4 (lh): nonzero: minus 1, done; zero: St05_shooting_turn_kind == the byte O+3: O+0xA + 1 and S+4 = 0x1E; else the halfword S+0 | 1 and
 *     the byte O+0xF & 0xFE.
 *   - 4: S+4 = S+4 - 1 (halfword); when the new halfword is negative: the halfword S+0 | 1; St05_shooting_turn_kind = (St05_shooting_turn_kind + 1) % 3 (the signed remainder, from the compiler's multiply by 0x55555556); the byte O+0xF & 0xFE.
 *
 * Two kinds of expectation. (1) `model()`: the asm's loads and stores one by one in its order on a shadow of the whole RAM. (2) a literal table of the transitions of the step byte (state, results of the turns) as
 * numbers. The five callees are recording doubles (the callee, its arguments as PS1 addresses, a snapshot of the object, the player pointer, the flag words) whose results come from the case and which then WRITE into
 * the object (the vector index and angle pointer, the player pointer, the counters, the heading, the flag bytes, the targets of the first state): an early read, a cached pointer or a store on the wrong side of a
 * call is seen. The shot record is placed apart or aimed over the sub-record, the object and the vector it copies (the stores into it change what a later load of the original reads). After the call the whole
 * RAM is compared with the shadow, and so is the whole scratchpad (a case fills it with a pattern of its own and puts it back as found). The turn doubles also record the 8 bytes each vector
 * argument points at, read at the call (a player's +0x14 / +0x3E8, the alternate player, the object's vectors). Controls that must fail: model-only mutants (a wrong constant, bit, width or sign, a read moved across a call or a store, a missing or doubled call, a cached pointer), a stray store, a production write to the scratchpad
 * (near and far offsets, during a call) and a consumed coordinate of either vector changed only for the duration of one turn call. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "stgturn.h"
#include "stgqueue.h"
#include "actorhelpers.h"
#include "ovl/stgrec.h"
#include "ovl/st05obj.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t u64;

void st05__Stg_turn_shoot_substate(StgRec *obj);

/* the target has the production type (include/ovl/st05obj.h) and the dispatch type of the sub-state table St05_chase_substate_handlers */
_Static_assert(FT_SAME_TYPE(st05__Stg_turn_shoot_substate, Stg_turn_shoot_substate), "st05__Stg_turn_shoot_substate vs Stg_turn_shoot_substate");
_Static_assert(FT_SAME_TYPE(st05__Stg_turn_shoot_substate, StgFn), "st05__Stg_turn_shoot_substate vs StgFn");

/* the new generic doubles of this test: the pitch turn and the model-block (Chase_reset) routine */
#define O_OBJ 0x001F0000u
#define O_SUB (O_OBJ + 0x328u)
#define O_PLAYER 0x000B51B0u
#define O_REC2 0x001F3000u /* a second "player" record */
#define O_T0 0x001F1000u
#define O_T1 0x001F1100u
#define O_T2 0x001F1200u
#define O_SHOT 0x001F2000u
#define O_TAB 0x001313D4u
#define O_D24 0x00138024u
#define O_PA0 0x001380A0u
#define O_PA4 0x001380A4u
#define O_PA8 0x001380A8u
#define PS1K(o) (PS1_KSEG0_BASE + (u32)(o))
#define OBJSZ 0x580u

static const struct {
    u32 lo, len;
} WIN[] = {
    {O_OBJ, 0x600u},          /* the object and its sub-record */
    {O_T0, 0x40u},            /* the three targets of the first state (the same object may be all three) */
    {O_T1, 0x40u},
    {O_T2, 0x40u},
    {O_SHOT, 0x600u},         /* the shot record */
    {O_PLAYER, 0x410u},       /* the player's record: +0x14 and +0x3E8 */
    {O_REC2, 0x410u},         /* a second record the player pointer can be moved to */
    {0x001313D0u, 0x110u},    /* St05_turn_shoot_delays */
    {0x00138020u, 0x90u},     /* St05_shooting_turn_kind and St05_paired_companions.. */
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))
#define SNAPSZ (OBJSZ + 0x10 + 0x10 + 0x10)

static u8 shadow[PS1_RAM_SIZE];
static u8 keep[PS1_RAM_SIZE];

static void wr16(u8 *img, u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(img + off, &h, 2);
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static void copy_win(u8 *dst, const u8 *src) {
    unsigned i;

    for (i = 0; i < NWIN; i++)
        memcpy(dst + WIN[i].lo, src + WIN[i].lo, WIN[i].len);
}
static void snap_win(u8 *dst, const u8 *src) {
    memcpy(dst, src + O_OBJ, OBJSZ);
    memcpy(dst + OBJSZ, src + O_PLAYER, 0x10);
    memcpy(dst + OBJSZ + 0x10, src + 0x138020, 0x10);
    memcpy(dst + OBJSZ + 0x20, src + 0x1380A0, 0x10);
}

enum { K_36470 = 1, K_BEC, K_CA4, K_31518, K_SND };
static int is_turn(int kind) {
    return kind == K_BEC || kind == K_CA4;
}

typedef struct {
    u32 tag, state;
    u32 mode; /* 0: the shot apart; else the aimed placement */
} Case;

static unsigned g_wrong; /* the model-only controls: 0 = the asm */
static const Case *cur;

typedef struct {
    int kind;
    u32 a, b, c, d;
    u8 snap[SNAPSZ];
    u8 vec[2][8]; /* the 8 bytes each vector argument (a, b) of a turn call points at, read at the call: the coordinates the real callee consumes (a player's +0x14 / +0x3E8, the alternate player, the object's vectors) */
} Event;
#define MAXEV 8
static Event got[MAXEV], mod[MAXEV];
static int ngot, nmod;
static int snapshot_on;
static int ctrl_vec, ctrl_call, ctrl_hit; /* the vector control: 0 off, 1 vector a, 2 vector b of the call number ctrl_call */
static u32 ctrl_at;
static int sp_inject = -1; /* the scratchpad control: the offset a production-side write flips during the call, -1 off */

/* 8 bytes at a PS1 KSEG0 address of an image (zero outside the RAM: a flawed model's stray pointer is a difference, not a test error) */
static void read_vec(u8 *dst, const u8 *img, u32 addr) {
    if (addr >= PS1_KSEG0_BASE && addr - PS1_KSEG0_BASE <= PS1_RAM_SIZE - 8u)
        memcpy(dst, img + (addr - PS1_KSEG0_BASE), 8);
    else
        memset(dst, 0, 8);
}
static void snap_vecs(Event *e, const u8 *img) {
    if (is_turn(e->kind)) {
        read_vec(e->vec[0], img, e->a);
        read_vec(e->vec[1], img, e->b);
    } else {
        memset(e->vec, 0, sizeof e->vec);
    }
}

static u32 hash(u32 tag, int kind, int idx) {
    u32 h = (tag * 2654435761u) ^ ((u32)kind * 0x9E3779B9u) ^ ((u32)(idx + 1) * 0x85EBCA6Bu);

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return h;
}

/* the results of the turns: biased to the edges of the tests |v| < 0x20 and |v| < 0x10 and of the sign of the first turn */
static const s32 YAWS[] = {0, 1, -1, 0x1F, 0x20, 0x21, -0x1F, -0x20, -0x21, 0x7FFF, 0x8000, -0x8000, 0x10000, 0x10005, -0x10000, 5, -5, 0x12345, 0x7FFFFFFF, INT32_MIN};
static const s32 PITS[] = {0, 1, -1, 0xF, 0x10, 0x11, -0xF, -0x10, -0x11, 0x7FFF, 0x8000, -0x8000, 0x10000, 0x10003, -0x10000, 3, -3, 0xFFF, 0x1000, 0x1001};
#define N(a) ((unsigned)(sizeof(a) / sizeof(a[0])))

static s32 result(int kind, int idx) {
    u32 h = hash(cur->tag, kind, idx + 100);

    if (kind == K_BEC)
        return YAWS[h % N(YAWS)];
    return PITS[h % N(PITS)];
}

/* what a callee does to the memory after it has recorded its call: new values for the vector index, the angle pointer, the player pointer, the counters, the heading, the shot pointer and the target bytes */
static void effect(u8 *img, int kind, int idx) {
    u32 h = hash(cur->tag, kind, idx), sel = h & 0xFF;
    static const u32 PTRS[] = {O_SUB + 0x40, O_SUB + 0x42, O_SUB + 0x44, O_OBJ + 0x100, O_OBJ + 0x300};

    if (kind == K_SND && (cur->mode & 0x100)) {
        wr16(img, O_SUB + 0x38, 0);
        return;
    }
    if (sel < 80) {
        /* none */
    } else if (sel < 120) {
        wr16(img, O_SUB + 0x3A, (h >> 8) % 8);
    } else if (sel < 150) {
        wr32(img, O_SUB + 0x3C, PS1K(PTRS[(h >> 8) % 5]));
    } else if (sel < 175) {
        wr32(img, O_SUB + 0x54, PS1K((h >> 8) & 1 ? O_PLAYER : O_REC2));
    } else if (sel < 200) {
        wr16(img, O_SUB + 0x38, (h >> 8) & 3 ? (h >> 12) & 7 : 0);
    } else if (sel < 220) {
        wr16(img, O_SUB + 4, (h >> 8) % 5 ? (u32)(((h >> 12) & 3) - 1) : 0x7FFF);
    } else if (sel < 240) {
        wr16(img, O_OBJ + 0x56, h >> 8);
    } else {
        wr16(img, O_SUB + 0, h >> 8);
        img[O_OBJ + 0xF] = (u8)(h >> 16);
        wr32(img, O_PA0, PS1K((h >> 24) & 1 ? O_T1 : O_T2));
    }
}

static void model_event(u8 *img, int kind, u32 a, u32 b, u32 c, u32 d) {
    Event *e = &mod[nmod];

    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    e->d = d;
    if (snapshot_on) {
        snap_win(e->snap, img);
        snap_vecs(e, img);
    }
    effect(img, kind, nmod);
    nmod++;
}

static u32 ps1addr(const void *host) {
    if (host == NULL)
        return 0;
    return PS1_KSEG0_BASE + (u32)((const u8 *)host - ps1ram);
}

static void record_got(int kind, u32 a, u32 b, u32 c, u32 d) {
    Event *e;

    if (ngot >= MAXEV)
        return;
    e = &got[ngot];
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    e->d = d;
    if (ctrl_vec != 0 && ngot == ctrl_call && is_turn(kind)) {
        ctrl_at = (ctrl_vec == 1 ? a : b) - PS1_KSEG0_BASE;
        ps1ram[ctrl_at] ^= 0x40; /* a consumed coordinate changes only for the duration of this call */
        ctrl_hit++;
    }
    if (snapshot_on) {
        snap_win(e->snap, ps1ram);
        snap_vecs(e, ps1ram);
    }
    if (ctrl_vec != 0 && ngot == ctrl_call && is_turn(kind))
        ps1ram[ctrl_at] ^= 0x40; /* ... and is back before the double returns */
    if (sp_inject >= 0 && ngot == 0)
        g_scratch[sp_inject] ^= 0x5A; /* the scratchpad control: a production write (the first call stands in for the function's own store) */
    effect(ps1ram, kind, ngot);
    ngot++;
}

static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    s32 r = result(K_BEC, ngot);

    record_got(K_BEC, ps1addr(a), ps1addr(b), (u32)(u16)base, (u32)(u16)lim);
    return r;
}
static long long gen_hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_CA4) {
        s32 r = result(K_CA4, ngot);

        record_got(K_CA4, ps1addr((const void *)(intptr_t)a), ps1addr((const void *)(intptr_t)b), (u32)c & 0xFFFF, (u32)c >> 16);
        return r;
    }
    if (kind == FTG_36470) {
        record_got(K_36470, ps1addr((const void *)(intptr_t)a), 0, 0, 0);
        return 0;
    }
    return 0;
}
static u32 shot_addr(void);
static u8 *h_alloc(void) {
    u32 a = shot_addr();

    record_got(K_31518, 0, 0, 0, 0);
    return a == 0 ? NULL : ps1ram + (a - PS1_KSEG0_BASE);
}
static void h_snd(s16 id, void *pos) {
    record_got(K_SND, (u32)(u16)id, ps1addr(pos), 0, 0);
}

/* the model's memory */
static u8 *mram;
static int mbad;
static u8 mjunk[8];
static u8 *mp(u32 a, u32 n) {
    if (a >= PS1_KSEG0_BASE && a - PS1_KSEG0_BASE <= PS1_RAM_SIZE - n)
        return mram + (a - PS1_KSEG0_BASE);
    mbad = 1;
    memset(mjunk, 0, sizeof mjunk);
    return mjunk;
}
static u32 lbu(u32 a) {
    return *mp(a, 1);
}
static u32 lhu(u32 a) {
    u16 v;
    memcpy(&v, mp(a, 2), 2);
    return v;
}
static s32 lh(u32 a) {
    return (s16)lhu(a);
}
static u32 lw(u32 a) {
    u32 v;
    memcpy(&v, mp(a, 4), 4);
    return v;
}
static void sb(u32 a, u32 v) {
    *mp(a, 1) = (u8)v;
}
static void sh(u32 a, u32 v) {
    u16 h = (u16)v;
    memcpy(mp(a, 2), &h, 2);
}
static void sw(u32 a, u32 v) {
    memcpy(mp(a, 4), &v, 4);
}

#define OA PS1K(O_OBJ)
#define SA PS1K(O_SUB)
/* the pointer at S+0x50 read again: the stores through it may have changed it (a shot that overlaps the pointer); a pointer that is not a word address is outside the game's domain (the original's
 * halfword and word accesses would trap, and the C reads the record through it: pc-san), so the case is skipped like one that left RAM */
static u32 lq(void) {
    u32 v = lw(SA + 0x50);

    if (v & 3) {
        mbad = 1;
        return 0xFFFFFFFFu; /* the later accesses go to the junk bytes: the skipped case leaves no stores in the shadow RAM */
    }
    return v;
}

/* the angle pointer at S+0x3C (halfword accesses): the same for an odd one */
static u32 la(void) {
    u32 v = lw(SA + 0x3C);

    if (v & 1) {
        mbad = 1;
        return 0xFFFFFFFFu;
    }
    return v;
}

static u32 shot_of_case; /* what Pool_take_class60_actor returns in this case (PS1 address, 0 = none) */
static u32 shot_addr(void) {
    return shot_of_case;
}

static int abs_lt(s32 v, s32 lim) {
    return v >= 0 ? v < lim : -v < lim;
}

/* the pitch turn and the angle update of states 2 and 3 */
static s32 pitch_turn(u8 *img) {
    u32 idx = (u32)lh(SA + 0x3A);
    u32 ang = la();
    u32 tgt = lw(SA + 0x54) + (g_wrong == 20 ? 0x3E0u : 0x3E8u);
    u32 base = (u32)lh(ang);
    s32 p;

    model_event(img, K_CA4, OA + idx * 8 + 0x180, tgt, base & 0xFFFF, g_wrong == 21 ? 0x20 : 0x10);
    p = result(K_CA4, nmod - 1);
    ang = la();
    sh(ang, (lhu(ang) + (u32)p + (g_wrong == 23 ? 1u : 0u)) & (g_wrong == 22 ? 0xFFFFu : 0xFFFu));
    return p;
}

/* the asm on a shadow image */
static void asm_model(u8 *img) {
    u32 st, v, q, q0 = 0, i;
    s32 r, y, p;

    mram = img;
    mbad = 0;
    nmod = 0;
    if (g_wrong != 1)
        sw(SA + 0x54, PS1K(O_PLAYER));
    st = lbu(OA + 0xA);
    if (st >= 5) {
        if (g_wrong == 2)
            sw(SA + 0x54, 0);
        return;
    }
    switch (st) {
    case 0:
        sb(OA + 0xA, g_wrong == 3 ? 2 : 1);
        sh(SA + 8, 0);
        if (g_wrong == 4) {
            model_event(img, K_36470, SA + 0x24, 0, 0, 0);
            sh(SA, lhu(SA) | 4);
        } else {
            sh(SA, lhu(SA) | (g_wrong == 5 ? 8 : 4));
            model_event(img, K_36470, SA + 0x24, 0, 0, 0);
        }
        sh(SA + 6, g_wrong == 6 ? 0x5B : 0x5A);
        for (i = 0; i < 3; i++) {
            v = lw(PS1K(O_PA0 + 4 * i));
            if (g_wrong == 7 && i == 2)
                continue;
            sb(v + 0xF, lbu(v + 0xF) | (g_wrong == 8 ? 2 : 1));
        }
        /* fallthrough */
    case 1:
        model_event(img, K_BEC, OA + 0x14, lw(SA + 0x54) + 0x14, lhu(OA + 0x56), g_wrong == 9 ? 0x400 : 0x800);
        r = result(K_BEC, nmod - 1);
        if (g_wrong == 10 ? r > 0 : r >= 0) {
            sh(SA + 0x3A, 5);
            v = SA + 0x42;
        } else {
            sh(SA + 0x3A, 3);
            v = SA + 0x40;
        }
        if (g_wrong == 11)
            v = SA + 0x44;
        sw(SA + 0x3C, v);
        sb(OA + 0xA, 2);
        /* fallthrough */
    case 2:
        v = (u32)lh(SA + 0x3A);
        model_event(img, K_BEC, OA + v * 8 + 0x180, lw(SA + 0x54) + 0x3E8, lhu(OA + 0x56), g_wrong == 12 ? 0x40 : 0x20);
        y = result(K_BEC, nmod - 1);
        sh(OA + 0x56, (lhu(OA + 0x56) + (u32)y) & (g_wrong == 13 ? 0x7FFu : 0xFFFu));
        p = pitch_turn(img);
        if (lh(SA + 0x38) == (g_wrong == 14 ? 1 : 0)) {
            s32 ys = g_wrong == 15 ? y : (s16)y, ps = g_wrong == 16 ? p : (s16)p;

            if (abs_lt(ys, g_wrong == 17 ? 0x21 : 0x20) && abs_lt(ps, g_wrong == 18 ? 0x11 : 0x10)) {
                sb(OA + 0xA, 3);
                sh(SA + 4, lbu(PS1K(O_TAB) + lbu(OA + 3)) + (g_wrong == 19 ? 1 : 0));
            }
        }
        break;
    case 3:
        p = pitch_turn(img);
        (void)p;
        if (lw(PS1K(O_D24)) == lbu(OA + 3) && lh(SA + 0x38) == 0 && !(0xC7FFFFu < lw(OA + 0x80))) {
            q = shot_addr();
            q0 = q;
            model_event(img, K_31518, 0, 0, 0, 0);
            sw(SA + 0x50, q);
            if (q != 0) {
                u32 a0, a1;

                sb(q + 0, 1);
                q = g_wrong == 24 ? q0 : lq();
                sb(q + 2, g_wrong == 25 ? 0x2F : 0x2E);
                v = (u32)lh(SA + 0x3A);
                q = g_wrong == 24 ? q0 : lq();
                sb(q + 3, (g_wrong == 26 ? v == 5 : v == 3) ? 0x40 : 0x41);
                q = g_wrong == 24 ? q0 : lq();
                sh(q + 0x64, lhu(OA + 0x56));
                v = la();
                v = lhu(v);
                q = g_wrong == 24 ? q0 : lq();
                sh(q + 0x66, (v + (g_wrong == 27 ? 0x401 : 0x400)) & 0xFFF);
                v = (u32)lh(SA + 0x3A);
                q = g_wrong == 24 ? q0 : lq();
                a0 = lw(OA + v * 8 + 0x180);
                a1 = lw(OA + v * 8 + 0x184);
                sw(q + 0x14, a0);
                if (g_wrong == 28)
                    a1 = lw(OA + v * 8 + 0x184); /* the second word loaded after the first store */
                sw(q + 0x18, g_wrong == 29 ? a0 : a1);
                q = g_wrong == 24 ? q0 : lq();
                sw(q + 0x1C, (u32)lh(q + 0x14) << 16);
                q = g_wrong == 24 ? q0 : lq();
                sw(q + 0x20, (u32)lh(q + (g_wrong == 30 ? 0x14 : 0x16)) << 16);
                q = g_wrong == 24 ? q0 : lq();
                sw(q + 0x24, (u32)lh(q + 0x18) << 16);
                if (g_wrong == 31) {
                    model_event(img, K_SND, 0xE3, OA + 0x14, 0, 0);
                    sh(SA + 0x38, 5); /* the store on the wrong side of the call */
                } else {
                    sh(SA + 0x38, g_wrong == 32 ? 4 : 5);
                    model_event(img, K_SND, g_wrong == 33 ? 0xE2 : 0xE3, OA + 0x14, 0, 0);
                }
            }
        }
        v = (u32)lh(SA + 4);
        if (v != 0) {
            sh(SA + 4, v - (g_wrong == 34 ? 2 : 1));
            break;
        }
        if (lw(PS1K(O_D24)) == lbu(OA + 3)) {
            sb(OA + 0xA, lbu(OA + 0xA) + 1);
            sh(SA + 4, g_wrong == 35 ? 0x1F : 0x1E);
            break;
        }
        sh(SA, lhu(SA) | 1);
        sb(OA + 0xF, lbu(OA + 0xF) & (g_wrong == 36 ? 0xFDu : 0xFEu));
        break;
    case 4:
        sh(SA + 4, lhu(SA + 4) - 1);
        if (g_wrong == 37 ? lh(SA + 4) <= 0 : lh(SA + 4) >= 0)
            break;
        {
            s32 a = (s32)lw(PS1K(O_D24)) + 1;
            int64_t prod = (int64_t)a * 0x55555556LL;
            s32 hi = (s32)(prod >> 32), qq = hi - (a >> 31);
            s32 rem = a - (qq * 2 + qq);

            sh(SA, lhu(SA) | (g_wrong == 38 ? 2 : 1));
            sw(PS1K(O_D24), g_wrong == 39 ? (u32)(a % 4) : (u32)rem);
            sb(OA + 0xF, lbu(OA + 0xF) & 0xFE);
        }
        break;
    }
    if (g_wrong == 40 && st == 4)
        sb(OA + 0xF, lbu(OA + 0xF) | 1);
}

static u32 rng_state;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static const u32 AIM[] = {0x300, 0x310, 0x314, 0x318, 0x330, 0x344, 0x348, 0x34C, 0x350, 0x3A0, 0x0C0, 0x040, 0x100, 0x160, 0x2D0, 0x1A0, 0x188, 0x198, 0x180, 0x19C, 0x190};

static void fill(const Case *c) {
    unsigned i;
    u32 j, r;
    static const s16 H4[] = {0, 1, 2, -1, 0x7FFF, -0x8000, 0x1E, 5};
    static const u32 D24S[] = {0, 1, 2, 3, 0xFFFFFFFFu, 0x7FFFFFFFu, 5, 0x100};

    rng_state = 0x9E3779B9u ^ (c->tag * 0x85EBCA6Bu) ^ 1u;
    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            ps1ram[WIN[i].lo + j] = (u8)(rnd() >> 11);
    ps1ram[O_OBJ + 0xA] = (u8)c->state;
    r = rnd();
    wr32(ps1ram, O_SUB + 0x54, PS1K(O_REC2)); /* the function overwrites it first (the player's record) */
    wr16(ps1ram, O_SUB + 0x3A, (r & 3) == 0 ? 3 : (r & 3) == 1 ? 5 : (r & 3) == 2 ? 0 : (u32)((s32)((r >> 4) & 7) - 2));
    wr32(ps1ram, O_SUB + 0x3C, PS1K((r >> 8) & 1 ? O_SUB + 0x40 : O_SUB + 0x42));
    wr16(ps1ram, O_SUB + 0x38, (r >> 9) & 3 ? 0 : 5);
    wr16(ps1ram, O_SUB + 4, (u16)H4[(r >> 12) % 8]);
    r = rnd();
    wr32(ps1ram, O_OBJ + 0x80, (r & 3) == 0 ? 0xC7FFFFu : (r & 3) == 1 ? 0xC80000u : (r & 3) == 2 ? 0 : (r >> 4));
    wr32(ps1ram, O_D24, D24S[(r >> 8) % 8]);
    ps1ram[O_OBJ + 3] = (u8)((r >> 12) & 1 ? (r >> 16) & 3 : (r >> 16));
    if ((r >> 20) & 1)
        wr32(ps1ram, O_D24, ps1ram[O_OBJ + 3]); /* equal to the byte +3: the shooting branch */
    r = rnd();
    /* the targets of the first state: three separate records, or the same, or the object */
    wr32(ps1ram, O_PA0, PS1K(O_T0));
    wr32(ps1ram, O_PA4, PS1K((r & 3) == 0 ? O_T0 : (r & 3) == 1 ? O_OBJ : O_T1));
    wr32(ps1ram, O_PA8, PS1K((r & 12) == 0 ? O_T0 : (r & 12) == 4 ? O_T1 : O_T2));
    /* the shot: none, apart, or aimed over the object's sub-record, the heading, the vector it copies and the pointer itself */
    r = rnd();
    if (c->mode == 0)
        shot_of_case = (r & 7) == 0 ? 0 : PS1K(O_SHOT);
    else
        shot_of_case = PS1K(O_OBJ + AIM[(r >> 3) % 21]);
    if (c->mode & 0x100)
        shot_of_case = PS1K(O_SHOT);
}

/* the scratchpad: the function and its callees (the doubles) never touch it, so a case fills the whole 8 KiB with a pattern of its own, compares all of it after the production call
 * and puts the scratchpad back as the test found it (on every path: a difference, a skipped case, a control) */
static u8 sp_true[PS1_SCRATCH_SIZE];
static u8 sp_pat[PS1_SCRATCH_SIZE];
static void sp_fill(u32 tag) {
    u32 x = tag * 0x9E3779B1u ^ 0x5CA7C4Du, i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        sp_pat[i] = (u8)(x >> 9);
    }
    memcpy(g_scratch, sp_pat, PS1_SCRATCH_SIZE);
}
static u32 sp_find(void) { /* 0 equal, else the first differing offset + 1 */
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i++)
        if (g_scratch[i] != sp_pat[i])
            return i + 1;
    return 0;
}
static void sp_restore(void) {
    memcpy(g_scratch, sp_true, PS1_SCRATCH_SIZE);
}

static int run_case(const Case *c, int controls) {
    u32 bad = 0, spd;
    int ok = 1, k;

    cur = c;
    fill(c);
    copy_win(shadow, ps1ram);
    snapshot_on = 1;
    asm_model(shadow);
    if (mbad)
        return -1;

    ngot = 0;
    sp_fill(c->tag);
    ft_gen_hook = gen_hook;
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Pool_take_class60_actor = h_alloc;
    ft_hook_Sound_queue_command_at = h_snd;
    st05__Stg_turn_shoot_substate((StgRec *)(ps1ram + O_OBJ));
    ft_gen_hook = NULL;
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Pool_take_class60_actor = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    spd = sp_find();
    sp_restore();

    if (spd != 0) {
        ok = 0;
        if (!controls)
            fprintf(stderr, "st05 Stg_turn_shoot_substate: case %u: the scratchpad differs at 0x%X\n", c->tag, spd - 1);
    }
    if (memcmp(ps1ram, shadow, PS1_RAM_SIZE) != 0) {
        for (bad = 0; ps1ram[bad] == shadow[bad]; bad++)
            ;
        ok = 0;
    }
    if (ngot != nmod)
        ok = 0;
    for (k = 0; ok && k < nmod; k++)
        if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || got[k].d != mod[k].d || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0 || memcmp(got[k].vec, mod[k].vec, sizeof got[k].vec) != 0)
            ok = 0;
    if (!ok && !controls)
        fprintf(stderr, "st05 Stg_turn_shoot_substate: case %u (state %u mode 0x%X): 0x%X: got 0x%02X want 0x%02X, calls %d want %d\n", c->tag, c->state, c->mode, bad, ps1ram[bad], shadow[bad], ngot, nmod);
    return ok;
}

#define MAXCASE 30000
static Case cases[MAXCASE];
static unsigned ncase;

static void add(u32 state, u32 mode) {
    Case *c = &cases[ncase];

    c->state = state;
    c->mode = mode;
    c->tag = ++ncase;
}

void functest_st05_Stg_turn_shoot_substate(void) {
    unsigned i, w, s, bad = 0, skipped = 0, per[8] = {0};
    int r, k;

    memcpy(shadow, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_true, g_scratch, PS1_SCRATCH_SIZE);
    for (s = 0; s < 8; s++)
        for (i = 0; i < 700; i++)
            add(s, s == 3 && i >= 350 ? 1 : 0);
    for (i = 0; i < 400; i++)
        add(3, 1);
    for (i = 0; i < 200; i++)
        add(3, 0x100);
    FT_CHECK(ncase <= MAXCASE);

    copy_win(keep, ps1ram);
    for (w = 1; w <= 40; w++) {
        unsigned rejected = 0;

        for (i = 0; i < ncase && !rejected; i++) {
            g_wrong = w;
            if (run_case(&cases[i], 1) == 0)
                rejected++;
            g_wrong = 0;
            copy_win(ps1ram, keep);
        }
        if (rejected == 0)
            fprintf(stderr, "st05 Stg_turn_shoot_substate: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }
    /* the vector controls: a coordinate the real callee consumes (a player's +0x14 / +0x3E8, the alternate player, the object's vectors) is changed only for the duration of one turn call and
     * is back when the double returns, so the final RAM comparison cannot see it; the call-time record must. Every call of every state-0 case (BEC, BEC, CA4 are the calls 1, 2, 3 after the
     * model-block call 0), both vector arguments each */
    for (ctrl_call = 1; ctrl_call <= 3; ctrl_call++) {
        for (ctrl_vec = 1; ctrl_vec <= 2; ctrl_vec++) {
            unsigned tried = 0, caught = 0;

            for (i = 0; i < ncase; i++) {
                if (cases[i].state != 0)
                    continue;
                ctrl_hit = 0;
                r = run_case(&cases[i], 1);
                copy_win(ps1ram, keep);
                if (r < 0 || ctrl_hit == 0)
                    continue;
                tried++;
                if (r == 0)
                    caught++;
            }
            if (tried == 0 || caught != tried)
                fprintf(stderr, "st05 Stg_turn_shoot_substate: the vector control (call %d, vector %d) caught %u of %u\n", ctrl_call, ctrl_vec, caught, tried);
            FT_CHECK(tried >= 100 && caught == tried);
        }
    }
    ctrl_vec = 0;
    /* the scratchpad controls: a production-side write during the call, near the first words the stage code uses (0x0, 0x58, 0x60, 0x70) and far (0x1F00, 0x1FFF), must be seen; a state-1 case
     * has calls to carry it */
    for (k = 0; k < 6; k++) {
        static const int OFFS[] = {0x0, 0x58, 0x60, 0x70, 0x1F00, 0x1FFF};
        unsigned tried = 0, caught = 0;

        sp_inject = OFFS[k];
        for (i = 0; i < ncase; i++) {
            if (cases[i].state != 1)
                continue;
            r = run_case(&cases[i], 1);
            copy_win(ps1ram, keep);
            if (r < 0)
                continue;
            tried++;
            if (r == 0)
                caught++;
        }
        if (tried == 0 || caught != tried)
            fprintf(stderr, "st05 Stg_turn_shoot_substate: the scratchpad control 0x%X caught %u of %u\n", OFFS[k], caught, tried);
        FT_CHECK(tried >= 100 && caught == tried);
    }
    sp_inject = -1;
    /* the collateral-store control */
    cur = &cases[7];
    fill(&cases[7]);
    copy_win(shadow, ps1ram);
    snapshot_on = 0;
    asm_model(shadow);
    FT_CHECK(!mbad);
    ngot = 0;
    sp_fill(0x7777u);
    ft_gen_hook = gen_hook;
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Pool_take_class60_actor = h_alloc;
    ft_hook_Sound_queue_command_at = h_snd;
    st05__Stg_turn_shoot_substate((StgRec *)(ps1ram + O_OBJ));
    ft_gen_hook = NULL;
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Pool_take_class60_actor = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    FT_CHECK(memcmp(ps1ram, shadow, PS1_RAM_SIZE) == 0);
    FT_CHECK(sp_find() == 0);
    g_scratch[0x1FFF] ^= 0x10; /* the controls of the whole-scratchpad comparison itself */
    FT_CHECK(sp_find() == 0x1FFFu + 1u);
    g_scratch[0x1FFF] ^= 0x10;
    g_scratch[0] ^= 0x10;
    FT_CHECK(sp_find() == 1u);
    g_scratch[0] ^= 0x10;
    sp_restore();
    ps1ram[0x1F8000] ^= 0x10;
    FT_CHECK(memcmp(ps1ram, shadow, PS1_RAM_SIZE) != 0);
    ps1ram[0x1F8000] ^= 0x10;
    copy_win(ps1ram, keep);

    for (i = 0; i < ncase; i++) {
        int r = run_case(&cases[i], 0);

        copy_win(ps1ram, keep);
        if (r < 0) {
            skipped++;
            continue;
        }
        per[cases[i].state]++;
        if (r == 0)
            bad++;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(memcmp(g_scratch, sp_true, PS1_SCRATCH_SIZE) == 0); /* the scratchpad is back as the test found it */
    FT_CHECK(skipped * 4 < ncase);
    for (i = 0; i < 6; i++)
        FT_CHECK(per[i] >= 200);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "st05 Stg_turn_shoot_substate: %u cases, %u skipped\n", ncase, skipped);
}
