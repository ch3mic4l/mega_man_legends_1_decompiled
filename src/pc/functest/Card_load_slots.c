/* DATA-OK: test fixture, not game data (formula bytes, synthetic card images, offsets only). */
/* Equivalence test of the FUNCTIONAL `Card_load_slots` (src/main/game_80064060.c): the card screens' sub-state 1, loading the five save slots from the card
 * (Group C of the card design). A step function on the work block at Card_screen_work (state s8 +4, sub s8 +5, step s8 +6, flag byte +7, timer s32 +0xC). Its callees
 * run for real: the text helpers Moji_work_stop_all / Moji_start_slot_message and Save_slots_init (which sets the five records up) and the card layer's load, Card_file_read,
 * on the real HLE (libcard.c over card_model.c) with a formula image per case, as in T7 (cardfix.h).
 *
 * The expectation is the original asm, read instruction by instruction (Card_load_slots.s of the matching build's split), written as `model()` below in the asm's
 * order, a client of the card layer MODEL (cardfix.c: Card_file_read written again from the asm, not from the C) and of the real text helpers:
 *   - step = the SIGNED byte +6: 1 the wait, 0 the start, 2, 3, anything else returns 1 at once;
 *   - step 0: Moji_work_stop_all(); text 0 from Card_save_heading_message when the signed state is 1 else Card_load_heading_message; text 1 from the word Card_port_messages[Card_selected_port]; text 2 from
 *     Card_reading_slots_message (all Moji_start_slot_message(slot, word, -1)); the timer (+0xC) := 0xF; the step byte + 1 stored; Save_slots_init(); return 1;
 *   - step 1: the timer (a signed word) - 1 is stored; nonzero: return 1; else for each of the five records (0xBAF38 + 0x180 * i): the result of
 *     Card_file_read(Card_selected_port, name Save_file_names[i], record, 0x180) + 1 selects (unsigned < 6): 0 byte +0x109 := 1, missing count++; 1 the 13-byte buffer of the slot
 *     (Save_slot_label_buffers[i]) := the row 13 * record[0x100] of Save_location_labels, the 8-byte buffer (Save_slot_time_buffers[i]) := record[0x101..8], +0x109 := 0; 2 sub := 2, halfword +6 := 0
 *     (step and flag byte), return 0; 3 bad count++, at 5 sub := 3 (as 2), else the 13 bytes from Save_slot_no_space_label and the 8 bytes of Save_slot_blank_time_glyphs to both the record's
 *     +0x101.. and the 8-byte buffer, +0x109 := 2, +0x100 := 0; 4 and anything else: the 13 bytes of Save_slot_read_error_label, the 8 of Save_slot_blank_time_glyphs to both, the flag byte
 *     +7 := 1, +0x109 := 3; 5 sub := 4 (as 2); after the loop: the signed state 2 with all five missing: sub := 6 (as 2); else step + 1, return 1;
 *   - step 2: flag byte nonzero: Moji_start_slot_message(2, Card_slot_read_error_message, -1) and step + 1; else sub := 5 and the halfword +6 := 0; return 1;
 *   - step 3: D_80098A58 & 0x80000: sub := 5 and the halfword +6 := 0; return 1.
 * Two independent views: the model, and literal rows (below): each is a COMPLETE expected image of all 2 MiB of ps1ram (ramimg.h: the pre-image plus explicit deltas
 * from the asm: the work bytes and timer, the text records and flag word, the five records, the buffers, the sound/other words untouched) that the C and the model must
 * both equal byte for byte, with the comparison's stray-store control. The comparison of `run` runs the C on the production layer and the model on the model layer from
 * the same fresh world and compares the transcript (return and the four work bytes of every pass), the events, the clock, both card images and ALL of ps1ram.
 * Worlds: a card of five kinds in the chosen slot (fresh, full, unformatted, absent, fresh swapped after boot: the NEW branch) x each of the five files absent, good
 * or short (a size under 0x180: the read fails) x the state, sub, step, timer, flag byte, D_80098A58 bits and the number of passes; seeded sweep; path counters;
 * flawed-model controls. Bounds of the fixtures: the record's row byte (+0x100) is 0..30 (the table has 31 rows of 13 bytes before the next table: rows above 30 are
 * not generated), the chosen card slot 0 or 1 (the screens reach no other), the five files DASH0..4 (one record each, all five visited by every load pass), the
 * steps are the listed ones (0..3, others sampled); the world's stage/sound/kernel areas are those of build_world. */
