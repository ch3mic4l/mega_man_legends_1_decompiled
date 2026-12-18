/* Equivalence test of `Card_choose_card` (MATCHING since m7-swfix25; src/main/game_80064060.c): the card screens' sub-state 0, the card choice (the title's Continue shows it
 * first). Group C of the card design. It is a step function on the work block at Card_screen_work (active u16 +0, mode u16 +2, state s8 +4, sub s8 +5, step s8 +6,
 * flag byte +7, pad edge u16 +8, pad u16 +0xA, timer s32 +0xC, wait s32 +0x10). Its callees run for real: Moji_work_stop_all and Moji_start_slot_message (the text slots;
 * 5382C's own test is Moji_start_slot_message.c) and, through them, Cd_enqueue_2; the models of those (screenfix.h) only predict what they leave behind.
 * The expectation comes from the original asm, read instruction by instruction (Card_choose_card.s of the matching build's split):
 *
 *   - step = the SIGNED byte +6 (lb): 0 starts the screen, 1 goes to the choice test, anything else returns 1 at once (v0 = 1 from the delay slot);
 *   - step 0: Moji_work_stop_all(); then the SIGNED byte +4 (the state) is compared with 1: equal: Moji_start_slot_message(0, word Card_save_heading_message, -1), (1, Card_save_choose_card_message_1, -1),
 *     (2, Card_save_choose_card_message_2, -1); else (0, Card_load_heading_message, -1), (1, Card_load_choose_card_message_1, -1), (2, Card_load_choose_card_message_2, -1); then the byte +6 (lbu) + 1 is stored (sb) and the code runs on
 *     into the choice test;
 *   - the choice test: D_80098A58 is loaded again (after the calls) and ANDed with 0x40000000: clear: return 1; set: the low byte (andi 0xFF, so 0..255; the
 *     bltz after it never fires) is the choice: below 2 (slti): byte +5 := 1, halfword +6 := 0 (step and flag byte at once), byte Card_selected_port := the choice
 *     (sb, gp); equal to 2: byte +4 := 3; anything else: nothing; every path returns 1.
 *
 * Two independent expectations per case: (1) by construction: "step 0 starts the screen's three texts after clearing the slots and moves on; step 1 (or 0
 * after starting) reads the choice: 0 or 1 selects that card (sub-state 1, step and flag cleared, choice remembered), 2 sets state 3"; (2) `asm_model()`, the
 * asm's loads and stores in the asm's order on a shadow image (Moji_work_stop_all and Moji_start_slot_message by screenfix.h's models, which follow their asm). Neither calls
 * the C. Windows: the work block with margins, the text slots, queue, tail word, D_80098A58/Card_selected_port, Frame_skip_scene_draw, the six text words; every byte of every
 * window is compared after the call, and ALL of ps1ram and ALL of the scratchpad against the pre-image plus the expected changes (screenfix.h `sf_diff`, whose stray-store controls at 0x1EFFFF and in the
 * scratchpad go through the detection function and must return the injected byte's exact offset, on every case). The eight literal rows also compare the scratchpad
 * (a known pattern) against a pre-image taken immediately before each production call (`lit_call`), with three scratchpad stray-byte controls per row through the same
 * comparison (`sf_sp_find`). The literal rows (choice 1/2, nothing, and the starts) are complete 2 MiB images: the pre-image plus explicit deltas written from the asm; from each
 * row's pre-image BOTH models run first (`lit_models`: windows loaded from the row, the full RAM result rebuilt as the pre-image with the window bytes laid over it),
 * and their returns and complete images must equal the literal image before the C runs; each flawed `asm_model` is run on the same rows and every one of the nine
 * must fail at least one literal image.
 * Cases: step in {0, 1, 2, 3, 127, -1, -128} x state in {1, 0, 2, 3, 4, -1} x the 256 choices x bit 30 set/clear x Frame_skip_scene_draw zero/nonzero x running texts, then a
 * seeded sweep; path counters; flawed-model controls. Bounds of the fixtures: a work block address other than Card_screen_work is not tested (the screens always get
 * that one); the state takes the six listed values and the step the seven listed, not every byte; the full 256-choice sweep runs with bit 30 set and the other
 * flag-word bits clear (the seeded sweep varies the other bits); only choices 0 and 1 select a card here (the byte Card_selected_port), so the selected-record and
 * card-operation paths of the chosen card belong to Card_load_slots's test; the queue starts empty (running texts are set per case, the queue is not varied).
 * The flag byte +7, the timer and the wait counter are carried through untouched on every path (the random block shows a store). */
