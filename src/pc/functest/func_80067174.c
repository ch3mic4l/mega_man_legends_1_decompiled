/* DATA-OK: test fixture, not game data (formula bytes, synthetic card images, offsets only). */
/* Equivalence test of the FUNCTIONAL `func_80067174` (src/main/game_80064060.c): sub-state 5 of the card screens, the five save slots shown and one picked, then
 * the save (state 1: load, 2: save; Group C of the card design). A step function on the work block at D_80098910 (state s8 +4, sub s8 +5, step s8 +6, flag byte +7,
 * timer s32 +0xC, wait s32 +0x10). Its callees run for real: the text helpers func_80053A30 / func_8005382C, the sound call func_8001A008 (a queue write), the
 * save-data packer func_80065064, the checksums func_80065384 / func_80065E08 (their own tests: func_80065384.c, func_80065E08.c) and the card layer's
 * present?, save and load on the real HLE (libcard.c over card_model.c) with a formula image per case, as in T7 (cardfix.h).
 *
 * The expectation is the original asm, read instruction by instruction (func_80067174.s of the matching build's split), written as `model()` below in the asm's order,
 * a client of the card layer MODEL (cardfix.c) and of the real helpers (the checksum model of savesum.h stands in for func_80065384 / func_80065E08):
 *   - step = the SIGNED byte +6, unsigned < 12 tested first (the jump table; 5..9 and the rest return 1 at once);
 *   - step 0: func_80053A30(); text 0 from D_8008CAEC when the signed state is 1 else D_8008CB40; text 1 from the word D_8008CAF8[D_80098A48]; text 2 from D_8008CB20;
 *     the wait (+0x10) := 0x1E; step + 1; return 1;
 *   - step 1: with bit 29 or 30 of D_80098A58 (0x60000000): the byte D_80098A04 := the low byte of D_80098A58; a choice of 5: sub := 0, the halfword +6 := 0 (step and flag
 *     byte), the sound (0x83, 1, 0), return 1; else the record R = D_800BAF38 + 0x180 * choice: state 2 needs byte R[0x109] == 0, state 1 needs it below 3 (unsigned), any
 *     other state fails; a failure is the sound (0x83, 1, 0), return 1; else the 13 bytes of the row 13 * R[0x100] of D_8008CE94 go to the buffer D_8008D17C, the 8 bytes
 *     R[0x101..8] to D_8008D198, the byte D_8008D029[D_80098A04] to the byte two before D_8008D17C, text 2 from D_8008CB24, text 3 from D_8008CB28 (state 1) or
 *     D_8008CB4C, step + 1, the sound (0x82, 1, 0), return 1. Without them: the wait: nonzero is counted down (store the old - 1), return 1; at 0 the wait := 0x1E and
 *     func_80064B60(D_80098A48) (present?): nonzero return 1, zero sub := 2, the halfword +6 := 0, return 1;
 *   - step 2: bit 30 of D_80098A58 set: a nonzero low byte: sub := 5, the halfword +6 := 0, return 1; zero: state 1 text 3 from D_8008CB2C and step + 1, else text 3
 *     from D_8008CB50 and step := 10; the timer (+0xC) := 0xF; return 1; bit 30 clear: the wait and the poll as step 1's;
 *   - step 3: the timer - 1 stored; nonzero return 1; else func_80065064(), func_80065384(), then func_80064D74(D_80098A48, D_800980AC[D_80098A04], the ring, 0x1F00) + 1
 *     truncated to 16 bits, unsigned < 6: 1 the buffers from the ring (13 bytes of the row 13 * ring[0x100], 8 of ring[0x101..]), step + 1, text 3 from D_8008CB30,
 *     return 1; 2 sub := 2 and 3 sub := 3 and 5 sub := 4 (each with the halfword +6 := 0), return 0; anything else (0, 4, above 5) text 3 from D_8008CB34, step + 1, return 1;
 *   - step 4: bit 19 of D_80098A58: sub := 0, the halfword +6 := 0; return 1;
 *   - step 10: the timer - 1 stored; nonzero return 1; else func_80064EA4(D_80098A48, D_800980AC[D_80098A04], the ring, 0x1F00) = t: when its low 16 bits are zero the
 *     result is func_80065E08() + 1 else t + 1 (16 bits, unsigned < 6): 1 step + 1, text 3 from D_8008CB54, return 1; 2 sub := 2 and 5 sub := 4 (as above), return 0;
 *     anything else: text 3 from D_8008CB58, step := 4, return 1;
 *   - step 11: D_80098A58 negative: state := 3 and bit 0 of the byte D_800C1B92 set; return 1.
 * Two independent views: the model, and absolute expectations by formula (literal rows below: the buffers, the work block, the sound queue and the saved file's checksums
 * of nine hand-built situations). The comparison runs the C on the production layer and the model on the model layer from the same fresh world and compares the transcript
 * (return, the work block's words after every pass), the events, the clock, both card images and ALL of ps1ram.
 * Worlds: a card of five kinds in the chosen slot (cardscreen.h) x the file DASH(sel) absent, good, short or a valid save image x the state, step, wait, timer, the
 * D_80098A58 bits and choice, the records' +0x100/+0x109 bytes, the sound queue free or full, the number of passes; seeded sweep; path counters; flawed-model controls.
 * Not covered: a chosen slot above 1, a selection above 7. */
