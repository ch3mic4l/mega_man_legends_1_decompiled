/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, state numbers and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80107060` of the st00 overlay (src/ovl/st00/text_80106B10.c; the C symbol of the PC build is st00__func_80107060): a timed step handler
 * dispatching on the state byte +9. The asm (func_80107060.s of the matching build's split, 352 bytes), in order; R = a0, the record; P = the player work (0xB51B0), P+0x184 = the address
 * of the object the player is bound to; the callees are recorded by the hooks as events:
 *   - s = R[9]; if (s >= 6) nothing happens (the jump table has six entries);
 *   - 0: init(R) (func_80106974, an FTG_D double: kind I), gen(R, 0, 0) (func_800322A8: kind A, second argument 0), R[9] = R[9] + 1;
 *   - 1: if (word P+0x184 == R) { if (func_801073F0(R) & 0xFF) (kind Q; the low byte of the answer, tested after the call) R[9] = R[9] + 1; else word P+0x184 = 0 };
 *   - 2: R[9] = R[9] + 1;
 *   - 3: text(4, word 0x8008CE74, -1) (func_8005382C: kind T), gen(R, 1, 0) (kind A, second argument 1), sound(0x103, R+0x14) (func_8001A050: kind S), R[9] = R[9] + 1, then falls into 4;
 *   - 4: word P+0x184 = 0; R[0xA] = 1; R[9] = R[9] + 1 (reloaded);
 *   - 5: R[0xA] = R[0xA] - 1 (byte); if the byte is now 0: R[8] = 1; R[9] = 0; R[0xA] = 0x2D; word R+0x30C = 0x048C0002.
 * Every event records the state byte and the counter byte at the moment of the call (0 and 3 call before R[9] moves).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, with the events. The whole of ps1ram after the C and the events must equal the model's. (2) By construction
 * (independent of the model): literal rows of the bytes +8, +9, +0xA, the words P+0x184 and R+0x30C and the event sequence. Model-only controls (each must differ from the asm model on at
 * least three cases): no binding test in 1, no low-byte mask in 1 (the whole answer), no release in 1, 3 not falling into 4, 5 always resetting, the reset counter 0x2E, the group word
 * 0x048C0003, 2 not advancing, the reset state 1 (f08 = 2), the reset f09 = 1, 0 advancing by two, a stray store at +0x310, state 6 handled like 5, the sound id 0x102, the text entry 0, 4 setting the counter 2 (sixteen controls). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st00__func_80107060(u8 *rec);
s32 st00__func_801073F0(u8 *rec);

#define OBJ0 0x001F2000u /* the first record: a synthetic offset in ps1ram */
#define STRIDE 0x400u
#define PLAYER 0x000B51B0u /* Player_work */
#define TEXTW 0x0008CE74u  /* the word D_8008CE74 */
#define NFLAW 16
#define MAXEV 8

typedef struct {
    char k; /* I init, A gen, Q answer, T text, S sound */
    u32 a, b, c;
    u8 f09, f0a; /* the record's bytes at the call */
} Ev;

typedef struct {
    u8 f08, f09, f0a;
    int bind;  /* 0 unbound (0), 1 bound to the record, 2 bound to another address */
    s32 ret;   /* the answer of func_801073F0 */
    u32 slot;
} In;

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static Ev real_ev[MAXEV + 1];
static int real_n, active;
static s32 ret_val;
static const u8 *obj_host;

static void ev_push(Ev *ev, int *n, char k, u32 a, u32 b, u32 c, u8 f09, u8 f0a) {
    if (*n < MAXEV) {
        ev[*n].k = k;
        ev[*n].a = a;
        ev[*n].b = b;
        ev[*n].c = c;
        ev[*n].f09 = f09;
        ev[*n].f0a = f0a;
    }
    (*n)++;
}

static void ev_real(char k, u32 a, u32 b, u32 c) {
    ev_push(real_ev, &real_n, k, a, b, c, obj_host[9], obj_host[0xA]); /* PS1-layout */
}

static u32 off_of(long long p) {
    return (u32)((const u8 *)(intptr_t)p - ps1ram);
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8) {
        ev_real('A', off_of(a), (u32)b, (u32)c);
    } else if (kind == FTG_5382C) {
        ev_real('T', (u32)a, (u32)b, (u32)c);
    } else if (kind == FTG_ST00_6974) {
        ev_real('I', off_of(a), 0, 0);
    } else if (kind == FTG_ST00_73F0) {
        ev_real('Q', off_of(a), 0, 0);
        return ret_val;
    } else {
        FT_CHECK(0 && "a callee this test does not expect");
    }
    return 0;
}

static void h_sound(s16 id, void *pos) {
    ev_real('S', off_of((long long)(intptr_t)pos), (u32)(u16)id, 0);
}

static u32 rd32(const u8 *im, u32 o) {
    return im[o] | ((u32)im[o + 1] << 8) | ((u32)im[o + 2] << 16) | ((u32)im[o + 3] << 24);
}

static void wr32(u8 *im, u32 o, u32 v) {
    im[o] = (u8)v;
    im[o + 1] = (u8)(v >> 8);
    im[o + 2] = (u8)(v >> 16);
    im[o + 3] = (u8)(v >> 24);
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, const In *in, unsigned flaw, Ev *ev, int *n) {
    u32 r = OBJ0 + STRIDE * in->slot;
    u8 *o = im + r;
    u32 pw = PLAYER + 0x184u;
    u32 s = o[9]; /* PS1-layout */
    u32 rec_a = (u32)PS1_A(ps1ram + r);
    *n = 0;
    if (s >= 6 && !(flaw == 13 && s == 6))
        return;
    if (flaw == 13 && s == 6)
        s = 5;
    switch (s) {
    case 0:
        ev_push(ev, n, 'I', r, 0, 0, o[9] /* PS1-layout */, o[0xA] /* PS1-layout */);
        ev_push(ev, n, 'A', r, 0, 0, o[9] /* PS1-layout */, o[0xA] /* PS1-layout */);
        o[9] = (u8)(o[9] + (flaw == 11 ? 2 : 1)); /* PS1-layout */
        break;
    case 1:
        if (flaw == 1 || rd32(im, pw) == rec_a) {
            s32 ans;

            ev_push(ev, n, 'Q', r, 0, 0, o[9] /* PS1-layout */, o[0xA] /* PS1-layout */);
            ans = in->ret;
            if (flaw == 2 ? ans != 0 : (ans & 0xFF) != 0)
                o[9] = (u8)(o[9] + 1); /* PS1-layout */
            else if (flaw != 3)
                wr32(im, pw, 0);
        }
        break;
    case 2:
        if (flaw != 9)
            o[9] = (u8)(o[9] + 1); /* PS1-layout */
        break;
    case 3:
        ev_push(ev, n, 'T', 4, rd32(im, TEXTW), (u32)-1 * (flaw == 15 ? 0u : 1u), o[9] /* PS1-layout */, o[0xA] /* PS1-layout */);
        ev_push(ev, n, 'A', r, 1, 0, o[9] /* PS1-layout */, o[0xA] /* PS1-layout */);
        ev_push(ev, n, 'S', r + 0x14, flaw == 14 ? 0x102 : 0x103, 0, o[9] /* PS1-layout */, o[0xA] /* PS1-layout */);
        o[9] = (u8)(o[9] + 1); /* PS1-layout */
        if (flaw == 4)
            break;
        /* fallthrough */
    case 4:
        wr32(im, pw, 0);
        o[0xA] = flaw == 16 ? 2 : 1; /* PS1-layout */
        o[9] = (u8)(o[9] + 1); /* PS1-layout */
        break;
    case 5:
        o[0xA] = (u8)(o[0xA] - 1); /* PS1-layout */
        if (flaw == 5 || o[0xA] == 0) { /* PS1-layout */
            o[8] = flaw == 10 ? 2 : 1; /* PS1-layout */
            o[9] = flaw == 7 ? 1 : 0; /* PS1-layout */
            o[0xA] = flaw == 6 ? 0x2E : 0x2D; /* PS1-layout */
            wr32(im, r + 0x30C, flaw == 8 ? 0x048C0003u : 0x048C0002u);
            if (flaw == 12)
                o[0x310] ^= 0x5A; /* PS1-layout */
        }
        break;
    }
}

static int same_ev(const Ev *a, int na, const Ev *b, int nb) {
    int i;

    if (na != nb)
        return 0;
    for (i = 0; i < na && i < MAXEV; i++)
        if (a[i].k != b[i].k || a[i].a != b[i].a || a[i].b != b[i].b || a[i].c != b[i].c || a[i].f09 != b[i].f09 || a[i].f0a != b[i].f0a)
            return 0;
    return 1;
}

static void put_in(u8 *ram, const In *in) {
    u8 *o = ram + OBJ0 + STRIDE * in->slot;
    u32 rec_a = (u32)PS1_A(ps1ram + OBJ0 + STRIDE * in->slot);

    o[8] = in->f08;   /* PS1-layout */
    o[9] = in->f09;   /* PS1-layout */
    o[0xA] = in->f0a; /* PS1-layout */
    wr32(ram, PLAYER + 0x184u, in->bind == 0 ? 0u : in->bind == 1 ? rec_a : rec_a + STRIDE);
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;
    u8 *o = ps1ram + OBJ0 + STRIDE * in->slot;
    Ev mev[MAXEV + 1], aev[MAXEV + 1];
    int mn, an;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    put_in(ps1ram, in);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, in, 0, mev, &mn);

    real_n = 0;
    ret_val = in->ret;
    obj_host = o;
    active = 1;
    ft_gen_hook = gen;
    ft_hook_func_8001A050 = h_sound;
    st00__func_80107060(o);
    ft_hook_func_8001A050 = NULL;
    ft_gen_hook = NULL;
    active = 0;

    if (!same_ev(mev, mn, real_ev, real_n)) {
        fprintf(stderr, "st00 func_80107060 (%s): the callee events differ: %d calls (want %d)\n", what, real_n, mn);
        for (k = 0; k < (u32)(real_n < MAXEV ? real_n : MAXEV); k++)
            fprintf(stderr, "  got %c a %X b %X c %X at %02X %02X\n", real_ev[k].k, real_ev[k].a, real_ev[k].b, real_ev[k].c, real_ev[k].f09, real_ev[k].f0a);
        for (k = 0; k < (u32)(mn < MAXEV ? mn : MAXEV); k++)
            fprintf(stderr, "  want %c a %X b %X c %X at %02X %02X\n", mev[k].k, mev[k].a, mev[k].b, mev[k].c, mev[k].f09, mev[k].f0a);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st00 func_80107060 (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, in, f, aev, &an);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || !same_ev(aev, an, mev, mn))
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above. Events are given as a string of kinds (I A Q T S) in call order. */
typedef struct {
    In in;
    const char *evs;     /* the kinds of the calls, in order */
    u8 f08, f09, f0a;    /* the bytes +8, +9, +0xA afterwards */
    u32 bound;           /* expected player binding word afterwards */
    u32 grp;             /* the word R+0x30C afterwards (0 = as the pattern leaves it) */
} Lit;

/* In: f08, f09, f0a, bind, ret, slot */
static const Lit lits[] = {
    {{0x07, 0, 0x33, 1, 0, 0}, "IA", 0x07, 1, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 0u), 0},          /* 0: init + animation 0, 1 follows */
    {{0x07, 1, 0x33, 1, 1, 1}, "Q", 0x07, 2, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 1u), 0},           /* 1: bound, answer 1: advances, binding stays */
    {{0x07, 1, 0x33, 1, 0x100, 0}, "Q", 0x07, 1, 0x33, 0, 0},       /* 1: the low byte of 0x100 is 0: stays, binding cleared */
    {{0x07, 1, 0x33, 1, 0x1FF, 2}, "Q", 0x07, 2, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 2u), 0},      /* 1: low byte 0xFF: advances */
    {{0x07, 1, 0x33, 1, -256, 0}, "Q", 0x07, 1, 0x33, 0, 0},       /* 1: negative answer with a zero low byte: stays, cleared */
    {{0x07, 1, 0x33, 0, 1, 0}, "", 0x07, 1, 0x33, 0, 0},            /* 1: unbound: nothing */
    {{0x07, 1, 0x33, 2, 1, 1}, "", 0x07, 1, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 2u), 0},            /* 1: bound to another address: nothing, binding stays */
    {{0x07, 2, 0x33, 1, 0, 0}, "", 0x07, 3, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 0u), 0},            /* 2: advances */
    {{0x07, 3, 0x33, 1, 0, 0}, "TAS", 0x07, 5, 0x01, 0, 0},         /* 3: text, animation 1, sound; falls into 4: f09 + 2, counter 1, binding cleared */
    {{0x07, 3, 0x33, 2, 0, 2}, "TAS", 0x07, 5, 0x01, 0, 0},         /* 3: the binding is cleared whatever it was */
    {{0x07, 4, 0x33, 1, 0, 1}, "", 0x07, 5, 0x01, 0, 0},            /* 4: counter 1, binding cleared, f09 + 1 */
    {{0x07, 4, 0x33, 0, 0, 0}, "", 0x07, 5, 0x01, 0, 0},            /* 4: unbound stays 0 */
    {{0x07, 5, 0x02, 1, 0, 0}, "", 0x07, 5, 0x01, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 0u), 0},            /* 5: counter 2 -> 1: nothing else */
    {{0x07, 5, 0x01, 1, 0, 1}, "", 0x01, 0, 0x2D, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 1u), 0x048C0002},   /* 5: counter 1 -> 0: reset f08 = 1, f09 = 0, counter 0x2D, group word */
    {{0x00, 5, 0x00, 1, 0, 0}, "", 0x00, 5, 0xFF, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 0u), 0},            /* 5: counter 0 wraps to 0xFF: no reset */
    {{0x07, 6, 0x33, 1, 1, 0}, "", 0x07, 6, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 0u), 0},            /* 6: out of range */
    {{0x07, 7, 0x33, 1, 1, 1}, "", 0x07, 7, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 1u), 0},            /* 7 */
    {{0x07, 0xFF, 0x33, 1, 1, 2}, "", 0x07, 0xFF, 0x33, (PS1_KSEG0_BASE + OBJ0 + STRIDE * 2u), 0},      /* 0xFF */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st00_func_80107060(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x1D80F785u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *o = ps1ram + OBJ0 + STRIDE * lits[i].in.slot;
        u32 bound;
        char got[MAXEV + 1];
        int j, evok = 1;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, &lits[i].in, NULL));
        for (j = 0; j < real_n && j < MAXEV; j++)
            got[j] = real_ev[j].k;
        got[j] = 0;
        if (strcmp(got, lits[i].evs) != 0)
            evok = 0;
        bound = rd32(ps1ram, PLAYER + 0x184u);
        if (!evok || o[8] != lits[i].f08 || o[9] != lits[i].f09 || o[0xA] != lits[i].f0a /* PS1-layout */
            || bound != lits[i].bound
            || (lits[i].grp != 0 && rd32(ps1ram, OBJ0 + STRIDE * lits[i].in.slot + 0x30C) != lits[i].grp)) {
            fprintf(stderr, "st00 func_80107060 (%s): by construction: events %s want %s, bytes %02X %02X %02X want %02X %02X %02X, binding %X\n", name, got, lits[i].evs, o[8] /* PS1-layout */, o[9] /* PS1-layout */, o[0xA] /* PS1-layout */, lits[i].f08, lits[i].f09, lits[i].f0a, bound);
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;
        static const u8 st[] = {0, 1, 2, 3, 4, 5, 5, 5, 6, 7, 0xFF, 1, 1, 5};
        static const u8 cs[] = {0, 1, 2, 0xFF, 0x2D};
        static const s32 rs[] = {0, 1, -1, 0x100, 0x1FF, -256, 0x7F, 0x80, 2};

#define NEXT() rnd_next(&s)
        in.f08 = (u8)NEXT();
        in.f09 = st[NEXT() % sizeof st];
        in.f0a = NEXT() % 3u != 0 ? cs[NEXT() % sizeof cs] : (u8)NEXT();
        in.bind = (int)(NEXT() % 3u);
        in.ret = NEXT() % 4u != 0 ? rs[NEXT() % (sizeof rs / sizeof rs[0])] : (s32)NEXT();
        in.slot = NEXT() % 3u;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st00 func_80107060: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
