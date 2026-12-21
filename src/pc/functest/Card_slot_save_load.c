/* DATA-OK: test fixture, not game data (formula bytes, synthetic card images, offsets only). */
/* Equivalence test of `Card_slot_save_load` (MATCHING since m7-lane6big6, FUNCTIONAL before) (src/main/game_80064060.c): sub-state 5 of the card screens, the five save slots shown and one picked, then
 * the save (state 1: load, 2: save; Group C of the card design). A step function on the work block at Card_screen_work (state s8 +4, sub s8 +5, step s8 +6, flag byte +7,
 * timer s32 +0xC, wait s32 +0x10). Its callees run for real: the text helpers Moji_work_stop_all / Moji_start_slot_message, the sound call Sound_queue_command (a queue write), the
 * save-data packer Save_image_build, the checksums Save_image_seal / Save_image_check (their own tests: Save_image_seal.c, Save_image_check.c) and the card layer's
 * present?, save and load on the real HLE (libcard.c over card_model.c) with a formula image per case, as in T7 (cardfix.h).
 *
 * The expectation is the original asm, read instruction by instruction (Card_slot_save_load.s of the matching build's split), written as `model()` below in the asm's order,
 * a client of the card layer MODEL (cardfix.c) and of the real helpers (the checksum model of savesum.h stands in for Save_image_seal / Save_image_check):
 *   - step = the SIGNED byte +6, unsigned < 12 tested first (the jump table; 5..9 and the rest return 1 at once);
 *   - step 0: Moji_work_stop_all(); text 0 from Card_save_heading_message when the signed state is 1 else Card_load_heading_message; text 1 from the word Card_port_messages[Card_selected_port]; text 2 from Card_choose_slot_message;
 *     the wait (+0x10) := 0x1E; step + 1; return 1;
 *   - step 1: with bit 29 or 30 of D_80098A58 (0x60000000): the byte Save_selected_slot := the low byte of D_80098A58; a choice of 5: sub := 0, the halfword +6 := 0 (step and flag
 *     byte), the sound (0x83, 1, 0), return 1; else the record R = Save_slot_records + 0x180 * choice: state 2 needs byte R[0x109] == 0, state 1 needs it below 3 (unsigned), any
 *     other state fails; a failure is the sound (0x83, 1, 0), return 1; else the 13 bytes of the row 13 * R[0x100] of Save_location_labels go to the buffer D_8008D17C, the 8 bytes
 *     R[0x101..8] to D_8008D198, the byte Moji_slot_and_weapon_glyphs[Save_selected_slot] to the byte two before D_8008D17C, text 2 from Card_chosen_slot_message, text 3 from Card_save_confirm_prompt (state 1) or
 *     Card_load_confirm_prompt, step + 1, the sound (0x82, 1, 0), return 1. Without them: the wait: nonzero is counted down (store the old - 1), return 1; at 0 the wait := 0x1E and
 *     Card_probe(Card_selected_port) (present?): nonzero return 1, zero sub := 2, the halfword +6 := 0, return 1;
 *   - step 2: bit 30 of D_80098A58 set: a nonzero low byte: sub := 5, the halfword +6 := 0, return 1; zero: state 1 text 3 from Card_save_wait_message and step + 1, else text 3
 *     from Card_load_wait_message and step := 10; the timer (+0xC) := 0xF; return 1; bit 30 clear: the wait and the poll as step 1's;
 *   - step 3: the timer - 1 stored; nonzero return 1; else Save_image_build(), Save_image_seal(), then Card_file_write(Card_selected_port, Save_file_names[Save_selected_slot], the ring, 0x1F00) + 1
 *     truncated to 16 bits, unsigned < 6: 1 the buffers from the ring (13 bytes of the row 13 * ring[0x100], 8 of ring[0x101..]), step + 1, text 3 from Card_save_success_message,
 *     return 1; 2 sub := 2 and 3 sub := 3 and 5 sub := 4 (each with the halfword +6 := 0), return 0; anything else (0, 4, above 5) text 3 from Card_save_failure_message, step + 1, return 1;
 *   - step 4: bit 19 of D_80098A58: sub := 0, the halfword +6 := 0; return 1;
 *   - step 10: the timer - 1 stored; nonzero return 1; else Card_file_read(Card_selected_port, Save_file_names[Save_selected_slot], the ring, 0x1F00) = t: when its low 16 bits are zero the
 *     result is Save_image_check() + 1 else t + 1 (16 bits, unsigned < 6): 1 step + 1, text 3 from Card_load_success_message, return 1; 2 sub := 2 and 5 sub := 4 (as above), return 0;
 *     anything else: text 3 from Card_load_failure_message, step := 4, return 1;
 *   - step 11: D_80098A58 negative: state := 3 and bit 0 of the byte D_800C1B92 set; return 1.
 * Two independent views: the model, and literal rows (below): each is a COMPLETE expected image of all 2 MiB of ps1ram (ramimg.h: the pre-image plus explicit deltas
 * from the asm: work block, text records, flag word, buffers, sound queue, the saved file) that the C and the model must both equal byte for byte, with the
 * comparison's stray-store control. The saved image of the successful-save row is absolute: the packer's ring is pinned by a literal FNV-1a hash and the 28
 * checksum words are literals that the original Save_image_seal (asm, on an R3000 interpreter) wrote for it, and the file on the card must equal it byte for byte; the
 * packer's off-ring effects (the seven title halfwords of Save_encode_title_glyphs and the first record's word of Stage_idx_save_choices) are explicit deltas from their asm and the
 * pre-image (exp_packed), so a store of the packer or one of its callees anywhere else is a difference;
 * the step-10 rows load a literal valid image (savesum.h, nonzero in every word, from the asm) and the same with one word changed (verify 0 / 3), and a short file,
 * an absent file, a file of other bytes, no card, an unformatted card. The comparison of `run` runs the C on the production layer and the model on the model layer from
 * the same fresh world and compares the transcript (return, the work block's words after every pass), the events, the clock, both card images and ALL of ps1ram.
 * Worlds: a card of five kinds in the chosen slot (cardscreen.h) x the file DASH(sel) absent, good, short or a valid save image x the state, step, wait, timer, the
 * D_80098A58 bits and choice, the records' +0x100/+0x109 bytes, the sound queue free or full, the number of passes; seeded sweep; path counters; flawed-model controls.
 * Bounds of the fixtures: the choice byte (Save_selected_slot) takes 0..7 and, one time in eight, any of 0..255 (the byte reaches the records past the five, which the
 * world holds as ordinary zero-filled RAM: only the choices 0..4 select a record the screen set up, and only they, with the five files DASH0..4, reach the card
 * operations; a choice above 4 is covered for the step-1 gate and the stored byte, not for the save or load that would follow); the file selection (Card_selected_port) is
 * 0..4 (the five files), the chosen slot 0 or 1 (slots 2 and up are not reached by any screen); the rows of the buffers' table are 0..30 (13 bytes each, 31 rows:
 * the table's length before the next one), so a record byte +0x100 above 30 is not generated; steps are the 13 listed values (0..4, 5..12 sampled, negative, 127);
 * the packer reads the world as build_world sets it (the game's work areas are not varied: Save_image_build has no test of its own beyond its effect here). */
