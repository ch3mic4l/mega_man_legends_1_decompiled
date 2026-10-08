/* Equivalence test of the FUNCTIONAL `func_80066764` (src/main/game_80064060.c): the card screens' sub-state 0, the card choice (the title's Continue shows it
 * first). Group C of the card design. It is a step function on the work block at D_80098910 (active u16 +0, mode u16 +2, state s8 +4, sub s8 +5, step s8 +6,
 * flag byte +7, pad edge u16 +8, pad u16 +0xA, timer s32 +0xC, wait s32 +0x10). Its callees run for real: func_80053A30 and func_8005382C (the text slots;
 * 5382C's own test is func_8005382C.c) and, through them, Cd_enqueue_2; the models of those (screenfix.h) only predict what they leave behind.
 * The expectation comes from the original asm, read instruction by instruction (func_80066764.s of the matching build's split):
 *
 *   - step = the SIGNED byte +6 (lb): 0 starts the screen, 1 goes to the choice test, anything else returns 1 at once (v0 = 1 from the delay slot);
 *   - step 0: func_80053A30(); then the SIGNED byte +4 (the state) is compared with 1: equal: func_8005382C(0, word D_8008CAEC, -1), (1, D_8008CAF0, -1),
 *     (2, D_8008CAF4, -1); else (0, D_8008CB40, -1), (1, D_8008CB44, -1), (2, D_8008CB48, -1); then the byte +6 (lbu) + 1 is stored (sb) and the code runs on
 *     into the choice test;
 *   - the choice test: D_80098A58 is loaded again (after the calls) and ANDed with 0x40000000: clear: return 1; set: the low byte (andi 0xFF, so 0..255; the
 *     bltz after it never fires) is the choice: below 2 (slti): byte +5 := 1, halfword +6 := 0 (step and flag byte at once), byte D_80098A48 := the choice
 *     (sb, gp); equal to 2: byte +4 := 3; anything else: nothing; every path returns 1.
 *
 * Two independent expectations per case: (1) by construction: "step 0 starts the screen's three texts after clearing the slots and moves on; step 1 (or 0
 * after starting) reads the choice: 0 or 1 selects that card (sub-state 1, step and flag cleared, choice remembered), 2 sets state 3"; (2) `asm_model()`, the
 * asm's loads and stores in the asm's order on a shadow image (func_80053A30 and func_8005382C by screenfix.h's models, which follow their asm). Neither calls
 * the C. Windows: the work block with margins, the text slots, queue, tail word, D_80098A58/D_80098A48, D_80098824, the six text words; every byte of every
 * window is compared after the call. Two literal rows give complete expected images (work block, flag word and chosen card) for a choice and a start.
 * Cases: step in {0, 1, 2, 3, 127, -1, -128} x state in {1, 0, 2, 3, 4, -1} x the 256 choices x bit 30 set/clear x D_80098824 zero/nonzero x running texts, then a
 * seeded sweep; path counters; flawed-model controls. Not covered: a work block address other than D_80098910 (the screens always get that one).
 * The flag byte +7, the timer and the wait counter are carried through untouched on every path (the random block shows a store). */
#include "functest.h"
#include "screenfix.h"

s32 func_80066764(void *w);

#define WORK SF_WORK
#define TXT 0x0008CAE0u /* the six text words D_8008CAEC .. D_8008CB48 */
#define TXT_LEN 0x80u
#define A_CAEC 0x0008CAECu
#define A_CAF0 0x0008CAF0u
#define A_CAF4 0x0008CAF4u
#define A_CB40 0x0008CB40u
#define A_CB44 0x0008CB44u
#define A_CB48 0x0008CB48u

static int flaw; /* the flawed-model controls: 0 = the faithful models */
enum { FLAW_MAX = 9 };

static void windows(SfImg *m) {
    sf_reset(m);
    sf_add_text_windows(m);
    sf_add(m, WORK - 0x10u, 0x14u + 0x20u);
    sf_add(m, TXT, TXT_LEN);
}

static int c_start1, c_start0, c_blocked, c_run_enq, c_ch0, c_ch1, c_ch2, c_chbig, c_nochoice, c_other_step;

