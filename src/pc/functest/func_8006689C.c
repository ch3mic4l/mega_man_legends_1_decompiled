/* DATA-OK: test fixture, not game data (formula bytes, synthetic card images, offsets only). */
/* Equivalence test of the FUNCTIONAL `func_8006689C` (src/main/game_80064060.c): the card screens' sub-state 1, loading the five save slots from the card
 * (Group C of the card design). A step function on the work block at D_80098910 (state s8 +4, sub s8 +5, step s8 +6, flag byte +7, timer s32 +0xC). Its callees
 * run for real: the text helpers func_80053A30 / func_8005382C and func_80067884 (which sets the five records up) and the card layer's load, func_80064EA4,
 * on the real HLE (libcard.c over card_model.c) with a formula image per case, as in T7 (cardfix.h).
 *
 * The expectation is the original asm, read instruction by instruction (func_8006689C.s of the matching build's split), written as `model()` below in the asm's
 * order, a client of the card layer MODEL (cardfix.c: func_80064EA4 written again from the asm, not from the C) and of the real text helpers:
 *   - step = the SIGNED byte +6: 1 the wait, 0 the start, 2, 3, anything else returns 1 at once;
 *   - step 0: func_80053A30(); text 0 from D_8008CAEC when the signed state is 1 else D_8008CB40; text 1 from the word D_8008CAF8[D_80098A48]; text 2 from
 *     D_8008CB00 (all func_8005382C(slot, word, -1)); the timer (+0xC) := 0xF; the step byte + 1 stored; func_80067884(); return 1;
 *   - step 1: the timer (a signed word) - 1 is stored; nonzero: return 1; else for each of the five records (0xBAF38 + 0x180 * i): the result of
 *     func_80064EA4(D_80098A48, name D_800980AC[i], record, 0x180) + 1 selects (unsigned < 6): 0 byte +0x109 := 1, missing count++; 1 the 13-byte buffer of the slot
 *     (D_8008D168[i]) := the row 13 * record[0x100] of D_8008CE94, the 8-byte buffer (D_8008D184[i]) := record[0x101..8], +0x109 := 0; 2 sub := 2, halfword +6 := 0
 *     (step and flag byte), return 0; 3 bad count++, at 5 sub := 3 (as 2), else the 13 bytes from D_80097FAC and the 8 bytes of D_80097FFC to both the record's
 *     +0x101.. and the 8-byte buffer, +0x109 := 2, +0x100 := 0; 4 and anything else: the 13 bytes of D_80097FC0, the 8 of D_80097FFC to both, the flag byte
 *     +7 := 1, +0x109 := 3; 5 sub := 4 (as 2); after the loop: the signed state 2 with all five missing: sub := 6 (as 2); else step + 1, return 1;
 *   - step 2: flag byte nonzero: func_8005382C(2, D_8008CB38, -1) and step + 1; else sub := 5 and the halfword +6 := 0; return 1;
 *   - step 3: D_80098A58 & 0x80000: sub := 5 and the halfword +6 := 0; return 1.
 * Two independent views: the model, and absolute expectations by formula (literal rows below: the record, the buffers, the work block and the returns of nine
 * hand-built situations). The comparison runs the C on the production layer and the model on the model layer from the same fresh world and compares the transcript
 * (return and the four work bytes of every pass), the events, the clock, both card images and ALL of ps1ram.
 * Worlds: a card of five kinds in the chosen slot (fresh, full, unformatted, absent, fresh swapped after boot: the NEW branch) x each of the five files absent, good
 * or short (a size under 0x180: the read fails) x the state, sub, step, timer, flag byte, D_80098A58 bits and the number of passes; seeded sweep; path counters;
 * flawed-model controls. Not covered: a record row index above 31 (the rows table is only that long before another table), a chosen slot above 1. */
#include "cardscreen.h"

s32 func_8006689C(void *w);

static Params P;
static unsigned flaw; /* flawed-model controls: 0 = the faithful model */
enum { FLAW_MAX = 14 };