#include "cardscreen.h"
#include "ramimg.h"
#include <stdlib.h>

s32 Card_slot_save_load(void *w);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
void Save_image_build(void);

static unsigned flaw; /* flawed-model controls: 0 = the faithful model */
enum { FLAW_MAX = 22 };

#define A_G1B92 0x000C1B92u
#define CHOICE_MASK 0x60000000u

static Params P;
static CfObs oc, om;
static u8 pre_ram[PS1_RAM_SIZE]; /* ps1ram as the world left it, before the first pass: the pre-image of the literal images */

static unsigned c_step[13], c_choice5, c_okrec, c_badrec, c_poll_present, c_poll_gone, c_waitdec, c_s2back, c_s2go1, c_s2go2, c_s2wait, c_save[7], c_load[7];
static unsigned c_s4set, c_s4clr, c_s11set, c_s11clr, c_sndfull;

static s32 leave(unsigned sub) {
    W8(5) = (u8)sub;
    W8(6) = 0;
    W8(7) = 0;
    return 0;
}

static void sound(u32 code) {
    Sound_queue_command((s16)code, 1, 0);
}

/* the wait and the poll of steps 1 and 2 */
static s32 wait_poll(const CfLayer *L) {
    s32 t = (s32)W32(0x10);

    W32(0x10) = (u32)(t - 1);
    if (t != 0) {
        c_waitdec++;
        return 1;
    }
    W32(0x10) = flaw == 8 ? 0x1Fu : 0x1Eu;
    if ((L->present(ps1ram[A_CHOSEN]) != 0) != (flaw == 9)) {
        c_poll_present++;
        return 1;
    }
    c_poll_gone++;
    W8(5) = 2;
    W8(6) = 0;
    W8(7) = 0;
    return 1;
}

static void buffers(const u8 *rec) {
    u32 j;
    u8 *b13 = native(R32(A_B13 + 4 * 5));
    u8 *b8 = native(R32(A_B8 + 4 * 5));

    for (j = 0; j < (flaw == 6 ? 12u : 13u); j++) {
        b13[j] = ps1ram[A_ROWS + 13u * rec[0x100] + j]; /* PS1-layout */
    }
    for (j = 0; j < 8; j++) {
        b8[j] = rec[0x101 + j];
    }
}

/* The packer (Save_image_build) copies its fields from the player work (Player_work, 0x5F4 bytes), the game work (Game_work, 0x210), eight bytes Play_time_glyphs and three
 * blocks (Sce_flag 0x100, Stage_choice_words 0xE00, Map_visit_words 0xA00); build_world leaves them zero, where a wrong source offset or a wrong count would copy the same zeros.
 * Here each byte is a formula of its address, nonzero, so every field of the saved image has a distinct value and a shifted or short copy shows. */
static void fill_packer_sources(void) {
    static const struct {
        u32 lo, len;
    } R[] = {{0x000B51B0u, 0x5F4u}, {0x000C1B10u, 0x210u}, {0x00097FD4u, 8u}, {0x000BE378u, 0x100u}, {0x000BD3B8u, 0xE00u}, {0x000BC9B8u, 0xA00u}};
    u32 i, k;

    for (i = 0; i < sizeof(R) / sizeof(R[0]); i++) {
        for (k = 0; k < R[i].len; k++) {
            ps1ram[R[i].lo + k] = (u8)(((R[i].lo + k) * 0x2F + (k >> 3) * 0x11 + 1) | 1u);
        }
    }
}

