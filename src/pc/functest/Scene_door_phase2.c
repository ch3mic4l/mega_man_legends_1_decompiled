/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols and field values derived by hand from the asm. */
/* Equivalence test of `Scene_door_phase2` (MATCHING since m7-swfix23; src/main/collide_moji_hud.c; m7-card-t9zo): phase 2 of the door transition, `void Scene_door_phase2(u8 *rec)`. The expectation comes from the
 * original asm (Scene_door_phase2.s of the matching build's split), read instruction by instruction:
 *
 *   - the argument is kept (s0); Actor_work_clear is called with the player record, the address of Player_work (the first call, before any store);
 *   - the WORD at Player_work_kind (the record's bytes +8..+0xB) is set to 0 (one word store), the byte D_800A395C is set to 1;
 *   - Camera_reset_to_player is called (no arguments), then Sce_flag_clear with 0x7B3;
 *   - last, the byte `rec[0]` is set to 0. Nothing else is written, nothing is returned.
 *
 * So the order is observable: the three callees are doubles (the generic hook of wraps.c: FTG_42314, FTG_39820, FTG_DCD0) that record their arguments and the state of the three places the
 * function writes (the word, the byte, rec[0]) at the moment of their call. Two independent expectations: (1) the literal cases (numbers worked out by hand); (2) `model()`, the asm's list on a
 * copy of the whole RAM (any stray byte anywhere is a difference), for a grid of the data (bytes of the word, D_800A395C, rec[0], the places `rec` points to, among them the three written
 * places themselves, where the order of the last store decides) and a seeded random sweep. Flawed models run on the same cases and **must each be rejected** at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void Scene_door_phase2(u8 *rec);

#define PLAYER 0x000B51B0u /* Player_work */
#define WORD 0x000B51B8u   /* Player_work_kind: the record's bytes +8..+0xB */
#define BYTE 0x000A395Cu   /* D_800A395C */
#define RECA 0x00190000u   /* an ordinary place for the transition record */

static u8 base[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* one call of a callee: which, its argument, and the three places at that moment */
typedef struct {
    int kind;
    long long a;
    u32 word;
    u8 byte, rec;
} Call;
#define MAXC 8

typedef struct {
    int n;
    Call c[MAXC];
} Log;

static Log got;
static u32 cur_rec; /* the RAM offset of the `rec` the C was given */

static long long hook(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (got.n < MAXC) {
        Call *k = &got.c[got.n];

        k->kind = kind;
        k->a = kind == FTG_42314 ? (long long)((intptr_t)a - (intptr_t)ps1ram) : a;
        k->word = get32(ps1ram + WORD);
        k->byte = ps1ram[BYTE];
        k->rec = ps1ram[cur_rec];
    }
    got.n++;
    return 0;
}

typedef enum {
    F_NONE,
    F_REC_FIRST,   /* rec[0] cleared before the callees */
    F_REC_AFTER_WORD, /* rec[0] cleared right after the word */
    F_NO_REC,      /* rec[0] not cleared */
    F_TWO_BYTES,   /* only +8 and +9 cleared */
    F_WORD_C,      /* the word at +0xC cleared instead */
    F_WORD_4,      /* the word at +4 cleared instead */
    F_BYTE_2,      /* D_800A395C := 2 */
    F_BYTE_LATE,   /* D_800A395C set after Camera_reset_to_player */
    F_NO_BYTE,     /* D_800A395C not written */
    F_SWAP_CALLS,  /* Sce_flag_clear before Camera_reset_to_player */
    F_SOUND_B2,    /* 0x7B2 */
    F_ARG_REC,     /* Actor_work_clear gets rec */
    F_WORD_LATE,   /* the word cleared after Camera_reset_to_player */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "rec first", "rec after the word", "rec not cleared", "two bytes", "word +0xC", "word +4", "byte 2", "byte late",
                                               "no byte", "calls swapped", "sound 0x7B2", "arg rec", "word late"};

/* the asm over `img` (the whole RAM) with the flaw f, logging the callee calls */
static void model(u8 *img, u32 recoff, Log *lg, Flaw f) {
    int i;

    lg->n = 0;
#define CALL(K, A) do { Call *k = &lg->c[lg->n++]; k->kind = (K); k->a = (A); k->word = get32(img + WORD); k->byte = img[BYTE]; k->rec = img[recoff]; } while (0)
    if (f == F_REC_FIRST) {
        img[recoff] = 0;
    }
    CALL(FTG_42314, f == F_ARG_REC ? (long long)recoff : (long long)PLAYER);
    if (f != F_WORD_LATE) {
        if (f == F_TWO_BYTES) {
            img[WORD] = 0;
            img[WORD + 1] = 0;
        } else {
            put32(img + (f == F_WORD_C ? WORD + 4 : f == F_WORD_4 ? WORD - 4 : WORD), 0);
        }
    }
    if (f == F_REC_AFTER_WORD) {
        img[recoff] = 0;
    }
    if (f != F_BYTE_LATE && f != F_NO_BYTE) {
        img[BYTE] = f == F_BYTE_2 ? 2 : 1;
    }
    if (f == F_SWAP_CALLS) {
        CALL(FTG_DCD0, 0x7B3);
        CALL(FTG_39820, 0);
    } else {
        CALL(FTG_39820, 0);
        if (f == F_WORD_LATE) {
            put32(img + WORD, 0);
        }
        if (f == F_BYTE_LATE) {
            img[BYTE] = 1;
        }
        CALL(FTG_DCD0, f == F_SOUND_B2 ? 0x7B2 : 0x7B3);
    }
    if (f != F_NO_REC) {
        img[recoff] = 0;
    }
#undef CALL
    (void)i;
}

static int same_log(const Log *a, const Log *b) {
    int i;

    if (a->n != b->n || a->n > MAXC) {
        return 0;
    }
    for (i = 0; i < a->n; i++) {
        if (a->c[i].kind != b->c[i].kind || a->c[i].a != b->c[i].a || a->c[i].word != b->c[i].word || a->c[i].byte != b->c[i].byte || a->c[i].rec != b->c[i].rec) {
            return 0;
        }
    }
    return 1;
}

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put32(base + k, x);
    }
}