#include "cardscreen.h"
#include "ramimg.h"
#include <stdlib.h>

s32 Card_load_slots(void *w);

static Params P;
static u8 pre_ram[PS1_RAM_SIZE]; /* ps1ram as the world left it, before the first pass: the pre-image of the literal images */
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
        Moji_work_stop_all();
        if ((s8)W8(4) == 1) {
            Moji_start_slot_message(0, R32(0x8CAEC), -1);
        } else {
            Moji_start_slot_message(0, R32(0x8CB40), -1);
        }
        Moji_start_slot_message(1, R32(0x8CAF8 + 4 * (flaw == 5 ? 1u : (u32)ps1ram[A_CHOSEN])), -1);
        Moji_start_slot_message(2, R32(0x8CB00), -1);
        W32(0xC) = flaw == 1 ? 0xE : 0xF;
        W8(6) = (u8)(W8(6) + 1);
        Save_slots_init();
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
            Moji_start_slot_message(2, R32(0x8CB38), -1);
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
    memcpy(pre_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < P.npass; k++) {
        r = L == &cf_layer_c ? Card_load_slots(ps1ram + WORK) : model(L);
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
                fprintf(stderr, "Card_load_slots: case %u (kind %d slot %d state %d step %d): %s\n", i, p.kind, p.slot, p.state, p.step, d);
                FT_CHECK(d == NULL);
            }
            bad++;
        }
    }
    return bad;
}

/* ---- literal rows: complete images of all of ps1ram ---------------------------------------------------------------------------------- *
 * For each situation the expectation is an image of the 2 MiB: the pre-image (ps1ram as the world left it before the first pass, `pre_ram`) plus the explicit
 * deltas written below from the asm and from the formulas of cardscreen.h (file_byte, rec_pre, row_byte; the constant tables), nothing taken from the C, the
 * model or the observed result. Both the C run (oc.ram) and the model run (om.ram) must equal it in every byte, and the comparison has its own control
 * (ri_control: a stray store outside every delta, at the last byte of RAM and next to each delta, must be rejected). The returns and the four work bytes of
 * each pass are checked as before. */
#define TXT_BASE (PS1_KSEG0_BASE + 0x10A000u) /* put_screen_data: the text words are TXT_BASE + 2 * their address */
#define TXTW(a) (TXT_BASE + 2u * (a))

/* the record of a good file i (row byte r): the file's bytes, +0x100 the row byte, +0x109 cleared */
static void d_good(int i, u32 r) {
    u32 k, j;

    for (k = 0; k < 0x180; k++) {
        ri_set8(REC(i) + k, k == 0x100 ? (u8)r : (k == 0x109 ? 0 : file_byte(i, k)));
    }
    for (k = 0; k < 13; k++) {
        ri_set8(BUF13_AT + (u32)i * 0x20 + 2 + k, row_byte(13 * r + k));
    }
    for (j = 0; j < 8; j++) {
        ri_set8(BUF8_AT + (u32)i * 0x10 + j, file_byte(i, 0x101 + j));
    }
}
/* the defaults of a record whose file is short (Save_slot_read_error_label, Save_slot_blank_time_glyphs; +0x109 3, the flag byte is the caller's) or bad (Save_slot_no_space_label; +0x109 2, +0x100 0) */
static void d_default(int i, int bad) {
    u32 k;

    for (k = 0; k < 13; k++) {
        ri_set8(BUF13_AT + (u32)i * 0x20 + 2 + k, (u8)((bad ? 0x30 : 0x50) + k));
    }
    for (k = 0; k < 8; k++) {
        ri_set8(REC(i) + 0x101 + k, (u8)(0x70 + k));
        ri_set8(BUF8_AT + (u32)i * 0x10 + k, (u8)(0x70 + k));
    }
    ri_set8(REC(i) + 0x109, bad ? 2 : 3);
    if (bad) {
        ri_set8(REC(i) + 0x100, 0);
    }
}
static void d_work(int sub, int step, int flag7, u32 timer) {
    if (sub >= 0) {
        ri_set8(WORK + 5, (u8)sub);
    }
    ri_set8(WORK + 6, (u8)step);
    ri_set8(WORK + 7, (u8)flag7);
    ri_set32(WORK + 0xC, timer);
}