static s32 model(const CfLayer *L) {
    s32 step = (s8)W8(6), t;
    u32 f, c;
    s32 r;
    const u8 *rec;
    u8 *ring = ps1ram + SS_RING;

    if ((u32)step >= 12u) {
        c_step[12]++;
        return 1;
    }
    switch (step) {
    case 0:
        c_step[0]++;
        Moji_work_stop_all();
        if ((s8)W8(4) == 1) {
            Moji_start_slot_message(0, R32(0x8CAEC), -1);
        } else {
            Moji_start_slot_message(0, R32(0x8CB40), -1);
        }
        Moji_start_slot_message(1, R32(0x8CAF8 + 4 * (flaw == 2 ? 1u : (u32)ps1ram[A_CHOSEN])), -1);
        Moji_start_slot_message(2, R32(0x8CB20), -1);
        W32(0x10) = flaw == 1 ? 0x1Du : 0x1Eu;
        W8(6) = (u8)(W8(6) + 1);
        return 1;
    case 1:
        c_step[1]++;
        f = R32(A_FLAGS);
        if ((f & CHOICE_MASK) != 0) {
            if (flaw != 21) {
                ps1ram[A_SEL] = (u8)f;
            }
            c = f & 0xFFu;
            if (c == (flaw == 3 ? 4u : 5u)) {
                c_choice5++;
                W8(5) = 0;
                W8(6) = 0;
                W8(7) = 0;
                sound(0x83);
                return 1;
            }
            rec = ps1ram + REC(0) + 0x180u * c;
            if ((s8)W8(4) == 2) {
                if (rec[0x109] != (flaw == 4 ? 1 : 0)) { /* PS1-layout */
                    c_badrec++;
                    sound(0x83);
                    return 1;
                }
            } else if ((s8)W8(4) == 1) {
                if ((u32)rec[0x109] >= (flaw == 5 ? 2u : 3u)) { /* PS1-layout */
                    c_badrec++;
                    sound(0x83);
                    return 1;
                }
            } else {
                c_badrec++;
                sound(0x83);
                return 1;
            }
            c_okrec++;
            buffers(rec);
            if (flaw != 7) {
                native(R32(A_B13 + 4 * 5))[-2] = ps1ram[A_029 + ps1ram[A_SEL]];
            }
            Moji_start_slot_message(2, R32(0x8CB24), -1);
            if ((s8)W8(4) == 1) {
                Moji_start_slot_message(3, R32(0x8CB28), -1);
            } else {
                Moji_start_slot_message(3, R32(0x8CB4C), -1);
            }
            W8(6) = (u8)(W8(6) + 1);
            sound(flaw == 22 ? 0x81 : 0x82);
            return 1;
        }
        return wait_poll(L);
    case 2:
        c_step[2]++;
        f = R32(A_FLAGS);
        if ((f & 0x40000000u) != 0) {
            if ((f & 0xFFu) != 0) {
                c_s2back++;
                W8(5) = flaw == 10 ? 4 : 5;
                W8(6) = 0;
                W8(7) = 0;
                return 1;
            }
            if ((s8)W8(4) == 1) {
                c_s2go1++;
                Moji_start_slot_message(3, R32(0x8CB2C), -1);
                W8(6) = (u8)(W8(6) + 1);
            } else {
                c_s2go2++;
                Moji_start_slot_message(3, R32(0x8CB50), -1);
                W8(6) = flaw == 11 ? 11 : 10;
            }
            W32(0xC) = flaw == 12 ? 0xEu : 0xFu;
            return 1;
        }
        c_s2wait++;
        return wait_poll(L);
    case 3:
        c_step[3]++;
        t = (s32)W32(0xC) - 1;
        W32(0xC) = (u32)t;
        if (t != 0) {
            return 1;
        }
        Save_image_build();
        ss_pack();
        r = (s16)(L->save(ps1ram[A_CHOSEN], (const char *)native(R32(A_NAMES + 4 * (u32)ps1ram[A_SEL])), ring, 0x1F00) + 1);
        c_save[(u32)r < 6u ? r : 6]++;
        switch ((u32)r < 6u ? r : -1) {
        case 1:
            buffers(flaw == 15 ? ps1ram + REC(0) : ring);
            W8(6) = (u8)(W8(6) + 1);
            Moji_start_slot_message(3, R32(0x8CB30), -1);
            return 1;
        case 2:
            return leave(flaw == 13 ? 3 : 2);
        case 3:
            return leave(3);
        case 5:
            return leave(flaw == 14 ? 3 : 4);
        default:
            Moji_start_slot_message(3, R32(0x8CB34), -1);
            W8(6) = (u8)(W8(6) + 1);
            return 1;
        }
    case 4:
        c_step[4]++;
        if ((R32(A_FLAGS) & (flaw == 20 ? 0x40000u : 0x80000u)) != 0) {
            c_s4set++;
            W8(5) = 0;
            W8(6) = 0;
            W8(7) = 0;
        } else {
            c_s4clr++;
        }
        return 1;
    case 10:
        c_step[10]++;
        t = (s32)W32(0xC) - 1;
        W32(0xC) = (u32)t;
        if (t != 0) {
            return 1;
        }
        t = L->load(ps1ram[A_CHOSEN], (const char *)native(R32(A_NAMES + 4 * (u32)ps1ram[A_SEL])), ring, 0x1F00);
        r = t + 1;
        if ((u16)t == 0) {
            r = ss_verify() + 1;
            if (flaw == 16 && r == 4) {
                r = 1;
            }
        }
        r = (s16)r;
        c_load[(u32)r < 6u ? r : 6]++;
        switch ((u32)r < 6u ? r : -1) {
        case 1:
            W8(6) = (u8)(W8(6) + 1);
            Moji_start_slot_message(3, R32(0x8CB54), -1);
            return 1;
        case 2:
            return leave(2);
        case 5:
            return leave(4);
        default:
            Moji_start_slot_message(3, R32(0x8CB58), -1);
            W8(6) = flaw == 17 ? 5 : 4;
            return 1;
        }
    case 11:
        c_step[11]++;
        if ((s32)R32(A_FLAGS) < 0) {
            c_s11set++;
            W8(4) = flaw == 18 ? 2 : 3;
            ps1ram[A_G1B92] |= flaw == 19 ? 2 : 1;
        } else {
            c_s11clr++;
        }
        return 1;
    default:
        c_step[12]++;
        return 1;
    }
}

static void sc(const CfLayer *L, CfObs *o, unsigned arg) {
    int k, r;

    (void)arg;
    build_world(&P);
    fill_packer_sources();
    ps1ram[A_G1B92] = (u8)(0x80 | (P.seed & 0x3Eu));
    memcpy(pre_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < P.npass; k++) {
        r = L == &cf_layer_c ? Card_slot_save_load(ps1ram + WORK) : model(L);
        if (R32(A_SNDQ) == (u32)PS1_KSEG0_BASE + SNDQ_END) {
            c_sndfull++;
        }
        cf_note(o, r);
        cf_note(o, W8(4));
        cf_note(o, W8(5));
        cf_note(o, W8(6));
        cf_note(o, W8(7));
        cf_note(o, (int64_t)(s32)W32(0xC));
        cf_note(o, (int64_t)(s32)W32(0x10));
    }
    cf_capture(o);
}

static const char *run(const Params *p) {
    P = *p;
    return cf_run_both(sc, 0, &oc, &om);
}

