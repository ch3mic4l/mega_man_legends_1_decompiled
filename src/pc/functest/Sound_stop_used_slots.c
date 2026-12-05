/* Equivalence test of the FUNCTIONAL `Sound_stop_used_slots` (src/main/game_80017618.c): starts the sounds of the four 8-byte slots at Sound_player_slots. The
 * production body runs (the wrapper of wraps.c has no hook set); its two library calls go to the recording hook ft_hook_sndmix (FUNCTEST_FIXED_WRAPS),
 * which logs each call in order with its arguments.
 * The expectation comes from the original asm (Sound_stop_used_slots.s of the matching build's split), read instruction by instruction: a loop that is
 * tested at its bottom (`slti 4`) over four slots, s2 at the slot and s0 at slot + 4, both stepped by 8:
 *
 *   lh a0, 0(s2); li -1; beq -> next        the access number, a signed halfword: -1 skips the slot
 *   lb v0, -2(s0); li -1; beq -> next        the mode, the signed byte at slot + 2: -1 (0xFF) skips the slot
 *   bnez mode -> play; else jal func_80070114(a0)          mode 0
 *   play: lbu a1, 0(s0); jal _SsSndPlay_8007013c(a0, a1)   any other mode (also 0x80..0xFE and 0x01..0x7F): the sequence byte at slot + 4
 *
 * Nothing else is read or written: the bytes around the slots must be as they were. Two independent expectations per case, neither calling the C:
 * (1) `by_slot()`, written from the description above slot by slot; (2) `by_asm()`, the asm's two pointers and its counter walked in the asm's
 * branch order. Synthetic data in `ps1ram`: every byte of the window random, then the fields each case sets. The call log must be the predicted one
 * (order, kinds, arguments, the halfword sign-extended and the sequence byte zero-extended) and the window must be unchanged. Coverage: all four
 * slots start sounds, each skip reason and each mode kind is hit in each slot, and negative controls (a perturbed prediction, a three-slot
 * prediction) must be reported as different, so the comparison is not vacuous. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Sound_stop_used_slots(void);

#define SLOTS 0x00098AF8u /* Sound_player_slots, four 8-byte slots */
#define WIN_LO (SLOTS - 8u)

/* one slot as the asm reads it: the access halfword at +0, the mode byte at +2, the sequence byte at +4 */
typedef struct {
    s16 acc;
    u8 mode;
    u8 pad3;
    u8 seq;
    u8 pad5[3];
} Slot;

/* eight bytes before the slots, the 32 of them, eight after; s[1..4] are the slots */
typedef struct {
    Slot s[6];
} Win;

#define WIN_LEN sizeof(Win)

typedef struct {
    int kind; /* FTS_70114 or FTS_SNDPLAY */
    s32 a, b;
} Call;

typedef struct {
    int n;
    Call c[8];
} Log;

static Log got;
static u32 rng = 0x01B33CA5u;

static u32 rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

static void hook(int kind, s32 a, s32 b, s32 c, s32 d) {
    FT_CHECK(c == 0 && d == 0);
    if (got.n < 8) {
        got.c[got.n].kind = kind;
        got.c[got.n].a = a;
        got.c[got.n].b = b;
    }
    got.n++;
}

static void add(Log *l, int kind, s32 a, s32 b) {
    l->c[l->n].kind = kind;
    l->c[l->n].a = a;
    l->c[l->n].b = b;
    l->n++;
}

static int same(const Log *x, const Log *y) {
    int i;

    if (x->n != y->n || x->n > 8) {
        return 0;
    }
    for (i = 0; i < x->n; i++) {
        if (x->c[i].kind != y->c[i].kind || x->c[i].a != y->c[i].a || x->c[i].b != y->c[i].b) {
            return 0;
        }
    }
    return 1;
}

/* (1) by construction: slot by slot from the description */
static Log by_slot(const Win *w) {
    Log l;
    int s;

    l.n = 0;
    for (s = 1; s <= 4; s++) {
        const Slot *p = &w->s[s];
        s16 acc = p->acc;
        s8 mode = (s8)p->mode;

        if (acc == -1 || mode == -1) {
            continue;
        }
        if (mode == 0) {
            add(&l, FTS_70114, acc, 0);
        } else {
            add(&l, FTS_SNDPLAY, acc, p->seq);
        }
    }
    return l;
}