#include "cardscreen.h"

s32 func_80067174(void *w);
void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
void func_80065064(void);

static unsigned flaw; /* flawed-model controls: 0 = the faithful model */
enum { FLAW_MAX = 22 };

#define A_G1B92 0x000C1B92u
#define CHOICE_MASK 0x60000000u

static Params P;
static CfObs oc, om;

static unsigned c_step[13], c_choice5, c_okrec, c_badrec, c_poll_present, c_poll_gone, c_waitdec, c_s2back, c_s2go1, c_s2go2, c_s2wait, c_save[7], c_load[7];
static unsigned c_s4set, c_s4clr, c_s11set, c_s11clr, c_sndfull;

static s32 leave(unsigned sub) {
    W8(5) = (u8)sub;
    W8(6) = 0;
    W8(7) = 0;
    return 0;
}

static void sound(u32 code) {
    func_8001A008((s16)code, 1, 0);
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
        b13[j] = ps1ram[A_ROWS + 13u * rec[0x100] + j];
    }
    for (j = 0; j < 8; j++) {
        b8[j] = rec[0x101 + j];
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
        func_80053A30();
        if ((s8)W8(4) == 1) {
            func_8005382C(0, R32(0x8CAEC), -1);
        } else {
            func_8005382C(0, R32(0x8CB40), -1);
        }
        func_8005382C(1, R32(0x8CAF8 + 4 * (flaw == 2 ? 1u : (u32)ps1ram[A_CHOSEN])), -1);
        func_8005382C(2, R32(0x8CB20), -1);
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
                if (rec[0x109] != (flaw == 4 ? 1 : 0)) {
                    c_badrec++;
                    sound(0x83);
                    return 1;
                }
            } else if ((s8)W8(4) == 1) {
                if ((u32)rec[0x109] >= (flaw == 5 ? 2u : 3u)) {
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
            func_8005382C(2, R32(0x8CB24), -1);
            if ((s8)W8(4) == 1) {
                func_8005382C(3, R32(0x8CB28), -1);
            } else {
                func_8005382C(3, R32(0x8CB4C), -1);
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
                func_8005382C(3, R32(0x8CB2C), -1);
                W8(6) = (u8)(W8(6) + 1);
            } else {
                c_s2go2++;
                func_8005382C(3, R32(0x8CB50), -1);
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
        func_80065064();
        ss_pack();
        r = (s16)(L->save(ps1ram[A_CHOSEN], (const char *)native(R32(A_NAMES + 4 * (u32)ps1ram[A_SEL])), ring, 0x1F00) + 1);
        c_save[(u32)r < 6u ? r : 6]++;
        switch ((u32)r < 6u ? r : -1) {
        case 1:
            buffers(flaw == 15 ? ps1ram + REC(0) : ring);
            W8(6) = (u8)(W8(6) + 1);
            func_8005382C(3, R32(0x8CB30), -1);
            return 1;
        case 2:
            return leave(flaw == 13 ? 3 : 2);
        case 3:
            return leave(3);
        case 5:
            return leave(flaw == 14 ? 3 : 4);
        default:
            func_8005382C(3, R32(0x8CB34), -1);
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
            func_8005382C(3, R32(0x8CB54), -1);
            return 1;
        case 2:
            return leave(2);
        case 5:
            return leave(4);
        default:
            func_8005382C(3, R32(0x8CB58), -1);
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
    ps1ram[A_G1B92] = (u8)(0x80 | (P.seed & 0x3Eu));
    for (k = 0; k < P.npass; k++) {
        r = L == &cf_layer_c ? func_80067174(ps1ram + WORK) : model(L);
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
    choice = rnd() % 8u == 0 ? (rnd() & 0xFFu) : rnd() % 8u; /* D_80098A04 is a byte: the store keeps all 8 bits, a choice above 7 reaches records past the eighth */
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
                fprintf(stderr, "func_80067174: case %u (kind %d slot %d state %d step %d): %s\n", i, p.kind, p.slot, p.state, p.step, d);
                FT_CHECK(d == NULL);
            }
            bad++;
        }
    }
    return bad;
}

/* ---- literal rows: the absolute expectation by formula ---------------------------------------------------------------------------------- */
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

static void expect_work(const u8 *ram, int state, int sub, int step, int flag7) {
    FT_CHECK(ram[WORK + 4] == (u8)state && ram[WORK + 5] == (u8)sub && ram[WORK + 6] == (u8)step && ram[WORK + 7] == (u8)flag7);
}

/* a sound call (code, 1, 0) was queued as the first entry of the queue: the pointer moved 0x14, the entry's tag byte 0, the halfword at +2 the code */
static void expect_sound(const u8 *ram, u32 code) {
    FT_CHECK(*(const u32 *)(ram + A_SNDQ) == (u32)PS1_KSEG0_BASE + SNDQ_AT + 0x14u);
    FT_CHECK(ram[SNDQ_AT] == 0 && *(const u16 *)(ram + SNDQ_AT + 2) == code);
    FT_CHECK(*(const u32 *)(ram + SNDQ_AT + 4) == 1 && *(const u32 *)(ram + SNDQ_AT + 8) == 0);
}

static void literal_rows(void) {
    Params p;
    const u8 *ram;
    u32 k;
    u8 want;

    /* 1: step 0, state 1: the wait 0x1E, step 1, return 1; the timer and the flag byte as they were */
    p = lit();
    p.step = 0;
    p.state = 1;
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1);
    expect_work(ram, 1, 5, 1, 0x5A);
    FT_CHECK(*(const u32 *)(ram + WORK + 0x10) == 0x1E && *(const u32 *)(ram + WORK + 0xC) == 4);
    /* 2: step 1, state 1, the choice 2 and the record's +0x109 below 3: the selected buffers from the record (row 0x100), the byte before from D_8008D029, step 2, the
     * sound 0x82; D_80098A04 = 2 */
    p = lit();
    p.step = 1;
    p.state = 1;
    p.flags = 0x40000000u | 2u;
    p.row[2] = 7;
    p.r109[2] = 2;
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1);
    expect_work(ram, 1, 5, 2, 0x5A);
    FT_CHECK(ram[A_SEL] == 2);
    for (k = 0; k < 13; k++) {
        FT_CHECK(ram[BUF13_AT + 5 * 0x20 + 2 + k] == row_byte(13 * 7 + k));
    }
    for (k = 0; k < 8; k++) {
        FT_CHECK(ram[BUF8_AT + 5 * 0x10 + k] == rec_pre(2, 0x101 + k));
    }
    FT_CHECK(ram[BUF13_AT + 5 * 0x20] == (u8)(0xC0 + 2));
    expect_sound(ram, 0x82);
    /* 3: the same in state 2 with +0x109 = 2: refused (state 2 needs 0): the sound 0x83, step and buffers unchanged; and with +0x109 = 0: taken */
    p.state = 2;
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1);
    expect_work(ram, 2, 5, 1, 0x5A);
    expect_sound(ram, 0x83);
    FT_CHECK(ram[BUF13_AT + 5 * 0x20 + 2] == (u8)(0x11 * 6 + 2));
    p.r109[2] = 0;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 2, 5, 2, 0x5A);
    expect_sound(oc.ram, 0x82);
    /* 4: the choice 5 (back): sub 0, step and flag byte cleared, the sound 0x83, D_80098A04 = 5 */
    p = lit();
    p.step = 1;
    p.state = 1;
    p.flags = 0x20000000u | 5u;
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1 && ram[A_SEL] == 5);
    expect_work(ram, 1, 0, 0, 0);
    expect_sound(ram, 0x83);
    /* 5: step 1 without a choice: the wait 9 counts down to 8; at 0 it is 0x1E again and a card that is there leaves the screen where it is; no card: sub 2 */
    p = lit();
    p.step = 1;
    p.state = 1;
    p.flags = 0;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(*(const u32 *)(oc.ram + WORK + 0x10) == 8);
    expect_work(oc.ram, 1, 5, 1, 0x5A);
    p.wait = 0;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(*(const u32 *)(oc.ram + WORK + 0x10) == 0x1E);
    expect_work(oc.ram, 1, 5, 1, 0x5A);
    p.kind = 3;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 1);
    expect_work(oc.ram, 1, 2, 0, 0);
    /* 6: step 2: a nonzero choice: sub 5 again, step and flag cleared; choice 0 in state 1: step 3, timer 0xF; in state 2: step 10, timer 0xF */
    p = lit();
    p.step = 2;
    p.state = 1;
    p.flags = 0x40000000u | 3u;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 1, 5, 0, 0);
    p.flags = 0x40000000u;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 1, 5, 3, 0x5A);
    FT_CHECK(*(const u32 *)(oc.ram + WORK + 0xC) == 0xF);
    p.state = 2;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 2, 5, 10, 0x5A);
    FT_CHECK(*(const u32 *)(oc.ram + WORK + 0xC) == 0xF);
    /* 7: step 3, the timer 1, a fresh card, the chosen file DASH01: saved, the bytes of the file are a valid image of the six checksums, the buffers from the ring's
     * +0x100 row, step 4, return 1 */
    p = lit();
    p.step = 3;
    p.state = 1;
    p.timer = 1;
    p.flags = 0;
    for (k = 0; k < 5; k++) {
        p.fk[k] = 0;
    }
    FT_CHECK(run(&p) == NULL);
    ram = oc.ram;
    FT_CHECK(oc.v[0] == 1);
    expect_work(ram, 1, 5, 4, 0x5A);
    {
        McdEntry e;
        char nm[32];
        const u8 *img = P.slot ? oc.img1 : oc.img0;
        u8 rowbyte = ram[SS_RING + 0x100];

        name_of(nm, sizeof(nm), 1);
        FT_CHECK(mcd_find((u8 *)img, nm, &e) == MCD_OK);
        memcpy(ps1ram + SS_RING, img + (size_t)e.block * MCD_BLOCK, 0x1F00);
        FT_CHECK(ss_verify() == 0);
        FT_CHECK(memcmp(ps1ram + SS_RING, ram + SS_RING, 0x1F00) == 0);
        for (k = 0; k < 13; k++) {
            FT_CHECK(ram[BUF13_AT + 5 * 0x20 + 2 + k] == ram[A_ROWS + 13u * rowbyte + k]);
        }
        for (k = 0; k < 8; k++) {
            FT_CHECK(ram[BUF8_AT + 5 * 0x10 + k] == ram[SS_RING + 0x101 + k]);
        }
    }
    /* 8: step 3, the timer 3: counted down to 2, nothing else */
    p.timer = 3;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 1, 5, 3, 0x5A);
    FT_CHECK(*(const u32 *)(oc.ram + WORK + 0xC) == 2);
    /* 9: step 3 on an unformatted card: sub 4 (the card's ready result 4 through the save), return 0 */
    p.timer = 1;
    p.kind = 2;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 0);
    expect_work(oc.ram, 1, 4, 0, 0);
    /* 10: step 4: bit 19 clear: nothing; set: sub 0, step and flag byte cleared */
    p = lit();
    p.step = 4;
    p.flags = 0;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 1, 5, 4, 0x5A);
    p.flags = 0x80000u;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 1, 0, 0, 0);
    /* 11: step 11: bit 31 set: state 3 and bit 0 of D_800C1B92; clear: nothing; the byte starts as 0x80 | (seed & 0x3E) = 0xC0 for the seed 77 */
    p = lit();
    p.step = 11;
    p.flags = (1u << 31);
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 3, 5, 11, 0x5A);
    want = (u8)(0x80 | (77u & 0x3Eu));
    FT_CHECK(oc.ram[A_G1B92] == (u8)(want | 1));
    p.flags = 0;
    FT_CHECK(run(&p) == NULL);
    expect_work(oc.ram, 1, 5, 11, 0x5A);
    FT_CHECK(oc.ram[A_G1B92] == want);
    /* 12: steps 5..9 and 12 and a negative step return 1 and change nothing but the transcript */
    for (k = 5; k <= 9; k++) {
        p = lit();
        p.step = (s32)k;
        FT_CHECK(run(&p) == NULL);
        FT_CHECK(oc.v[0] == 1);
        expect_work(oc.ram, 1, 5, (int)k, 0x5A);
    }
    p = lit();
    p.step = -1;
    FT_CHECK(run(&p) == NULL);
    FT_CHECK(oc.v[0] == 1);
    expect_work(oc.ram, 1, 5, 0xFF, 0x5A);
}

void functest_func_80067174(void) {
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
            fprintf(stderr, "func_80067174: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;
    cf_obs_free(&oc);
    cf_obs_free(&om);
}