#include "functest.h"
#include "ramimg.h"
#include "screenfix.h"

s32 Card_choose_card(void *w);

#define WORK SF_WORK
#define TXT 0x0008CAE0u /* the six text words Card_save_heading_message .. Card_load_choose_card_message_2 */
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
    rr = Card_choose_card(ps1ram + WORK);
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
        fprintf(stderr, "Card_choose_card: step %d state %d flags 0x%08X: returned %d, expected %d\n", step, state, flags, rr, rc);
    }
    FT_CHECK(rr == rc);
    d = sf_diff(&want_c);
    if (d != 0) {
        fprintf(stderr, "Card_choose_card: step %d state %d flags 0x%08X block 0x%X rec 0x%X: memory differs at 0x%X\n", step, state, flags, blockword, recflags, d - 1);
    }
    FT_CHECK(d == 0);
}

/* LITERAL IMAGES of all 2 MiB of ps1ram (ramimg.h): the prepattern is 0xA5 in every byte, the named setup below, and the expectation is that image plus explicit
 * deltas written from the asm; nothing in the expectation is computed by the C or by the models. Rows 1-2: the choice (step 1, bit 30, choice 1 and 2); row 3 and 4:
 * step 0 starts the three texts (state 1: the load set; state 0: the other set) with the slots cleared first; row 5: step 0 with Frame_skip_scene_draw nonzero (no text is
 * started, the slots are still cleared); row 6: step 0 with running texts in slots 1 and 3 (one Cd_enqueue_2 record, then the start). */
static const u8 IN1[0x14] = {0x11, 0x11, 0x22, 0x22, 0x01, 0x07, 0x01, 0x55, 0x33, 0x33, 0x44, 0x44, 0x66, 0x66, 0x66, 0x66, 0x77, 0x77, 0x77, 0x77};

static void lit_prepare(const u8 *work, u32 flags, u32 block) {
    u32 i;

    memset(ps1ram, 0xA5, PS1_RAM_SIZE);
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) { /* the scratchpad: a known, non-uniform pattern */
        g_scratch[i] = (u8)(i * 37u + 11u);
    }
    memcpy(ps1ram + WORK, work, 0x14);
    *(u32 *)(ps1ram + SF_FLAGS) = flags;
    *(u32 *)(ps1ram + SF_BLOCK) = block;
    for (i = 0; i < 5; i++) {
        *(u32 *)(ps1ram + SF_REC + i * SF_RECLEN) = 0;
    }
    memset(ps1ram + SF_Q, 0, 0x100);
    *(u32 *)(ps1ram + SF_TAILW) = PS1_KSEG0_BASE + SF_Q;
}

/* Both models from the row's pre-image, before the C runs: the windows are loaded from ps1ram (the row's pre-image, ri_pre), `by_construction` and `asm_model` each
 * run on their own copy, and the full 2 MiB result is rebuilt as the pre-image with the window bytes of that model's result laid over it (every byte outside the
 * windows is the pre-image's: a model store outside them stops the test in screenfix.h). Return and complete image must equal the literal expectation (ri_exp, set by the
 * row from the asm), and the comparison's own stray-store control must reject a flipped byte. */
static SfImg lm_c, lm_m;
static u8 lm_img[PS1_RAM_SIZE];

static void lm_from_ram(SfImg *m) {
    u32 w;

    windows(m);
    for (w = 0; w < m->n; w++) {
        memcpy(m->buf + m->at[w], ps1ram + m->lo[w], m->len[w]);
    }
}
static void lm_rebuild(const SfImg *m) {
    u32 w;

    memcpy(lm_img, ps1ram, PS1_RAM_SIZE);
    for (w = 0; w < m->n; w++) {
        memcpy(lm_img + m->lo[w], m->buf + m->at[w], m->len[w]);
    }
}
static unsigned lm_detect[FLAW_MAX + 1]; /* per flawed model: the literal rows whose expected image it fails to reproduce */
static void lit_models(const char *what) {
    s32 rc, rm;
    unsigned fl;

    FT_CHECK(flaw == 0);
    lm_from_ram(&lm_c);
    lm_m = lm_c;
    rc = by_construction(&lm_c);
    rm = asm_model(&lm_m);
    FT_CHECK(rc == 1 && rm == 1);
    lm_rebuild(&lm_c);
    FT_CHECK(ri_report(what, lm_img) == 0);
    FT_CHECK(ri_control(lm_img) == 0);
    lm_rebuild(&lm_m);
    FT_CHECK(ri_report(what, lm_img) == 0);
    FT_CHECK(ri_control(lm_img) == 0);
    /* the flawed models on the same row: each defect that the row exercises must make the literal comparison fail (asserted per flaw after all the rows) */
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        flaw = (int)fl;
        sf_quiet = 1;
        lm_from_ram(&lm_m);
        rm = asm_model(&lm_m);
        lm_rebuild(&lm_m);
        sf_quiet = 0;
        flaw = 0;
        if (rm != 1 || ri_diff(lm_img) != 0) {
            lm_detect[fl]++;
        }
    }
}