/* the asm, in order; returns v0 */
static s32 asm_model(SfImg *m) {
    s32 step = (s8)sf_ld8(m, WORK + 6), state, choice;
    u32 v, a1;

    if (step == 0) {
        sf_53A30(m);
        state = (s8)sf_ld8(m, WORK + 4);
        if (state == (flaw == 1 ? 0 : 1)) {
            sf_start_text(m, 0, sf_ld32(m, A_CAEC));
            sf_start_text(m, 1, sf_ld32(m, A_CAF0));
            sf_start_text(m, 2, sf_ld32(m, A_CAF4));
        } else {
            a1 = sf_ld32(m, A_CB40);
            sf_start_text(m, 0, a1);
            sf_start_text(m, 1, sf_ld32(m, flaw == 2 ? A_CB48 : A_CB44));
            sf_start_text(m, 2, sf_ld32(m, flaw == 2 ? A_CB44 : A_CB48));
        }
        sf_st8(m, WORK + 6, (u8)(sf_ld8(m, WORK + 6) + (flaw == 3 ? 0 : 1)));
    } else if (step != (flaw == 9 ? 2 : 1)) {
        return 1;
    }
    v = sf_ld32(m, SF_FLAGS);
    if ((v & (flaw == 4 ? 0x20000000u : 0x40000000u)) == 0) {
        return 1;
    }
    choice = (s32)(v & 0xFFu);
    if (choice < 0) {
        return 1;
    }
    if (choice < (flaw == 5 ? 3 : 2)) {
        sf_st8(m, WORK + 5, 1);
        sf_st16(m, WORK + 6, flaw == 6 ? sf_ld8(m, WORK + 7) << 8 : 0);
        if (flaw != 7) {
            sf_st8(m, SF_CHOSEN, (u8)choice);
        }
        return 1;
    }
    if (choice == 2) {
        sf_st8(m, WORK + 4, flaw == 8 ? 4 : 3);
    }
    return 1;
}

/* by construction */
static s32 by_construction(SfImg *m) {
    s8 step = (s8)sf_ld8(m, WORK + 6);
    s8 state = (s8)sf_ld8(m, WORK + 4);
    u32 flags, choice;

    if (step != 0 && step != 1) {
        return 1;
    }
    if (step == 0) {
        u32 w[3];
        s32 s;

        /* the texts of the screen: the load set (state 1) or the other set, slots 0, 1, 2 in that order, after the slots were cleared */
        w[0] = sf_ld32(m, state == 1 ? A_CAEC : A_CB40);
        w[1] = sf_ld32(m, state == 1 ? A_CAF0 : A_CB44);
        w[2] = sf_ld32(m, state == 1 ? A_CAF4 : A_CB48);
        sf_53A30(m);
        for (s = 0; s < 3; s++) {
            sf_start_text(m, s, w[s]);
        }
        sf_st8(m, WORK + 6, (u8)(step + 1));
    }
    flags = sf_ld32(m, SF_FLAGS);
    if ((flags & 0x40000000u) == 0) {
        return 1;
    }
    choice = flags & 0xFFu;
    if (choice == 0 || choice == 1) {
        sf_st8(m, WORK + 5, 1);
        sf_st8(m, WORK + 6, 0);
        sf_st8(m, WORK + 7, 0);
        sf_st8(m, SF_CHOSEN, (u8)choice);
    } else if (choice == 2) {
        sf_st8(m, WORK + 4, 3);
    }
    return 1;
}

static SfImg before, want_c, want_m;
static int ncalls, nbad;

static void setup(s32 step, s32 state, u32 flags, u32 blockword, u32 recflags) {
    u32 i;

    windows(&before);
    sf_random(&before);
    sf_queue_random(&before);
    sf_st8(&before, WORK + 6, (u8)step);
    sf_st8(&before, WORK + 4, (u8)state);
    sf_st32(&before, SF_FLAGS, flags);
    sf_st32(&before, SF_BLOCK, blockword);
    for (i = 0; i < 5; i++) {
        sf_st32(&before, SF_REC + i * SF_RECLEN, (sf_rng() & ~0x40000u) | (((recflags >> i) & 1u) ? 0x40000u : 0));
    }
}

static void run_case(s32 step, s32 state, u32 flags, u32 blockword, u32 recflags, int models_only) {
    s32 rc, rm, rr;
    u32 d;
    u32 choice = flags & 0xFFu;

    setup(step, state, flags, blockword, recflags);
    want_c = before;
    want_m = before;
    rc = by_construction(&want_c);
    rm = asm_model(&want_m);
    if (models_only) { /* a flawed model must differ from the construction */
        if (rc != rm || sf_diff_img(&want_c, &want_m) != 0) {
            nbad++;
        }
        return;
    }
    FT_CHECK(rc == rm);
    FT_CHECK(sf_diff_img(&want_c, &want_m) == 0);
    sf_to_ram(&before);
    rr = func_80066764(ps1ram + WORK);
    ncalls++;
    if (step != 0 && step != 1) {
        c_other_step++;
    } else {
        if (step == 0) {
            if (state == 1) {
                c_start1++;
            } else {
                c_start0++;
            }
            if (blockword != 0) {
                c_blocked++;
            }
            if (recflags != 0) {
                c_run_enq++;
            }
        }
        if ((flags & 0x40000000u) == 0 || step == 0) {
            c_nochoice++;
        } else if (choice == 0) {
            c_ch0++;
        } else if (choice == 1) {
            c_ch1++;
        } else if (choice == 2) {
            c_ch2++;
        } else {
            c_chbig++;
        }
    }
    if (rr != rc) {
        fprintf(stderr, "func_80066764: step %d state %d flags 0x%08X: returned %d, expected %d\n", step, state, flags, rr, rc);
    }
    FT_CHECK(rr == rc);
    d = sf_diff(&want_c);
    if (d != 0) {
        fprintf(stderr, "func_80066764: step %d state %d flags 0x%08X block 0x%X rec 0x%X: memory differs at 0x%X\n", step, state, flags, blockword, recflags, d - 1);
    }
    FT_CHECK(d == 0);
}