static Params decode(u32 n) {
    Params p = base();
    int i;
    u32 x, choice;
    static const s32 STATES[] = {1, 1, 1, 2, 2, 2, 0, 3, -1};
    static const s32 OTHER[] = {-1, 5, 6, 9, 12, 127, -128, 100};
    static const int R109[] = {0, 0, 1, 2, 3, 4, 255};
    static const s32 WAITS[] = {0, 0, 1, 2, 0x1E, -1, 7};

    rs = n * 2654435761u + 54321u;
    rnd();
    p.kind = (int)(n % 5u);
    p.slot = (int)((n / 5u) % 2u);
    p.state = STATES[rnd() % 9u];
    p.sub = 5;
    x = rnd() % 100u;
    if (x < 12) {
        p.step = 0;
    } else if (x < 40) {
        p.step = 1;
    } else if (x < 54) {
        p.step = 2;
    } else if (x < 68) {
        p.step = 3;
    } else if (x < 74) {
        p.step = 4;
    } else if (x < 88) {
        p.step = 10;
    } else if (x < 94) {
        p.step = 11;
    } else {
        p.step = OTHER[rnd() % 8u];
    }
    p.timer = (rnd() % 4u == 0) ? (s32)(rnd() % 4u) : 1;
    p.wait = WAITS[rnd() % 7u];
    p.flag7 = (s32)(rnd() & 0xFFu);
    choice = rnd() % 8u == 0 ? (rnd() & 0xFFu) : rnd() % 8u; /* Save_selected_slot is a byte: the store keeps all 8 bits, a choice above 7 reaches records past the eighth */
    p.flags = (rnd() % 3u == 0 ? 0 : (rnd() & 1u ? 0x40000000u : (rnd() & 1u ? 0x20000000u : 0x60000000u))) | choice | (rnd() & 1u ? 0x80000u : 0) |
              (rnd() & 1u ? (1u << 31) : 0) | ((rnd() % 5u == 0) ? (rnd() & 0x0FF00000u) : 0);
    p.sel = (s32)(rnd() % 5u);
    p.fixrec = rnd() % 5u != 0;
    x = rnd() % 8u;
    for (i = 0; i < 5; i++) {
        p.fk[i] = x == 0 ? 0 : (int)(rnd() % 4u);
        p.row[i] = (int)(rnd() % 31u);
        p.r109[i] = R109[rnd() % 7u];
    }
    if (p.step == 10 && rnd() % 3u != 0) {
        p.fk[p.sel] = (rnd() % 4u == 0) ? 1 : 3;
    }
    p.sndq = rnd() % 8u == 0;
    p.seed = n + 1u;
    p.npass = 1 + (int)(rnd() % 3u);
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
                fprintf(stderr, "Card_slot_save_load: case %u (kind %d slot %d state %d step %d): %s\n", i, p.kind, p.slot, p.state, p.step, d);
                FT_CHECK(d == NULL);
            }
            bad++;
        }
    }
    return bad;
}

/* ---- literal rows: complete images of all of ps1ram ---------------------------------------------------------------------------------- *
 * Every situation is an expectation for the 2 MiB: the pre-image (ps1ram as the world left it before the first pass, `pre_ram`) plus explicit deltas written below
 * from the asm and from the formulas of cardscreen.h; both the C run (oc.ram) and the model run (om.ram) must equal it in every byte, with the comparison's own
 * control (ri_control: a stray store outside every delta, at the last byte of RAM and next to each delta, must be rejected). The returns and the work bytes are
 * checked as well. What the deltas cannot come from the C under test: the text slots (ri_started, from Moji_start_slot_message's asm), the sound entry (Sound_queue_command, written
 * out), the buffers (rows of the table by formula), the saved image (see exp_packed and the literal images below). */
#define TXT_BASE (PS1_KSEG0_BASE + 0x10A000u) /* put_screen_data: the text words are TXT_BASE + 2 * their address */
#define TXTW(a) (TXT_BASE + 2u * (a))
#define TSLOT(s) (0x000BB6B8u + (u32)(s) * 0xC4u)
#define A_REC4 0x000BB9C8u
#define A_HBBA8A 0x000BBA8Au
#define B13SEL (BUF13_AT + 5u * 0x20u) /* the selected slot's 13-byte buffer (D_8008D17C = its pointer), the byte before it */
#define B8SEL (BUF8_AT + 5u * 0x10u)

static u32 lf;       /* the text flag word the starts of a row produce */
static int l_started; /* a start of a slot other than 4 happened: slot 4's flags and halfword are reset */
static void l_text(u32 slot, u32 addr) {
    ri_started(TSLOT(slot), TXTW(addr));
    lf |= PS1_KSEG0_BASE | (0x08000000u >> slot);
    l_started = 1;
}
static void l_text_begin(u32 flags98) {
    lf = flags98;
    l_started = 0;
}
static void l_text_end(void) {
    if (l_started) {
        ri_set32(A_FLAGS, lf);
        ri_set32(A_REC4, 0);
        ri_set16(A_HBBA8A, 0xFF);
    }
}
/* the sound call (code, 1, 0) on a free queue: the entry at the queue's start, the pointer on by 0x14 */
static void l_sound(u32 code) {
    ri_set8(SNDQ_AT, 0);
    ri_set16(SNDQ_AT + 2, (u16)code);
    ri_set32(SNDQ_AT + 4, 1);
    ri_set32(SNDQ_AT + 8, 0);
    ri_set32(A_SNDQ, PS1_KSEG0_BASE + SNDQ_AT + 0x14u);
}
static Params lit(void) {
    Params p = base();

    p.sub = 5;
    p.fixrec = 1;
    p.sel = 1;
    p.flag7 = 0x5A;
    p.wait = 9;
    p.timer = 4;
    p.seed = 77;
    return p;
}

static void lit_run(const Params *p) {
    FT_CHECK(run(p) == NULL);
    ri_begin_from(pre_ram);
}
static void lit_judge(const char *what) {
    FT_CHECK(ri_report(what, oc.ram) == 0);
    FT_CHECK(ri_report(what, om.ram) == 0);
    FT_CHECK(ri_control(oc.ram) == 0);
}