/* (2) the asm: s2 at the slot (s0 = s2 + 4 steps with it), the counter tested at the bottom */
static Log by_asm(const Win *w) {
    Log l;
    const Slot *s2 = &w->s[1];
    int s1 = 0;

    l.n = 0;
    do {
        s32 a0 = s2->acc;                     /* lh a0, 0(s2) */
        s32 v0;

        if (a0 != -1) {
            v0 = (s8)s2->mode;                /* lb v0, -2(s0): slot + 2 */
            if (v0 != -1) {
                if (v0 != 0) {
                    add(&l, FTS_SNDPLAY, a0, s2->seq); /* lbu a1, 0(s0): slot + 4 */
                } else {
                    add(&l, FTS_70114, a0, 0);
                }
            }
        }
        s2++;
        s1++;
    } while (s1 < 4);
    return l;
}

static int ncases, nskip_acc[4], nskip_mode[4], nzero[4], nseq[4], nneg_acc, nhigh_mode;

static void run(const Win *img, int negative) {
    Win after;
    Log a, b;
    int s;

    memcpy(ps1ram + WIN_LO, img, WIN_LEN);
    got.n = 0;
    ft_hook_sndmix = hook;
    Sound_stop_used_slots();
    ft_hook_sndmix = NULL;
    memcpy(&after, ps1ram + WIN_LO, WIN_LEN);
    a = by_slot(img);
    b = by_asm(img);
    FT_CHECK(same(&a, &b));
    if (negative) {
        return;
    }
    FT_CHECK(same(&got, &a));
    FT_CHECK(memcmp(&after, img, WIN_LEN) == 0);
    ncases++;
    for (s = 1; s <= 4; s++) {
        const Slot *p = &img->s[s];
        s16 acc = p->acc;
        s8 mode = (s8)p->mode;

        if (acc == -1) {
            nskip_acc[s - 1]++;
        } else if (mode == -1) {
            nskip_mode[s - 1]++;
        } else if (mode == 0) {
            nzero[s - 1]++;
        } else {
            nseq[s - 1]++;
            nhigh_mode += (p->mode & 0x80) != 0;
        }
        nneg_acc += acc < -1;
    }
}

static void fill(Win *img) {
    u8 *b = (u8 *)img;
    u32 i;

    for (i = 0; i < WIN_LEN; i++) {
        b[i] = (u8)rnd();
    }
}

/* s is the slot number 0..3 */
static void set_slot(Win *img, int s, s16 acc, u8 mode, u8 seq) {
    Slot *p = &img->s[1 + s];

    p->acc = acc;
    p->mode = mode;
    p->seq = seq;
}

static void negative_controls(void) {
    Win img;
    Log want, l;
    int s;

    /* four sounds, one of each kind: a seq, a mode-0, a seq with a negative access, a seq */
    fill(&img);
    set_slot(&img, 0, 3, 1, 9);
    set_slot(&img, 1, 4, 0, 8);
    set_slot(&img, 2, -7, 0x80, 0xFE);
    set_slot(&img, 3, 0x1234, 0x7F, 0x55);
    want = by_slot(&img);
    FT_CHECK(want.n == 4);
    FT_CHECK(want.c[0].kind == FTS_SNDPLAY && want.c[0].a == 3 && want.c[0].b == 9);
    FT_CHECK(want.c[1].kind == FTS_70114 && want.c[1].a == 4);
    FT_CHECK(want.c[2].kind == FTS_SNDPLAY && want.c[2].a == -7 && want.c[2].b == 0xFE);
    FT_CHECK(want.c[3].kind == FTS_SNDPLAY && want.c[3].a == 0x1234 && want.c[3].b == 0x55);
    memcpy(ps1ram + WIN_LO, &img, WIN_LEN);
    got.n = 0;
    ft_hook_sndmix = hook;
    Sound_stop_used_slots();
    ft_hook_sndmix = NULL;
    FT_CHECK(same(&got, &want));
    /* a prediction that stops after three slots, one argument off, one call too many, one kind swapped: all different */
    l = want;
    l.n = 3;
    FT_CHECK(!same(&got, &l));
    l = want;
    l.c[3].b ^= 1;
    FT_CHECK(!same(&got, &l));
    l = want;
    l.c[1].a++;
    FT_CHECK(!same(&got, &l));
    l = want;
    l.c[0].kind = FTS_70114;
    FT_CHECK(!same(&got, &l));
    l = want;
    add(&l, FTS_70114, 0, 0);
    FT_CHECK(!same(&got, &l));
    for (s = 0; s < 4; s++) {
        /* only slot s starts a sound: a loop that skips it must be seen */
        fill(&img);
        set_slot(&img, 0, -1, 1, 1);
        set_slot(&img, 1, -1, 1, 1);
        set_slot(&img, 2, -1, 1, 1);
        set_slot(&img, 3, -1, 1, 1);
        set_slot(&img, s, (s16)(10 + s), 1, (u8)(20 + s));
        want = by_slot(&img);
        FT_CHECK(want.n == 1 && want.c[0].a == 10 + s && want.c[0].b == 20 + s);
        run(&img, 0);
    }
}