/* The production call of a literal row. The scratchpad pre-image `lit_sp_pre` is taken here, immediately before the call and from the scratchpad as the row left it (not
 * after the row, not from a model): the scratchpad is expected unchanged by the call, and lit_judge compares all 8 KiB of it against this copy (finding 1 of the T8f r2
 * review: the eight literal rows used to compare RAM only). */
static u8 lit_sp_pre[PS1_SCRATCH_SIZE];
static u32 lit_sp_ctl;

static s32 lit_call(void) {
    memcpy(lit_sp_pre, g_scratch, PS1_SCRATCH_SIZE);
    return Card_choose_card(ps1ram + WORK);
}

static void lit_judge(const char *what) {
    static const u32 SP_AT[3] = {0, 0x40, SF_SP_STRAY};
    u32 d = ri_report(what, ps1ram), k, sp;

    FT_CHECK(d == 0);
    /* the scratchpad against the pre-image taken before the call: the same sf_sp_find the controls below go through */
    sp = sf_sp_find(lit_sp_pre);
    if (sp != 0) {
        fprintf(stderr, "%s: the scratchpad differs from its pre-image at 0x%X\n", what, sp - 1);
        memcpy(g_scratch, lit_sp_pre, PS1_SCRATCH_SIZE); /* restoration, after the detection */
    }
    FT_CHECK(sp == 0);
    /* the comparison itself: a store outside everything the function names (the last byte of RAM, 0x1EFFFF) must be rejected, and so must one next to each delta */
    FT_CHECK(ri_control(ps1ram) == 0);
    ps1ram[SF_STRAY] ^= 1u;
    FT_CHECK(ri_diff(ps1ram) == SF_STRAY + 1u);
    ps1ram[SF_STRAY] ^= 1u;
    /* the scratchpad collateral-store controls: a stray byte (first, a middle one, the last) after the call must make the same comparison return exactly its offset */
    for (k = 0; k < 3; k++) {
        g_scratch[SP_AT[k]] ^= 1u;
        sp = sf_sp_find(lit_sp_pre);
        g_scratch[SP_AT[k]] ^= 1u;
        FT_CHECK(sp == SP_AT[k] + 1u);
        lit_sp_ctl++;
    }
}