/* ---- the model: the asm in its order ------------------------------------------------------------------------------------------------- */
static unsigned c_res[7], c_step[6], c_nbad5, c_miss5, c_flag7set, c_s2flag, c_s2noflag, c_s3set, c_s3clr, c_wait;

static s32 leave(unsigned sub) {
    W8(5) = (u8)sub;
    W8(6) = 0;
    W8(7) = 0;
    return 0;
}

static void copy13(u32 i, u32 from) {
    u32 j;

    for (j = 0; j < (flaw == 6 ? 12u : 13u); j++) {
        native(R32(A_B13 + 4 * i))[j] = ps1ram[from + j];
    }
}

static s32 model(const CfLayer *L) {
    s32 step = (s8)W8(6), res, t;
    u32 i, j, rec;
    int n_bad = 0, n_missing = 0;

    switch (step) {
    case 0:
        c_step[0]++;
        func_80053A30();
        if ((s8)W8(4) == 1) {
            func_8005382C(0, R32(0x8CAEC), -1);
        } else {
            func_8005382C(0, R32(0x8CB40), -1);
        }
        func_8005382C(1, R32(0x8CAF8 + 4 * (flaw == 5 ? 1u : (u32)ps1ram[A_CHOSEN])), -1);
        func_8005382C(2, R32(0x8CB00), -1);
        W32(0xC) = flaw == 1 ? 0xE : 0xF;
        W8(6) = (u8)(W8(6) + 1);
        func_80067884();
        return 1;
    case 1:
        t = (s32)W32(0xC) - 1;
        W32(0xC) = (u32)t;
        if (t != 0) {
            c_wait++;
            return 1;
        }
        c_step[1]++;
        for (i = 0; i < 5; i++) {
            rec = REC(i);
            res = L->load(flaw == 13 ? 0 : ps1ram[A_CHOSEN], (const char *)native(R32(A_NAMES + 4 * i)), ps1ram + rec, 0x180) + 1;
            if ((u32)res >= 6) {
                res = 4;
            }
            c_res[res]++;
            switch (res) {
            case 0:
                ps1ram[rec + 0x109] = flaw == 8 ? 2 : 1;
                n_missing++;
                break;
            case 1:
                copy13(i, A_ROWS + 13u * ps1ram[rec + (flaw == 12 ? 0x101u : 0x100u)]);
                for (j = 0; j < 8; j++) {
                    native(R32(A_B8 + 4 * i))[j] = ps1ram[rec + 0x101 + j];
                }
                ps1ram[rec + 0x109] = 0;
                if (flaw == 11) {
                    n_missing++;
                }
                break;
            case 2:
                return leave(flaw == 2 ? 3 : 2);
            case 3:
                n_bad++;
                if (n_bad == (flaw == 3 ? 4 : 5)) {
                    c_nbad5++;
                    return leave(3);
                }
                copy13(i, A_FAC);
                for (j = 0; j < 8; j++) {
                    ps1ram[rec + 0x101 + j] = ps1ram[A_FFC + j];
                    native(R32(A_B8 + 4 * i))[j] = ps1ram[A_FFC + j];
                }
                ps1ram[rec + 0x109] = 2;
                ps1ram[rec + 0x100] = 0;
                break;
            case 5:
                return leave(4);
            default:
                copy13(i, flaw == 7 ? A_FAC : A_FC0);
                for (j = 0; j < 8; j++) {
                    ps1ram[rec + 0x101 + j] = ps1ram[A_FFC + j];
                    native(R32(A_B8 + 4 * i))[j] = ps1ram[A_FFC + j];
                }
                if (flaw != 9) {
                    W8(7) = 1;
                    c_flag7set++;
                }
                ps1ram[rec + 0x109] = 3;
                break;
            }
        }
        if ((s8)W8(4) == (flaw == 4 ? 1 : 2) && n_missing == 5) {
            c_miss5++;
            return leave(6);
        }
        W8(6) = (u8)(W8(6) + 1);
        return 1;
    case 2:
        c_step[2]++;
        if (W8(7) != 0 || flaw == 14) {
            c_s2flag++;
            func_8005382C(2, R32(0x8CB38), -1);
            W8(6) = (u8)(W8(6) + 1);
        } else {
            c_s2noflag++;
            W8(5) = 5;
            W8(6) = 0;
            W8(7) = 0;
        }
        return 1;
    case 3:
        c_step[3]++;
        if ((R32(A_FLAGS) & (flaw == 10 ? 0x40000u : 0x80000u)) != 0) {
            c_s3set++;
            W8(5) = 5;
            W8(6) = 0;
            W8(7) = 0;
        } else {
            c_s3clr++;
        }
        return 1;
    default:
        c_step[4]++;
        return 1;
    }
}