static int rejected[F_NFLAW];

/* the C on the whole image against the model (no flaw); the flawed models against the C's log and image */
static int one_case(const char *what, u32 recoff) {
    static Log want_log, flaw_log;
    int ok, f;

    memcpy(ps1ram, base, PS1_RAM_SIZE);
    got.n = 0;
    cur_rec = recoff;
    ft_gen_hook = hook;
    Scene_door_phase2(ps1ram + recoff);
    ft_gen_hook = NULL;
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, recoff, &want_log, F_NONE);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0 && same_log(&got, &want_log);
    if (!ok) {
        u32 k;

        fprintf(stderr, "Scene_door_phase2(%s): rec 0x%X, calls %d (want %d)\n", what, (unsigned)recoff, got.n, want_log.n);
        for (k = 0; k < PS1_RAM_SIZE; k++) {
            if (ps1ram[k] != want[k]) {
                fprintf(stderr, "  RAM byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, ps1ram[k], want[k]);
                break;
            }
        }
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, recoff, &flaw_log, (Flaw)f);
        if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0 || !same_log(&got, &flaw_log)) {
            rejected[f]++;
        }
    }
    return ok;
}

static u32 rng_state = 0x48A40u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

void functest_Scene_door_phase2(void) {
    static u8 saved[PS1_RAM_SIZE];
    static const u8 BV[] = {0, 1, 2, 0x7F, 0x80, 0xFF};
    static const u32 PLACES[] = {RECA, RECA + 1, WORD, WORD + 1, WORD + 3, WORD + 4, WORD - 1, BYTE, BYTE + 1, BYTE - 1, PLAYER, 0x00000010u, 0x001FFFF0u};
    u32 a, b, c, j, k;
    int cases = 0, f;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);

    /* 1. a literal case: the record at RECA with a first byte 0x55, the word 0xDEADBEEF, D_800A395C = 0x77: afterwards rec[0] = 0, the word 0, the byte 1; the three callees in order with
     * the state at their calls (before the stores: the word 0xDEADBEEF, the byte 0x77, rec 0x55; then the word 0, the byte 1, rec 0x55 twice) */
    fill_image(1);
    put32(base + WORD, 0xDEADBEEFu);
    base[BYTE] = 0x77;
    base[RECA] = 0x55;
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    got.n = 0;
    cur_rec = RECA;
    ft_gen_hook = hook;
    Scene_door_phase2(ps1ram + RECA);
    ft_gen_hook = NULL;
    memcpy(want, base, PS1_RAM_SIZE);
    put32(want + WORD, 0);
    want[BYTE] = 1;
    want[RECA] = 0;
    FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    FT_CHECK(got.n == 3);
    FT_CHECK(got.c[0].kind == FTG_42314 && got.c[0].a == (long long)PLAYER && got.c[0].word == 0xDEADBEEFu && got.c[0].byte == 0x77 && got.c[0].rec == 0x55);
    FT_CHECK(got.c[1].kind == FTG_39820 && got.c[1].word == 0 && got.c[1].byte == 1 && got.c[1].rec == 0x55);
    FT_CHECK(got.c[2].kind == FTG_DCD0 && got.c[2].a == 0x7B3 && got.c[2].word == 0 && got.c[2].byte == 1 && got.c[2].rec == 0x55);
    FT_CHECK(one_case("literal", RECA));
    cases++;

    /* 2. the grid: the bytes of the word, the byte, rec[0] against the places `rec` may point to (the written places among them) */
    for (j = 0; j < sizeof PLACES / sizeof PLACES[0]; j++) {
        for (a = 0; a < 6; a++) {
            for (b = 0; b < 6; b++) {
                for (c = 0; c < 6; c++) {
                    fill_image(100 + cases);
                    base[WORD] = BV[a];
                    base[WORD + 1] = BV[b];
                    base[WORD + 2] = BV[c];
                    base[WORD + 3] = BV[(a + b + c) % 6];
                    base[BYTE] = BV[(a * 2 + c) % 6];
                    base[PLACES[j]] = BV[(b * 3 + a) % 6];
                    FT_CHECK(one_case("grid", PLACES[j]));
                    cases++;
                }
            }
        }
    }

    /* 3. a seeded random sweep: random contents, random places for rec in the RAM */
    for (k = 0; k < 400; k++) {
        u32 recoff = rng() % (PS1_RAM_SIZE - 16);

        fill_image(5000 + k);
        FT_CHECK(one_case("random", recoff));
        cases++;
    }

    /* 4. every flawed model must be rejected at least once */
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rejected[f] == 0) {
            fprintf(stderr, "Scene_door_phase2: the flawed model \"%s\" was never rejected\n", FLAW_NAME[f]);
        }
        FT_CHECK(rejected[f] > 0);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    fprintf(stderr, "Scene_door_phase2: %d cases\n", cases);
}