/* the selected slot's buffers from a 0x180-byte record or the ring: 13 bytes of the row 13 * rec[0x100], 8 bytes rec[0x101..]; the byte before the 13 (pre_byte) from Moji_slot_and_weapon_glyphs[sel] */
static void l_buffers(const u8 *rec, int pre_byte, u32 sel) {
    u32 k;

    for (k = 0; k < 13; k++) {
        ri_set8(B13SEL + 2 + k, ri_pre[A_ROWS + 13u * rec[0x100] + k]); /* PS1-layout */
    }
    for (k = 0; k < 8; k++) {
        ri_set8(B8SEL + k, rec[0x101 + k]);
    }
    if (pre_byte) {
        ri_set8(B13SEL, (u8)(0xC0 + sel));
    }
}

/* ---- the saved image: the packer (Save_image_build, MATCHING) run on the pre-image on its own, then the checksums by the literal values of the original asm ---------- *
 * PK_HASH is the FNV-1a of the 0x1F00 packed bytes before the checksums and PK_* the 28 words and the next rand value that the ORIGINAL Save_image_seal (asm, on an R3000
 * interpreter) writes over exactly those bytes with the generator seeded to 77 * 11 + 3; generated once by a script from a dump of the packed bytes, not by any C. If the packer
 * or the world changes, the hash fails here first with the new value printed. */
static u32 fnv32(const u8 *p, u32 n) {
    u32 h = 0x811C9DC5u, i;

    for (i = 0; i < n; i++) {
        h = (h ^ p[i]) * 0x01000193u;
    }
    return h;
}
#define PK_HASH 0x49501247U
static const struct {
    u16 idx;
    u32 val;
} PK_W[28] = {{0x5C, 0x647013C0U}, {0x5D, 0xA04E300AU}, {0x5E, 0xF62BCF48U}, {0x5F, 0x437F64B9U}, {0x6C, 0x488027F7U}, {0x6D, 0x73D0E6CCU},
              {0x6E, 0xC4065C5CU}, {0x6F, 0x69C13FBAU}, {0x7C, 0x6B2C33BBU}, {0x7D, 0xA2CD27A6U}, {0x7E, 0xD63CA4DBU}, {0x7F, 0x5DE87733U},
              {0xDC, 0x15BB7BCCU}, {0xDD, 0xA97C2BBBU}, {0xDE, 0x873CB363U}, {0xDF, 0x051B7D96U}, {0x74C, 0x3BA00D0CU}, {0x74D, 0x70E83C68U},
              {0x74E, 0xDD6B38A7U}, {0x74F, 0xE6425E75U}, {0x7B8, 0x510F23A2U}, {0x7B9, 0x422AE7F7U}, {0x7BA, 0xD2D4EAB3U}, {0x7BB, 0x645522FBU},
              {0x7BC, 0xD907753CU}, {0x7BD, 0x20878F43U}, {0x7BE, 0x1CC3313DU}, {0x7BF, 0x16703DBCU}};

/* The expected image of the save row: the pre-image plus
 *   - the packed ring: the packer's 0x1F00 bytes pinned by PK_HASH (the production packer is run on the pre-image for them and for nothing else), then the 28 literal
 *     checksum words over it;
 *   - the packer's OFF-ring effects, each an explicit delta written from the asm and checked against the pre-image, never taken from what the production packer did:
 *       Save_encode_title_glyphs (Save_encode_title_glyphs.s) stores seven halfwords of the title: Save_title_slot_glyph := the table Save_title_digit_glyphs's entry [Save_selected_slot + 1], Save_title_hours_tens_glyph := [Play_time_digit_hours_tens],
 *       Save_title_hours_ones_glyph := [Play_time_digit_hours_ones], Save_title_minutes_tens_glyph := [Play_time_digit_minutes_tens], Save_title_minutes_ones_glyph := [Play_time_digit_minutes_ones], Save_title_seconds_tens_glyph := [Play_time_digit_seconds_tens], Save_title_seconds_ones_glyph := [Play_time_digit_seconds_ones] (the bytes index
 *       the halfword table; the pre-image holds the table and the bytes);
 *       Stage_idx_save_choices (the group walk): with Game_stage not 5 or 6 (Stage_prepare_downtown_city_hall does nothing) and a non-negative group byte it stores 1 in the word of the first record
 *       (D_8015C008), and stops at the second record whose address word is 0 (pre-image: zero): the word stays 1 and the group words are not stored.
 *     The pre-image conditions of these two are checked, so a world that would change more fails here instead of being absorbed.
 * Anything else the packer (or a stray store of one of its callees) writes is a difference from this image. */
static u32 pre_h16(u32 off) {
    return (u32)ri_pre[off] | ((u32)ri_pre[off + 1] << 8);
}
static void exp_packed(void) {
    static const struct {
        u32 dst, byte;
    } T[6] = {{0x8FA88u, 0x98800u}, {0x8FA8Au, 0x98801u}, {0x8FA8Eu, 0x98802u}, {0x8FA90u, 0x98803u}, {0x8FA94u, 0x98804u}, {0x8FA96u, 0x98805u}};
    u32 i, h, stage;

    memcpy(ps1ram, pre_ram, PS1_RAM_SIZE);
    psyq_srand(P.seed * 11u + 3u); /* the generator as build_world left it */
    Save_image_build();
    h = fnv32(ps1ram + SS_RING, 0x1F00);
    if (h != PK_HASH) {
        fprintf(stderr, "Card_slot_save_load: the packed ring's hash is 0x%08X, the literal checksum words were made for 0x%08X: regenerate PK_*\n", h, PK_HASH);
    }
    FT_CHECK(h == PK_HASH);
    ri_copy(SS_RING, ps1ram + SS_RING, 0x1F00);
    for (i = 0; i < 28; i++) {
        ri_set32(SS_RING + 4u * PK_W[i].idx, PK_W[i].val);
    }
    /* Save_encode_title_glyphs */
    ri_set16(0x8FA84u, (u16)pre_h16(0x98124u + 2u * (1u + ri_pre[0x98A04u])));
    for (i = 0; i < 6; i++) {
        ri_set16(T[i].dst, (u16)pre_h16(0x98124u + 2u * ri_pre[T[i].byte]));
    }
    /* Stage_idx_save_choices */
    stage = ri_pre[0x000C1B60u];
    FT_CHECK(stage != 5 && stage != 6);
    FT_CHECK((s8)ri_pre[0x00089F04u + stage] >= 0);
    FT_CHECK(pre_h16(0x15C008u + 12u) == 0 && pre_h16(0x15C008u + 14u) == 0);
    ri_set32(0x15C008u, 1);
}