static void sc(const CfLayer *L, CfObs *o, unsigned arg) {
    int k, r;

    (void)arg;
    build_world(&P);
    for (k = 0; k < P.npass; k++) {
        r = L == &cf_layer_c ? func_8006689C(ps1ram + WORK) : model(L);
        cf_note(o, r);
        cf_note(o, W8(4));
        cf_note(o, W8(5));
        cf_note(o, W8(6));
        cf_note(o, W8(7));
    }
    cf_capture(o);
}

static CfObs oc, om;

static const char *run(const Params *p) {
    P = *p;
    return cf_run_both(sc, 0, &oc, &om);
}

static Params decode(u32 n) {
    Params p = base();
    int i;
    u32 x;
    static const s32 STATES[] = {1, 1, 2, 2, 0, 3, -1, 5};
    static const s32 OTHER[] = {-1, 4, 5, 127, -128, 100};

    rs = n * 2654435761u + 12345u;
    rnd();
    p.kind = (int)(n % 5u);
    p.slot = (int)((n / 5u) % 2u);
    p.state = STATES[rnd() % 8u];
    p.sub = (s32)(rnd() % 7u);
    x = rnd() % 100u;
    if (x < 55) {
        p.step = 1;
        p.timer = (rnd() % 4u == 0) ? (s32)(rnd() % 4u) : 1;
    } else if (x < 67) {
        p.step = 0;
        p.timer = (s32)(rnd() & 0xFFu);
    } else if (x < 79) {
        p.step = 2;
    } else if (x < 91) {
        p.step = 3;
    } else {
        p.step = OTHER[rnd() % 6u];
    }
    p.flag7 = (s32)((rnd() % 3u == 0) ? 0 : ((rnd() & 1u) ? 1 : 0x80));
    p.flags = (rnd() & 1u ? 0x80000u : 0) | ((rnd() % 4u == 0) ? (rnd() & 0xFFF00000u) : 0) | (rnd() & 0xFFu);
    x = rnd() % 8u;
    for (i = 0; i < 5; i++) {
        p.fk[i] = x == 0 ? 0 : (x == 1 ? 2 : (int)(rnd() % 4u == 0 ? 0 : (rnd() % 4u == 0 ? 2 : 1)));
        p.row[i] = (int)(rnd() % 31u);
    }
    p.npass = (p.step == 0 ? 17 : 1) + (int)(rnd() % 6u);
    return p;
}

static int sweep(u32 count) {
    u32 i;
    int bad = 0;
    const char *d;

    for (i = 0; i < count; i++) {
        Params p = decode(i);

        d = run(&p);
        if (d != NULL) {
            if (flaw == 0) {
                fprintf(stderr, "func_8006689C: case %u (kind %d slot %d state %d step %d): %s\n", i, p.kind, p.slot, p.state, p.step, d);
                FT_CHECK(d == NULL);
            }
            bad++;
        }
    }
    return bad;
}

/* ---- literal rows: the absolute expectation by formula ---------------------------------------------------------------------------------- */
#define EXPECT_REC_PRE(o, i)                                                                \
    do {                                                                                    \
        u32 kk;                                                                             \
        for (kk = 0; kk < 0x180; kk++) {                                                    \
            FT_CHECK((o).ram[REC(i) + kk] == rec_pre((int)(i), kk) || kk == 0x109);         \
        }                                                                                   \
    } while (0)