static void literal_rows(void) {
    static const u32 TX[3] = {PS1_KSEG0_BASE + 0x101000u, PS1_KSEG0_BASE + 0x102000u, PS1_KSEG0_BASE + 0x103000u};
    static const u32 TY[3] = {PS1_KSEG0_BASE + 0x111000u, PS1_KSEG0_BASE + 0x112000u, PS1_KSEG0_BASE + 0x113000u};
    u32 r, s;

    /* rows 1 and 2: step 1, state 1, bit 30 set */
    for (r = 0; r < 2; r++) {
        u32 flags = r == 0 ? 0x40000001u : 0x40000002u;

        lit_prepare(IN1, flags, 0);
        *(u8 *)(ps1ram + SF_CHOSEN) = 0xA5;
        ri_begin();
        if (r == 0) {
            /* sub := 1, step and flag byte := 0 (one halfword store), Card_selected_port := the choice; everything else, D_80098A58 included, unchanged */
            ri_set8(WORK + 5, 1);
            ri_set16(WORK + 6, 0);
            ri_set8(SF_CHOSEN, 1);
        } else {
            ri_set8(WORK + 4, 3); /* state := 3 only */
        }
        lit_models(r == 0 ? "Card_choose_card literal choice 1 (models)" : "Card_choose_card literal choice 2 (models)");
        FT_CHECK(lit_call() == 1);
        lit_judge(r == 0 ? "Card_choose_card literal choice 1" : "Card_choose_card literal choice 2");
    }
    /* row 2b: step 1, choice 0x80 and bit 30 clear: nothing changes at all */
    for (r = 0; r < 2; r++) {
        lit_prepare(IN1, r == 0 ? 0x40000080u : 0x00000001u, 0);
        ri_begin();
        lit_models("Card_choose_card literal nothing (models)");
        FT_CHECK(lit_call() == 1);
        lit_judge("Card_choose_card literal nothing");
    }
    /* rows 3-6: step 0 */
    for (r = 0; r < 4; r++) {
        u8 in[0x14];
        const u32 *tx = r == 1 ? TY : TX;
        u32 block = r == 2 ? 1u : 0u;

        memcpy(in, IN1, sizeof(in));
        in[4] = (r == 1) ? 0x00 : 0x01; /* the state: 1 = the load set, anything else the other set */
        in[6] = 0;
        lit_prepare(in, 0, block);
        memcpy(ps1ram + A_CAEC, &TX[0], 4);
        memcpy(ps1ram + A_CAF0, &TX[1], 4);
        memcpy(ps1ram + A_CAF4, &TX[2], 4);
        memcpy(ps1ram + A_CB40, &TY[0], 4);
        memcpy(ps1ram + A_CB44, &TY[1], 4);
        memcpy(ps1ram + A_CB48, &TY[2], 4);
        if (r == 3) {
            *(u32 *)(ps1ram + SF_REC + 1 * SF_RECLEN) = 0x00040000u;
            *(u32 *)(ps1ram + SF_REC + 3 * SF_RECLEN) = 0x00040000u | 0x5u;
        }
        ri_begin();
        /* the five slots are cleared first (flags 0, halfword +0xC2 := 0xFF); the two running ones of row 6 queue one record {2, 0, 1, 0} (the scan finds nothing to
         * remove) and the tail moves on by 0x10 */
        for (s = 0; s < 5; s++) {
            ri_set32(SF_REC + s * SF_RECLEN, 0);
            ri_set16(SF_REC + s * SF_RECLEN + 0xC2, 0xFF);
        }
        if (r == 3) {
            ri_set32(SF_Q + 0, 2);
            ri_set32(SF_Q + 4, 0);
            ri_set32(SF_Q + 8, 1);
            ri_set32(SF_Q + 12, 0);
            ri_set32(SF_TAILW, PS1_KSEG0_BASE + SF_Q + 0x10u);
        }
        if (block == 0) {
            for (s = 0; s < 3; s++) {
                ri_started(SF_REC + s * SF_RECLEN, tx[s]);
            }
            ri_set32(SF_FLAGS, 0x8E000000u); /* bit 31 and the bits of slots 0, 1, 2 (0x08000000 >> s) */
            ri_set16(SF_REC4 + 0xC2, 0xFF);
        }
        ri_set8(WORK + 6, 1); /* the step; bit 30 of the flag word is clear, so no choice is read */
        lit_models("Card_choose_card literal start (models)");
        FT_CHECK(lit_call() == 1);
        lit_judge("Card_choose_card literal start");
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

void functest_Card_choose_card(void) {
    static const s32 STEPS[] = {0, 1, 2, 3, 127, -1, -128};
    static const s32 STATES[] = {1, 0, 2, 3, 4, -1};
    u32 a, b, c, i;
    int bad;

    flaw = 0;
    c_start1 = c_start0 = c_blocked = c_run_enq = c_ch0 = c_ch1 = c_ch2 = c_chbig = c_nochoice = c_other_step = 0;
    ncalls = 0;
    lit_sp_ctl = 0;
    memset(lm_detect, 0, sizeof(lm_detect));
    literal_rows();
    for (i = 1; i <= FLAW_MAX; i++) {
        if (lm_detect[i] == 0) {
            fprintf(stderr, "Card_choose_card: flawed model %u is not rejected by any literal image\n", i);
        }
        FT_CHECK(lm_detect[i] > 0); /* every flawed model fails at least one complete literal image */
    }
    FT_CHECK(lit_sp_ctl == 8u * 3u); /* the scratchpad controls ran in every literal row */
    sf_snapshot(); /* the pre-image of the cases: all of ps1ram is compared after each call (sf_diff) */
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
            fprintf(stderr, "Card_choose_card: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;
}