/* the literal save images of the load rows: the first literal image of savesum.h (nonzero in every word, from the asm), valid; and the same with one word changed */
static u8 limg_ram[PS1_RAM_SIZE], limg_bad_ram[PS1_RAM_SIZE];

static void literal_rows(void) {
    Params p;
    u32 k;
    u8 want;

    /* 1: step 0, state 1: Moji_work_stop_all clears the five slots (+0xC2 := 0xFF), the texts 0, 1, 2 come from Card_save_heading_message, Card_port_messages[chosen 0], Card_choose_slot_message; wait := 0x1E, step 1 */
    p = lit();
    p.step = 0;
    p.state = 1;
    lit_run(&p);
    for (k = 0; k < 5; k++) {
        ri_set16(TSLOT(k) + 0xC2, 0xFF);
    }
    l_text_begin(0);
    l_text(0, 0x8CAECu);
    l_text(1, 0x8CAF8u);
    l_text(2, 0x8CB20u);
    l_text_end();
    ri_set32(WORK + 0x10, 0x1E);
    ri_set8(WORK + 6, 1);
    lit_judge("Card_slot_save_load literal 1");
    FT_CHECK(oc.v[0] == 1);
    /* 1b: state 2 and the chosen slot 1: text 0 from Card_load_heading_message, text 1 from Card_port_messages[1] */
    p.state = 2;
    p.slot = 1;
    lit_run(&p);
    for (k = 0; k < 5; k++) {
        ri_set16(TSLOT(k) + 0xC2, 0xFF);
    }
    l_text_begin(0);
    l_text(0, 0x8CB40u);
    l_text(1, 0x8CAFCu);
    l_text(2, 0x8CB20u);
    l_text_end();
    ri_set32(WORK + 0x10, 0x1E);
    ri_set8(WORK + 6, 1);
    lit_judge("Card_slot_save_load literal 1b");
    /* 2: step 1, state 1, flags bit 30 and the choice c with the record's +0x109 below 3: Save_selected_slot := c, the selected buffers from record c, the byte before them from
     * Moji_slot_and_weapon_glyphs[c], texts 2 (Card_chosen_slot_message) and 3 (Card_save_confirm_prompt), step 2, the sound 0x82; rows c = 2 (row byte 7, +0x109 2) and the last record c = 4 (+0x109 = 0) */
    for (k = 0; k < 2; k++) {
        u32 c = k == 0 ? 2u : 4u;
        u8 rec[0x180];
        u32 j;

        p = lit();
        p.step = 1;
        p.state = 1;
        p.flags = 0x40000000u | c;
        p.row[c] = k == 0 ? 7 : 30; /* the last row of the table (31 rows) on the second */
        p.r109[c] = k == 0 ? 2 : 0;
        lit_run(&p);
        for (j = 0; j < 0x180; j++) {
            rec[j] = ri_pre[REC(c) + j];
        }
        ri_set8(A_SEL, (u8)c);
        l_buffers(rec, 1, c);
        l_text_begin(p.flags);
        l_text(2, 0x8CB24u);
        l_text(3, 0x8CB28u);
        l_text_end();
        ri_set8(WORK + 6, 2);
        l_sound(0x82);
        lit_judge("Card_slot_save_load literal 2");
        FT_CHECK(oc.v[0] == 1);
    }
    /* 3: state 2 with +0x109 = 2: refused (state 2 needs 0): the sound 0x83 and Save_selected_slot := 2 only; with +0x109 = 0: taken (texts 2 and 3 from Card_chosen_slot_message, Card_load_confirm_prompt);
     * state 1 with +0x109 = 3: refused (it needs below 3) */
    for (k = 0; k < 3; k++) {
        u8 rec[0x180];
        u32 j;

        p = lit();
        p.step = 1;
        p.state = k == 2 ? 1 : 2;
        p.flags = 0x40000002u;
        p.row[2] = 7;
        p.r109[2] = k == 0 ? 2 : (k == 1 ? 0 : 3);
        lit_run(&p);
        ri_set8(A_SEL, 2);
        if (k == 1) {
            for (j = 0; j < 0x180; j++) {
                rec[j] = ri_pre[REC(2) + j];
            }
            l_buffers(rec, 1, 2);
            l_text_begin(p.flags);
            l_text(2, 0x8CB24u);
            l_text(3, 0x8CB4Cu);
            l_text_end();
            ri_set8(WORK + 6, 2);
            l_sound(0x82);
        } else {
            l_sound(0x83);
        }
        lit_judge("Card_slot_save_load literal 3");
        FT_CHECK(oc.v[0] == 1);
    }
    /* 4: the choice 5 (back): Save_selected_slot := 5, sub 0, step and flag byte cleared, the sound 0x83 */
    p = lit();
    p.step = 1;
    p.state = 1;
    p.flags = 0x20000000u | 5u;
    lit_run(&p);
    ri_set8(A_SEL, 5);
    ri_set8(WORK + 5, 0);
    ri_set8(WORK + 6, 0);
    ri_set8(WORK + 7, 0);
    l_sound(0x83);
    lit_judge("Card_slot_save_load literal 4");
    FT_CHECK(oc.v[0] == 1);
    /* 4b: the same with the sound queue full (the pointer at its end): the call returns at once, nothing is queued */
    p.sndq = 1;
    lit_run(&p);
    ri_set8(A_SEL, 5);
    ri_set8(WORK + 5, 0);
    ri_set8(WORK + 6, 0);
    ri_set8(WORK + 7, 0);
    lit_judge("Card_slot_save_load literal 4b");
    /* 5: step 1 without a choice: the wait 9 counts down to 8; at 0 it is -1 then 0x1E again and a card that is there leaves the screen where it is; no card: sub 2, step
     * and flag byte cleared */
    p = lit();
    p.step = 1;
    p.state = 1;
    p.flags = 0;
    lit_run(&p);
    ri_set32(WORK + 0x10, 8);
    lit_judge("Card_slot_save_load literal 5");
    p.wait = 0;
    lit_run(&p);
    ri_set32(WORK + 0x10, 0x1E);
    lit_judge("Card_slot_save_load literal 5b");
    p.kind = 3;
    lit_run(&p);
    ri_set32(WORK + 0x10, 0x1E);
    ri_set8(WORK + 5, 2);
    ri_set8(WORK + 6, 0);
    ri_set8(WORK + 7, 0);
    lit_judge("Card_slot_save_load literal 5c");
    FT_CHECK(oc.v[0] == 1);
    /* 6: step 2: a nonzero choice: sub 5 again, step and flag cleared; choice 0 in state 1: text 3 from Card_save_wait_message, step 3, timer 0xF; in state 2: Card_load_wait_message, step 10 */
    p = lit();
    p.step = 2;
    p.state = 1;
    p.flags = 0x40000000u | 3u;
    lit_run(&p);
    ri_set8(WORK + 6, 0);
    ri_set8(WORK + 7, 0);
    lit_judge("Card_slot_save_load literal 6");
    for (k = 0; k < 2; k++) {
        p.state = k == 0 ? 1 : 2;
        p.flags = 0x40000000u;
        lit_run(&p);
        l_text_begin(p.flags);
        l_text(3, k == 0 ? 0x8CB2Cu : 0x8CB50u);
        l_text_end();
        ri_set8(WORK + 6, k == 0 ? 3 : 10);
        ri_set32(WORK + 0xC, 0xF);
        lit_judge("Card_slot_save_load literal 6b");
    }
    /* 6c: step 2 without bit 30: the wait and the poll as in step 1 (the wait 9 -> 8) */
    p.flags = 0;
    p.state = 1;
    lit_run(&p);
    ri_set32(WORK + 0x10, 8);
    lit_judge("Card_slot_save_load literal 6c");
    /* 7: step 3, the timer 1, a fresh card, the chosen file DASH01: the packer fills the ring (exp_packed: its effects plus the 28 checksum words), the save writes the
     * ring to the file DASH01 of the card, the selected buffers come from the ring's row byte and 8 bytes, step 4, text 3 from Card_save_success_message, return 1 */
    p = lit();
    p.step = 3;
    p.state = 1;
    p.timer = 1;
    p.flags = 0;
    for (k = 0; k < 5; k++) {
        p.fk[k] = 0;
    }
    lit_run(&p);
    exp_packed();
    ri_set32(WORK + 0xC, 0);
    l_buffers(ri_exp + SS_RING, 0, 1); /* the save path does not store the byte before the 13 */
    l_text_begin(0);
    l_text(3, 0x8CB30u);
    l_text_end();
    ri_set8(WORK + 6, 4);
    lit_judge("Card_slot_save_load literal 7");
    FT_CHECK(oc.v[0] == 1);
    {
        McdEntry e;
        char nm[32];
        const u8 *img = P.slot ? oc.img1 : oc.img0;

        name_of(nm, sizeof(nm), 1);
        FT_CHECK(mcd_find((u8 *)img, nm, &e) == MCD_OK);
        FT_CHECK(memcmp(img + (size_t)e.block * MCD_BLOCK, ri_exp + SS_RING, 0x1F00) == 0); /* the file is the expected image, byte for byte */
    }
    /* 7b: the timer 3: counted down to 2, nothing else */
    p.timer = 3;
    lit_run(&p);
    ri_set32(WORK + 0xC, 2);
    lit_judge("Card_slot_save_load literal 7b");
    /* 7c: the same packed ring, but the card is unformatted (sub 4) or absent (sub 2): step and flag byte cleared, return 0 */
    p.timer = 1;
    for (k = 0; k < 2; k++) {
        p.kind = k == 0 ? 2 : 3;
        lit_run(&p);
        exp_packed();
        ri_set32(WORK + 0xC, 0);
        ri_set8(WORK + 5, k == 0 ? 4 : 2);
        ri_set8(WORK + 6, 0);
        ri_set8(WORK + 7, 0);
        lit_judge("Card_slot_save_load literal 7c");
        FT_CHECK(oc.v[0] == 0);
    }
    /* 8: step 10, the timer 1, the file DASH01 holds the literal valid image (the first of savesum.h's literal images, from the original asm): the load puts the 0x1F00 bytes in the
     * ring, the verify gives 0: text 3 from Card_load_success_message and step 11; with one word of the image changed the verify gives 3: text 3 from Card_load_failure_message and step 4; both return 1 */
    ss_lit_pre(&ss_lit[0]);
    ss_lit_expect(&ss_lit[0], limg_ram);
    memcpy(limg_bad_ram, limg_ram, PS1_RAM_SIZE);
    limg_bad_ram[SS_RING + 0x2A0 * 4u] ^= 0x01;
    limg_bad_ram[SS_RING + 0x2A0 * 4u + 2] ^= 0x01;
    for (k = 0; k < 2; k++) {
        p = lit();
        p.step = 10;
        p.state = 1;
        p.timer = 1;
        p.flags = 0;
        {
            int i;

            for (i = 0; i < 5; i++) {
                p.fk[i] = 0;
            }
        }
        p.fk[1] = 3;
        p.litimg = (k == 0 ? limg_ram : limg_bad_ram) + SS_RING;
        lit_run(&p);
        ri_copy(SS_RING, p.litimg, 0x1F00);
        ri_set32(WORK + 0xC, 0);
        l_text_begin(0);
        l_text(3, k == 0 ? 0x8CB54u : 0x8CB58u);
        l_text_end();
        ri_set8(WORK + 6, k == 0 ? 11 : 4);
        lit_judge("Card_slot_save_load literal 8");
        FT_CHECK(oc.v[0] == 1);
    }
    /* 8b: the file absent, or too short for the load, or a good file of other bytes (a record, not a save image: the verify gives 3): the default path, text 3 from
     * Card_load_failure_message, step 4; the ring unchanged for the absent and the short file (nothing was read), the file's bytes for the third */
    for (k = 0; k < 3; k++) {
        int i;

        p = lit();
        p.step = 10;
        p.state = 1;
        p.timer = 1;
        p.flags = 0;
        for (i = 0; i < 5; i++) {
            p.fk[i] = 0;
        }
        p.fk[1] = k == 0 ? 0 : (k == 1 ? 2 : 1);
        lit_run(&p);
        if (k == 2) {
            for (i = 0; i < 0x1F00; i++) {
                ri_set8(SS_RING + (u32)i, file_byte(1, (u32)i) | 0);
            }
            ri_set8(SS_RING + 0x100, (u8)p.row[1]);
        }
        ri_set32(WORK + 0xC, 0);
        l_text_begin(0);
        l_text(3, 0x8CB58u);
        l_text_end();
        ri_set8(WORK + 6, 4);
        lit_judge("Card_slot_save_load literal 8b");
        FT_CHECK(oc.v[0] == 1);
    }
    /* 8c: step 10 with no card (sub 2) and an unformatted card (sub 4): step and flag byte cleared, return 0, the ring unchanged; the timer 3: counted down only */
    for (k = 0; k < 3; k++) {
        p = lit();
        p.step = 10;
        p.state = 1;
        p.timer = k == 2 ? 3 : 1;
        p.flags = 0;
        p.kind = k == 0 ? 3 : (k == 1 ? 2 : 0);
        lit_run(&p);
        ri_set32(WORK + 0xC, k == 2 ? 2u : 0u);
        if (k < 2) {
            ri_set8(WORK + 5, k == 0 ? 2 : 4);
            ri_set8(WORK + 6, 0);
            ri_set8(WORK + 7, 0);
        }
        lit_judge("Card_slot_save_load literal 8c");
    }
    /* 9: step 4: bit 19 clear: nothing; set: sub 0, step and flag byte cleared */
    p = lit();
    p.step = 4;
    p.flags = 0;
    lit_run(&p);
    lit_judge("Card_slot_save_load literal 9");
    p.flags = 0x80000u;
    lit_run(&p);
    ri_set8(WORK + 5, 0);
    ri_set8(WORK + 6, 0);
    ri_set8(WORK + 7, 0);
    lit_judge("Card_slot_save_load literal 9b");
    /* 10: step 11: bit 31 set: state 3 and bit 0 of D_800C1B92 (the byte starts as 0x80 | (seed & 0x3E) = 0x8C for the seed 77); clear: nothing */
    p = lit();
    p.step = 11;
    p.flags = (1u << 31);
    lit_run(&p);
    want = (u8)(0x80 | (77u & 0x3Eu));
    FT_CHECK(ri_pre[A_G1B92] == want);
    ri_set8(WORK + 4, 3);
    ri_set8(A_G1B92, (u8)(want | 1));
    lit_judge("Card_slot_save_load literal 10");
    p.flags = 0;
    lit_run(&p);
    lit_judge("Card_slot_save_load literal 10b");
    /* 11: steps 5..9 and 12, a negative step and 127 return 1 and change nothing at all */
    for (k = 0; k < 8; k++) {
        static const s32 STEPS[8] = {5, 6, 7, 8, 9, 12, -1, 127};

        p = lit();
        p.step = STEPS[k];
        lit_run(&p);
        lit_judge("Card_slot_save_load literal 11");
        FT_CHECK(oc.v[0] == 1);
    }
}