static void literal_rows(void) {
    Params p;
    const u8 *ram;
    u32 i, k;

    /* 1: all five good: records read from the files (file formula, +0x109 cleared), the buffers from the rows (by the +0x100 byte), step 2, return 1 */
    p = base();
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1 && oc.v[1] == 1 && oc.v[2] == 3 && oc.v[3] == 2 && oc.v[4] == 0);
    FT_CHECK(ram[WORK + 4] == 1 && ram[WORK + 5] == 3 && ram[WORK + 6] == 2 && ram[WORK + 7] == 0);
    for (i = 0; i < 5; i++) {
        for (k = 0; k < 0x180; k++) {
            u8 want = k == 0x100 ? (u8)(i + 1) : (k == 0x109 ? 0 : file_byte((int)i, k));

            FT_CHECK(ram[REC(i) + k] == want);
        }
        for (k = 0; k < 13; k++) {
            FT_CHECK(ram[BUF13_AT + i * 0x20 + 2 + k] == row_byte(13 * (i + 1) + k));
        }
        for (k = 0; k < 8; k++) {
            FT_CHECK(ram[BUF8_AT + i * 0x10 + k] == file_byte((int)i, 0x101 + k));
        }
    }
    /* 2: state 2, all five absent: sub 6, step and flag cleared, return 0, each +0x109 = 1, the rest of each record as it was */
    p = base();
    p.state = 2;
    p.flag7 = 1;
    for (i = 0; i < 5; i++) {
        p.fk[i] = 0;
    }
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 0 && oc.v[1] == 2 && oc.v[2] == 6 && oc.v[3] == 0 && oc.v[4] == 0);
    for (i = 0; i < 5; i++) {
        FT_CHECK(ram[REC(i) + 0x109] == 1);
        EXPECT_REC_PRE(oc, i);
    }
    /* the same with state 1: step 2, return 1 */
    p.state = 1;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 1 && oc.v[1] == 1 && oc.v[2] == 3 && oc.v[3] == 2 && oc.v[4] == 1);
    /* 3: no card in the slot: the first record gives 2: sub 2, return 0, nothing else touched */
    p = base();
    p.kind = 3;
    p.slot = 1;
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 0 && oc.v[2] == 2 && oc.v[3] == 0);
    for (i = 0; i < 5; i++) {
        EXPECT_REC_PRE(oc, i);
        FT_CHECK(ram[REC(i) + 0x109] == rec_pre((int)i, 0x109));
    }
    /* 4: an unformatted card: ready 4: sub 4 */
    p = base();
    p.kind = 2;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 0 && oc.v[2] == 4 && oc.v[3] == 0);
    /* 5: the third file too short for 0x180 bytes: the defaults of D_80097FC0, +0x109 = 3, the flag byte set; the others read */
    p = base();
    p.fk[2] = 2;
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1 && oc.v[4] == 1 && oc.v[3] == 2);
    FT_CHECK(ram[REC(2) + 0x109] == 3 && ram[REC(1) + 0x109] == 0 && ram[REC(3) + 0x109] == 0);
    for (k = 0; k < 13; k++) {
        FT_CHECK(ram[BUF13_AT + 2 * 0x20 + 2 + k] == (u8)(0x50 + k));
    }
    for (k = 0; k < 8; k++) {
        FT_CHECK(ram[BUF8_AT + 2 * 0x10 + k] == (u8)(0x70 + k) && ram[REC(2) + 0x101 + k] == (u8)(0x70 + k));
    }
    /* 6: a full card, all five absent: 2 (no room) five times: the defaults and +0x109 = 2, +0x100 = 0 for four, the fifth leaves for sub 3 */
    p = base();
    p.kind = 1;
    for (i = 0; i < 5; i++) {
        p.fk[i] = 0;
    }
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 0 && oc.v[2] == 3 && oc.v[3] == 0 && oc.v[4] == 0);
    for (i = 0; i < 4; i++) {
        FT_CHECK(ram[REC(i) + 0x109] == 2 && ram[REC(i) + 0x100] == 0);
        for (k = 0; k < 13; k++) {
            FT_CHECK(ram[BUF13_AT + i * 0x20 + 2 + k] == (u8)(0x30 + k));
        }
        for (k = 0; k < 8; k++) {
            FT_CHECK(ram[BUF8_AT + i * 0x10 + k] == (u8)(0x70 + k) && ram[REC(i) + 0x101 + k] == (u8)(0x70 + k));
        }
    }
    FT_CHECK(ram[REC(4) + 0x109] == rec_pre(4, 0x109));
    /* 7: step 2: the flag byte set: step 3, return 1; clear: sub 5, halfword +6 cleared */
    p = base();
    p.step = 2;
    p.flag7 = 1;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 1 && oc.v[3] == 3 && oc.v[2] == 3 && oc.v[4] == 1);
    p.flag7 = 0;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 1 && oc.v[2] == 5 && oc.v[3] == 0 && oc.v[4] == 0);
    /* 8: step 3: bit 19 set: sub 5, step and flag cleared; clear: untouched; both return 1 */
    p = base();
    p.step = 3;
    p.flag7 = 1;
    p.flags = 0xFFF7FFFFu;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 1 && oc.v[2] == 3 && oc.v[3] == 3 && oc.v[4] == 1);
    p.flags = 0x00080000u;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 1 && oc.v[2] == 5 && oc.v[3] == 0 && oc.v[4] == 0);
    /* 9: step 0: the timer 0xF, step 1, the records set up by func_80067884 (the +0x109 and +0x100 bytes cleared, the buffers from row 0 and the
     * defaults, the byte before the 13-byte buffer from D_8008D029), return 1 */
    p = base();
    p.step = 0;
    p.timer = 77;
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1 && oc.v[3] == 1);
    FT_CHECK(*(const u32 *)(ram + WORK + 0xC) == 0xF);
    for (i = 0; i < 5; i++) {
        FT_CHECK(ram[REC(i) + 0x109] == 0 && ram[REC(i) + 0x100] == 0);
        FT_CHECK(ram[BUF13_AT + i * 0x20] == (u8)(0xC0 + i));
        for (k = 0; k < 13; k++) {
            FT_CHECK(ram[BUF13_AT + i * 0x20 + 2 + k] == row_byte(k));
        }
        for (k = 0; k < 8; k++) {
            FT_CHECK(ram[BUF8_AT + i * 0x10 + k] == (u8)(0x70 + k) && ram[REC(i) + 0x101 + k] == (u8)(0x70 + k));
        }
    }
}

void functest_func_8006689C(void) {
    u32 i;
    int bad;

    cf_obs_init(&oc);
    cf_obs_init(&om);
    flaw = 0;
    memset(c_res, 0, sizeof(c_res));
    memset(c_step, 0, sizeof(c_step));
    c_nbad5 = c_miss5 = c_flag7set = c_s2flag = c_s2noflag = c_s3set = c_s3clr = c_wait = 0;
    literal_rows();
    FT_CHECK(sweep(5000) == 0);
    for (i = 0; i < 6; i++) {
        FT_CHECK(c_res[i] > 100);
    }
    FT_CHECK(c_step[0] > 100 && c_step[1] > 500 && c_step[2] > 100 && c_step[3] > 100 && c_step[4] > 50);
    FT_CHECK(c_nbad5 > 30 && c_miss5 > 30 && c_flag7set > 100 && c_s2flag > 30 && c_s2noflag > 30 && c_s3set > 30 && c_s3clr > 30 && c_wait > 30);
    for (i = 1; i <= FLAW_MAX; i++) {
        flaw = i;
        bad = sweep(300);
        if (bad == 0) {
            fprintf(stderr, "func_8006689C: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;
    cf_obs_free(&oc);
    cf_obs_free(&om);
}