/* two literal rows: a complete expected work block, flag word and chosen card; the starting image is hand-built (the bytes not named are 0xA5) */
static void literal_rows(void) {
    /* row 1: step 1, state 1, choice 1 with bit 30: block [active 0x1111, mode 0x2222, state 1, sub 7, step 1, flag 0x55, edge 0x3333, pad 0x4444, timer 0x66666666,
     * wait 0x77777777] becomes sub 1, step 0 and flag 0 (one halfword store), the rest unchanged; D_80098A48 := 1; D_80098A58 unchanged */
    static const u8 IN1[0x14] = {0x11, 0x11, 0x22, 0x22, 0x01, 0x07, 0x01, 0x55, 0x33, 0x33, 0x44, 0x44, 0x66, 0x66, 0x66, 0x66, 0x77, 0x77, 0x77, 0x77};
    static const u8 OUT1[0x14] = {0x11, 0x11, 0x22, 0x22, 0x01, 0x01, 0x00, 0x00, 0x33, 0x33, 0x44, 0x44, 0x66, 0x66, 0x66, 0x66, 0x77, 0x77, 0x77, 0x77};
    /* row 2: step 1, choice 2: state 1 -> 3 only */
    static const u8 OUT2[0x14] = {0x11, 0x11, 0x22, 0x22, 0x03, 0x07, 0x01, 0x55, 0x33, 0x33, 0x44, 0x44, 0x66, 0x66, 0x66, 0x66, 0x77, 0x77, 0x77, 0x77};
    u32 r;

    for (r = 0; r < 2; r++) {
        u32 flags = r == 0 ? 0x40000001u : 0x40000002u;

        memset(ps1ram + 0x98900, 0xA5, 0x40);
        memcpy(ps1ram + WORK, IN1, sizeof(IN1));
        *(u32 *)(ps1ram + SF_FLAGS) = flags;
        *(u8 *)(ps1ram + SF_CHOSEN) = 0xA5;
        *(u32 *)(ps1ram + SF_BLOCK) = 0;
        FT_CHECK(func_80066764(ps1ram + WORK) == 1);
        FT_CHECK(memcmp(ps1ram + WORK, r == 0 ? OUT1 : OUT2, 0x14) == 0);
        FT_CHECK(*(u32 *)(ps1ram + SF_FLAGS) == flags);
        FT_CHECK(*(u8 *)(ps1ram + SF_CHOSEN) == (r == 0 ? 1 : 0xA5));
        FT_CHECK(ps1ram[0x98900] == 0xA5 && ps1ram[WORK + 0x14] == 0xA5 && ps1ram[WORK - 1] == 0xA5);
    }
    /* row 3: step 0, state 1, the slots and flag word cleared first: the three texts are started, the flag word becomes 0x8E000000 and the step 1 */
    {
        static const u32 TX[3] = {PS1_KSEG0_BASE + 0x101000u, PS1_KSEG0_BASE + 0x102000u, PS1_KSEG0_BASE + 0x103000u};
        u32 s, i;

        memset(ps1ram + SF_REC - 0x20, 0xA5, 5 * SF_RECLEN + 0x40);
        for (i = 0; i < 5; i++) {
            *(u32 *)(ps1ram + SF_REC + i * SF_RECLEN) = 0;
        }
        memset(ps1ram + SF_Q, 0, 0x100);
        *(u32 *)(ps1ram + SF_TAILW) = PS1_KSEG0_BASE + SF_Q;
        *(u32 *)(ps1ram + SF_BLOCK) = 0;
        memcpy(ps1ram + WORK, IN1, sizeof(IN1));
        ps1ram[WORK + 6] = 0;
        *(u32 *)(ps1ram + SF_FLAGS) = 0x00000000u;
        memcpy(ps1ram + A_CAEC, &TX[0], 4);
        memcpy(ps1ram + A_CAF0, &TX[1], 4);
        memcpy(ps1ram + A_CAF4, &TX[2], 4);
        FT_CHECK(func_80066764(ps1ram + WORK) == 1);
        FT_CHECK(ps1ram[WORK + 6] == 1 && ps1ram[WORK + 4] == 1 && ps1ram[WORK + 5] == 7 && ps1ram[WORK + 7] == 0x55);
        FT_CHECK(*(u32 *)(ps1ram + SF_FLAGS) == 0x8E000000u);
        for (s = 0; s < 3; s++) {
            u32 rec = SF_REC + s * SF_RECLEN;

            FT_CHECK(*(u32 *)(ps1ram + rec) == (1u << 31));
            FT_CHECK(*(u32 *)(ps1ram + rec + 0x48) == TX[s] && *(u32 *)(ps1ram + rec + 0x6C) == TX[s] && *(u32 *)(ps1ram + rec + 0x14) == TX[s]);
            FT_CHECK(*(u32 *)(ps1ram + rec + 0x44) == 0 && ps1ram[rec + 0x78] == 0x80 && ps1ram[rec + 0x3A] == 2 && ps1ram[rec + 0x3D] == 3 && ps1ram[rec + 0x3F] == 1);
            FT_CHECK(*(u16 *)(ps1ram + rec + 0xC2) == 0xFF);
        }
        FT_CHECK(*(u32 *)(ps1ram + SF_REC + 3 * SF_RECLEN) == 0 && *(u32 *)(ps1ram + SF_REC + 4 * SF_RECLEN) == 0);
        FT_CHECK(*(u16 *)(ps1ram + SF_REC + 3 * SF_RECLEN + 0xC2) == 0xFF);
        FT_CHECK(*(u32 *)(ps1ram + SF_TAILW) == PS1_KSEG0_BASE + SF_Q); /* nothing was queued */
    }
}