/* run `p` (C against the model: the same checks as the sweep), then judge both final images against the expectation built by `ri_*` since ri_begin_from */
static void lit_run(const Params *p) {
    FT_CHECK(run(p) == NULL);
    ri_begin_from(pre_ram);
}
static void lit_judge(const char *what) {
    FT_CHECK(ri_report(what, oc.ram) == 0);
    FT_CHECK(ri_report(what, om.ram) == 0);
    FT_CHECK(ri_control(oc.ram) == 0);
}

/* Save_slots_init (with Save_header_build) on the five save records and buffers: Save_header_build: 53 43 11 01, the 0x40 bytes of Save_header_title at +4, 28 zeros from +0x44,
 * 0x20 bytes of Save_header_palette at +0x60, 0x80 of Save_header_icon at +0x80; then +0x109 and +0x100 cleared, the row 0 bytes to the 13-byte buffer, Save_slot_blank_time_glyphs to +0x101.. and
 * the 8-byte buffer, Moji_slot_and_weapon_glyphs[i] to the byte before the 13-byte buffer's pointer */
static void d_setup_records(void) {
    u32 i, k;

    for (i = 0; i < 5; i++) {
        ri_set8(REC(i) + 0, 0x53);
        ri_set8(REC(i) + 1, 0x43);
        ri_set8(REC(i) + 2, 0x11);
        ri_set8(REC(i) + 3, 0x01);
        for (k = 0; k < 0x40; k++) {
            ri_set8(REC(i) + 4 + k, (u8)(0x21 + k)); /* Save_header_title: put_screen_data's title bytes */
        }
        for (k = 0; k < 0x1C; k++) {
            ri_set8(REC(i) + 0x44 + k, 0);
        }
        for (k = 0; k < 0x20; k++) {
            ri_set8(REC(i) + 0x60 + k, ri_pre[0x8FA3Cu + k]); /* Save_header_palette: not written by the world, whatever the pre-image holds (zero) */
        }
        for (k = 0; k < 0x80; k++) {
            ri_set8(REC(i) + 0x80 + k, ri_pre[0x8F9BCu + k]); /* Save_header_icon */
        }
        ri_set8(REC(i) + 0x100, 0);
        ri_set8(REC(i) + 0x109, 0);
        for (k = 0; k < 8; k++) {
            ri_set8(REC(i) + 0x101 + k, (u8)(0x70 + k));
            ri_set8(BUF8_AT + i * 0x10 + k, (u8)(0x70 + k));
        }
        for (k = 0; k < 13; k++) {
            ri_set8(BUF13_AT + i * 0x20 + 2 + k, row_byte(k));
        }
        ri_set8(BUF13_AT + i * 0x20, (u8)(0xC0 + i));
    }
}