void functest_Sound_stop_used_slots(void) {
    static const s16 ACC[] = {-1, 0, 1, 7, 0x7FFF, -2, -0x8000, 0x1234, -0x1235};
    static const u8 MODE[] = {0xFF, 0, 1, 2, 0x7F, 0x80, 0xFE, 0x55};
    u8 saved[sizeof(Win)];
    Win img;
    u32 i, a, m, s;

    memcpy(saved, ps1ram + WIN_LO, WIN_LEN);
    negative_controls();
    /* every access x mode pair in every slot, the other slots holding a fixed sounding entry, the sequence byte random */
    for (s = 0; s < 4; s++) {
        for (a = 0; a < sizeof(ACC) / sizeof(ACC[0]); a++) {
            for (m = 0; m < sizeof(MODE); m++) {
                int o;

                fill(&img);
                for (o = 0; o < 4; o++) {
                    set_slot(&img, o, (s16)(100 + o), (u8)(1 + o), (u8)rnd());
                }
                set_slot(&img, (int)s, ACC[a], MODE[m], (u8)rnd());
                run(&img, 0);
            }
        }
    }
    /* all four slots at once over the same values (9 x 8 each: 9^4 x 8^4 would be too many, so the modes are walked together with a shift) */
    for (a = 0; a < 9u * 9u * 9u * 9u; a++) {
        u32 t = a;

        fill(&img);
        for (s = 0; s < 4; s++) {
            set_slot(&img, (int)s, ACC[t % 9u], MODE[(a / 7u + s * 3u) % sizeof(MODE)], (u8)rnd());
            t /= 9u;
        }
        run(&img, 0);
    }
    for (i = 0; i < 100000; i++) {
        fill(&img);
        for (s = 0; s < 4; s++) {
            if (rnd() & 1) {
                set_slot(&img, (int)s, (s16)((rnd() & 3) ? (s32)rnd() : -1), (u8)((rnd() & 3) ? (s32)rnd() : (rnd() & 1 ? 0xFF : 0)), (u8)rnd());
            }
        }
        run(&img, 0);
    }
    FT_CHECK(ncases > 100000);
    for (s = 0; s < 4; s++) {
        FT_CHECK(nskip_acc[s] > 100 && nskip_mode[s] > 100 && nzero[s] > 100 && nseq[s] > 100);
    }
    FT_CHECK(nneg_acc > 1000 && nhigh_mode > 1000);
    printf("Sound_stop_used_slots: %d cases; per slot skips by access %d/%d/%d/%d, by mode %d/%d/%d/%d, mode 0 %d/%d/%d/%d, sequence %d/%d/%d/%d\n", ncases,
           nskip_acc[0], nskip_acc[1], nskip_acc[2], nskip_acc[3], nskip_mode[0], nskip_mode[1], nskip_mode[2], nskip_mode[3], nzero[0], nzero[1],
           nzero[2], nzero[3], nseq[0], nseq[1], nseq[2], nseq[3]);
    memcpy(ps1ram + WIN_LO, saved, WIN_LEN);
}