static int sweep(u32 n) {
    static const s32 STEPS[] = {0, 1, 2, 3, 127, -1, -128, 0x40};
    static const s32 STATES[] = {1, 0, 2, 3, 4, -1, 5, 0x40};
    u32 i;

    nbad = 0;
    for (i = 0; i < n; i++) {
        u32 r = sf_rng();
        s32 step = (r & 8u) ? (s32)(sf_rng() & 1u) : STEPS[(r >> 8) % 8u];
        s32 state = STATES[(r >> 12) % 8u];
        u32 flags = sf_rng();
        u32 blockword = (r & 0x10u) ? 0u : (sf_rng() | 1u);

        if (r & 0x20u) {
            flags |= 0x40000000u;
        } else if (r & 0x40u) {
            flags &= ~0x40000000u;
        }
        if (r & 0x80u) {
            flags = (flags & ~0xFFu) | (sf_rng() % 5u);
        }
        run_case(step, state, flags, blockword, (r & 0x100000u) ? (sf_rng() & 0x1Fu) : 0, flaw != 0);
    }
    return nbad;
}

void functest_func_80066764(void) {
    static const s32 STEPS[] = {0, 1, 2, 3, 127, -1, -128};
    static const s32 STATES[] = {1, 0, 2, 3, 4, -1};
    u32 a, b, c, i;
    int bad;

    flaw = 0;
    c_start1 = c_start0 = c_blocked = c_run_enq = c_ch0 = c_ch1 = c_ch2 = c_chbig = c_nochoice = c_other_step = 0;
    ncalls = 0;
    literal_rows();
    for (a = 0; a < sizeof(STEPS) / sizeof(STEPS[0]); a++) {
        for (b = 0; b < sizeof(STATES) / sizeof(STATES[0]); b++) {
            for (c = 0; c < 256; c++) {
                run_case(STEPS[a], STATES[b], 0x40000000u | c, 0, 0, 0);
                run_case(STEPS[a], STATES[b], 0xBFFFFF00u | c, (c & 1u) ? 3u : 0u, c & 0x1Fu, 0);
            }
        }
    }
    FT_CHECK(sweep(4000) == 0);
    FT_CHECK(ncalls > 8000);
    FT_CHECK(c_start1 > 300 && c_start0 > 300 && c_blocked > 200 && c_run_enq > 200);
    FT_CHECK(c_ch0 > 50 && c_ch1 > 50 && c_ch2 > 50 && c_chbig > 1000 && c_nochoice > 500 && c_other_step > 500);

    for (i = 1; i <= FLAW_MAX; i++) {
        flaw = (int)i;
        sf_quiet = 1;
        bad = sweep(400);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "func_80066764: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;
}