static void literal_rows(void) {
    Params p;
    u32 i;

    /* 1: all five good: records read from the files, the buffers from the rows (by the +0x100 byte), step 2, timer 0, return 1 */
    p = base();
    lit_run(&p);
    for (i = 0; i < 5; i++) {
        d_good((int)i, i + 1);
    }
    d_work(-1, 2, 0, 0);
    lit_judge("Card_load_slots literal 1");
    FT_CHECK(oc.v[0] == 1 && oc.v[1] == 1 && oc.v[2] == 3 && oc.v[3] == 2 && oc.v[4] == 0);
    /* 2: state 2, all five absent: each +0x109 = 1; sub 6, step and flag cleared, return 0 */
    p = base();
    p.state = 2;
    p.flag7 = 1;
    for (i = 0; i < 5; i++) {
        p.fk[i] = 0;
    }
    lit_run(&p);
    for (i = 0; i < 5; i++) {
        ri_set8(REC(i) + 0x109, 1);
    }
    d_work(6, 0, 0, 0);
    lit_judge("Card_load_slots literal 2");
    FT_CHECK(oc.v[0] == 0 && oc.v[1] == 2 && oc.v[2] == 6 && oc.v[3] == 0 && oc.v[4] == 0);
    /* the same with state 1: all absent is not the end: step 2, the flag byte unchanged (1), return 1 */
    p.state = 1;
    lit_run(&p);
    for (i = 0; i < 5; i++) {
        ri_set8(REC(i) + 0x109, 1);
    }
    d_work(-1, 2, 1, 0);
    lit_judge("Card_load_slots literal 2b");
    FT_CHECK(oc.v[0] == 1 && oc.v[1] == 1 && oc.v[2] == 3 && oc.v[3] == 2 && oc.v[4] == 1);
    /* 3: no card in the slot: the first record gives "no card": sub 2, step and flag cleared, return 0; nothing else (records, buffers) touched */
    p = base();
    p.kind = 3;
    p.slot = 1;
    lit_run(&p);
    d_work(2, 0, 0, 0);
    lit_judge("Card_load_slots literal 3");
    FT_CHECK(oc.v[0] == 0 && oc.v[2] == 2 && oc.v[3] == 0);
    /* 4: an unformatted card: sub 4 */
    p = base();
    p.kind = 2;
    lit_run(&p);
    d_work(4, 0, 0, 0);
    lit_judge("Card_load_slots literal 4");
    FT_CHECK(oc.v[0] == 0 && oc.v[2] == 4 && oc.v[3] == 0);
    /* 5: the third file too short for 0x180 bytes: its record keeps its bytes but gets the defaults of Save_slot_read_error_label/Save_slot_blank_time_glyphs and +0x109 = 3; the flag byte is set;
     * the other four are read */
    p = base();
    p.fk[2] = 2;
    lit_run(&p);
    for (i = 0; i < 5; i++) {
        if (i == 2) {
            d_default(2, 0);
        } else {
            d_good((int)i, i + 1);
        }
    }
    d_work(-1, 2, 1, 0);
    lit_judge("Card_load_slots literal 5");
    FT_CHECK(oc.v[0] == 1 && oc.v[4] == 1 && oc.v[3] == 2);
    /* 6: a full card, all five absent: four times "no room" (the defaults of Save_slot_no_space_label, +0x109 2, +0x100 0), the fifth leaves for sub 3 with step and flag cleared */
    p = base();
    p.kind = 1;
    for (i = 0; i < 5; i++) {
        p.fk[i] = 0;
    }
    lit_run(&p);
    for (i = 0; i < 4; i++) {
        d_default((int)i, 1);
    }
    d_work(3, 0, 0, 0);
    lit_judge("Card_load_slots literal 6");
    FT_CHECK(oc.v[0] == 0 && oc.v[2] == 3 && oc.v[3] == 0 && oc.v[4] == 0);
    /* 7: step 2 with the flag byte set: Moji_start_slot_message(2, Card_slot_read_error_message, -1) starts text 2 (the record, the flag word 0x80000000 | 0x02000000, slot 4's halfword) and the
     * step becomes 3; clear: sub 5, step and flag cleared, no text */
    p = base();
    p.step = 2;
    p.flag7 = 1;
    lit_run(&p);
    ri_started(0x000BB6B8u + 2 * 0xC4u, TXTW(0x8CB38u));
    ri_set32(A_FLAGS, 0x82000000u);
    ri_set16(0x000BBA8Au, 0xFF);
    ri_set8(WORK + 6, 3);
    lit_judge("Card_load_slots literal 7");
    FT_CHECK(oc.v[0] == 1 && oc.v[3] == 3 && oc.v[2] == 3 && oc.v[4] == 1);
    p.flag7 = 0;
    lit_run(&p);
    ri_set8(WORK + 5, 5);
    ri_set8(WORK + 6, 0);
    lit_judge("Card_load_slots literal 7b");
    FT_CHECK(oc.v[0] == 1 && oc.v[2] == 5 && oc.v[3] == 0 && oc.v[4] == 0);
    /* 8: step 3: bit 19 of D_80098A58 clear: nothing at all changes; set: sub 5, step and flag byte cleared */
    p = base();
    p.step = 3;
    p.flag7 = 1;
    p.flags = 0xFFF7FFFFu;
    lit_run(&p);
    lit_judge("Card_load_slots literal 8");
    FT_CHECK(oc.v[0] == 1 && oc.v[2] == 3 && oc.v[3] == 3 && oc.v[4] == 1);
    p.flags = 0x00080000u;
    lit_run(&p);
    ri_set8(WORK + 5, 5);
    ri_set8(WORK + 6, 0);
    ri_set8(WORK + 7, 0);
    lit_judge("Card_load_slots literal 8b");
    FT_CHECK(oc.v[0] == 1 && oc.v[2] == 5 && oc.v[3] == 0 && oc.v[4] == 0);
    /* 9: step 0: Moji_work_stop_all clears the five text slots (halfword +0xC2 := 0xFF) and D_80098A58; texts 0 (state 1: Card_save_heading_message), 1 (Card_port_messages[Card_selected_port = 0]), 2
     * (Card_reading_slots_message) are started; the timer := 0xF, step 1; Save_slots_init sets the five save records up (Save_header_build: 53 43 11 01, the 0x40 bytes of Save_header_title,
     * 28 zeros from +0x44, 0x20 bytes of Save_header_palette at +0x60, 0x80 of Save_header_icon at +0x80; then +0x109 and +0x100 cleared, the row 0 bytes to the 13-byte buffer,
     * Save_slot_blank_time_glyphs to +0x101.. and the 8-byte buffer, Moji_slot_and_weapon_glyphs[i] to the byte before the 13-byte buffer's pointer), return 1 */
    p = base();
    p.step = 0;
    p.timer = 77;
    lit_run(&p);
    for (i = 0; i < 5; i++) {
        ri_set16(0x000BB6B8u + i * 0xC4u + 0xC2, 0xFF);
    }
    ri_started(0x000BB6B8u + 0 * 0xC4u, TXTW(0x8CAECu));
    ri_started(0x000BB6B8u + 1 * 0xC4u, TXTW(0x8CAF8u));
    ri_started(0x000BB6B8u + 2 * 0xC4u, TXTW(0x8CB00u));
    ri_set32(A_FLAGS, 0x8E000000u);
    ri_set32(0x000BB9C8u, 0);
    ri_set16(0x000BBA8Au, 0xFF);
    ri_set32(WORK + 0xC, 0xF);
    ri_set8(WORK + 6, 1);
    d_setup_records();
    lit_judge("Card_load_slots literal 9");
    FT_CHECK(oc.v[0] == 1 && oc.v[3] == 1);
    /* 10: the boundaries of the generator: chosen slot 1 and the row bytes 30, 29, 28, 27, 26 (the last rows of the table before another one begins) */
    p = base();
    p.slot = 1;
    for (i = 0; i < 5; i++) {
        p.row[i] = (int)(30 - i);
    }
    lit_run(&p);
    for (i = 0; i < 5; i++) {
        d_good((int)i, 30 - i);
    }
    d_work(-1, 2, 0, 0);
    lit_judge("Card_load_slots literal 10");
    FT_CHECK(oc.v[0] == 1 && oc.v[3] == 2);
    /* 11: step 0 with the chosen slot 1: text 1 comes from Card_port_messages[1]; state 0: text 0 from Card_load_heading_message */
    p = base();
    p.slot = 1;
    p.state = 0;
    p.step = 0;
    lit_run(&p);
    for (i = 0; i < 5; i++) {
        ri_set16(0x000BB6B8u + i * 0xC4u + 0xC2, 0xFF);
    }
    ri_started(0x000BB6B8u + 0 * 0xC4u, TXTW(0x8CB40u));
    ri_started(0x000BB6B8u + 1 * 0xC4u, TXTW(0x8CAFCu));
    ri_started(0x000BB6B8u + 2 * 0xC4u, TXTW(0x8CB00u));
    ri_set32(A_FLAGS, 0x8E000000u);
    ri_set32(0x000BB9C8u, 0);
    ri_set16(0x000BBA8Au, 0xFF);
    ri_set32(WORK + 0xC, 0xF);
    ri_set8(WORK + 6, 1);
    d_setup_records();
    lit_judge("Card_load_slots literal 11");
}

void functest_Card_load_slots(void) {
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
            fprintf(stderr, "Card_load_slots: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;
    cf_obs_free(&oc);
    cf_obs_free(&om);
}