void functest_Card_slot_save_load(void) {
    u32 i;
    int bad;

    cf_obs_init(&oc);
    cf_obs_init(&om);
    flaw = 0;
    ss_flaw = 0;
    memset(c_step, 0, sizeof(c_step));
    memset(c_save, 0, sizeof(c_save));
    memset(c_load, 0, sizeof(c_load));
    c_choice5 = c_okrec = c_badrec = c_poll_present = c_poll_gone = c_waitdec = c_s2back = c_s2go1 = c_s2go2 = c_s2wait = 0;
    c_s4set = c_s4clr = c_s11set = c_s11clr = c_sndfull = 0;
    literal_rows();
    FT_CHECK(sweep(8000) == 0);
    for (i = 0; i < 4; i++) {
        FT_CHECK(c_step[i] > 100);
    }
    FT_CHECK(c_step[4] > 50 && c_step[10] > 100 && c_step[11] > 30 && c_step[12] > 30);
    FT_CHECK(c_choice5 > 30 && c_okrec > 100 && c_badrec > 100 && c_poll_present > 30 && c_poll_gone > 30 && c_waitdec > 100);
    FT_CHECK(c_s2back > 30 && c_s2go1 > 30 && c_s2go2 > 30 && c_s2wait > 30 && c_s4set > 20 && c_s4clr > 20 && c_s11set > 20 && c_s11clr > 20 && c_sndfull > 50);
    FT_CHECK(c_save[1] > 30 && c_save[2] > 5 && c_save[3] > 5 && c_save[5] > 5 && (c_save[0] + c_save[4] + c_save[6]) > 5);
    FT_CHECK(c_load[1] > 30 && c_load[2] > 5 && c_load[5] > 5 && (c_load[0] + c_load[3] + c_load[4] + c_load[6]) > 30);
    for (i = 1; i <= FLAW_MAX; i++) {
        flaw = i;
        bad = sweep(2500);
        if (bad == 0) {
            fprintf(stderr, "Card_slot_save_load: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;
    cf_obs_free(&oc);
    cf_obs_free(&om);
}
