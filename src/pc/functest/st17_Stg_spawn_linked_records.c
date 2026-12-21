/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, pool and window addresses and the stored words read off the asm; the pool states and noise are made up. */
/* Equivalence test of the FUNCTIONAL `Stg_spawn_linked_records` of the st17 overlay (src/ovl/st17/air_battle_timeline.c; the C symbol of the PC build is st17__Stg_spawn_linked_records).
 * The model follows the asm and works on byte images of everything the function and its callees touch (the pool of 0x3C0-byte slots, the pool of 0x5A4-byte
 * records, the Hud rows 2..5, the in-use words, the count Hud_rows_taken, the globals D_800C1B6C/6E and St17_air_battle_pool_record_ptr/4C/50). The callees run for real in the PC
 * build, so the model also does their work: the two pool takers (the first slot whose bit 31 - n of the in-use word is clear: bit set, header words +0x10 +0x78
 * +4 +8 +0xC +0x74 and halfword +2 cleared, byte +6 = 3), Hud_row5_setup (row 5: byte +0 = 3, +0xC = the third argument, +0xD = 1, halfwords +0x18 +0x1A = 0) and
 * Hud_row_take (nothing at a count of 3 or more or with no free row among rows 2..4, else the first free row: halfwords +0x18 +0x1A = 0, count + 1, byte +0 = 3,
 * +0xD = 1, +0xC, word +0x10, word +0x20 = the object).
 * Body: D_800C1B6E = byte 8 of the table Q (a word at +0x28 of the table D_80098844 names it) << 5; a slot from the first pool (when got: bytes +0 = 1, +2 = 0xA,
 * +4 = 1, +3 = the argument's byte 3, pos (+0x14) = (0, -0x400, 0), halfwords +0x44 +0x46 +0x48 +0x54 +0x56 +0x58 = 0, words +0x1C +0x20 +0x24 = the pos
 * halfwords << 16, copies 8 bytes +0x14 -> +0x2C, 16 bytes +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C, word +0x328 = the argument; f03 0: D_800C1B6C = D_800C1B6E, bytes
 * +0xAC = 0, +0xAD = 0xFF, +0xC = 0; else D_800C1B6C += byte 0xB of Q << 5, clamped to D_800C1B6E, bytes +0xAC = 1, +0xAD = 0xFF, +0xC = 0x2E; St17_air_battle_pool_record_ptr = the slot);
 * Hud_row5_setup(0, 0, byte 0xA of Q); then f03 0: a second slot of the first pool (camera: bytes +0 = 1, +2 = 0x66, +3 = 0, +0xC = 5, pos (0, -0xC00, 0x3070), the
 * same clears, words and copies; St17_air_battle_camera_record_ptr = the slot), other f03: a record of the second pool (bytes +0 = 1, +4 = 0; f03 1: +2 = 0x12, +3 = 1, pos (0, -0x1A00,
 * 0x600), halfword +0x56 = 0, Hud_row_take(0, 0, 0x60, 0x2C004000); else +2 = 0xF, +3 = 0, pos (0, -0x800, 0x800), +0x56 = 0x400, Hud_row_take(0, 0, 0x50, 0x2C004080);
 * halfwords +0xB0 +0x6E = 0; the same clears, words and copies; the argument's address at +0x3C0 for f03 1; St17_air_battle_pod_record_ptr = the record). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "kernel.h"
#include "ovl/stgrec.h"

#include <stdio.h>
#include <string.h>

void st17__Stg_spawn_linked_records(void *arg0);

#define ARG 0x00140000u    /* the argument record */
#define TBLP 0x00160000u   /* the table D_80098844 names */
#define TBLQ 0x00161000u   /* the table its word at +0x28 names */
#define POOLA 0x0009F108u  /* D_8009F108: 16 slots of 0x3C0 */
#define POOLB 0x000C3580u  /* Pool_class40_records: 4 records of 0x5A4 */
#define HUD 0x000BBDC0u    /* Hud rows 2..4, then row 5 at +0x6C */
#define O_USEDA 0x000987E8u
#define O_USEDB 0x00098B20u
#define O_CNT 0x00098AF0u
#define O_TBLP 0x00098844u
#define O_G6C 0x000C1B6Cu
#define O_G6E 0x000C1B6Eu
#define O_G48 0x00122B48u
#define O_G4C 0x00122B4Cu
#define O_G50 0x00122B50u
#define AW 0x3C00u
#define BW 0x1690u
#define HW 0x90u
#define GW 0x100u
#define QW 0x10u

typedef struct {
    u8 a[AW], b[BW], h[HW], arg[GW], q[QW];
    u32 usedA, usedB, cnt, g6c, g6e, g48, g4c, g50;
} St;

static u32 g16(const u8 *p, u32 off) {
    u16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static void p16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static void p32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}
static u32 g32(const u8 *p, u32 off) {
    u32 v;

    memcpy(&v, p + off, 4);
    return v;
}
static u32 addr(u32 off) {
    return PS1_A(ps1ram + off);
}

static void put(const St *s) {
    memcpy(ps1ram + POOLA, s->a, AW);
    memcpy(ps1ram + POOLB, s->b, BW);
    memcpy(ps1ram + HUD, s->h, HW);
    memcpy(ps1ram + ARG, s->arg, GW);
    memcpy(ps1ram + TBLQ, s->q, QW);
    p32(ps1ram, TBLP + 0x28, addr(TBLQ));
    p32(ps1ram, O_TBLP, addr(TBLP));
    p32(ps1ram, O_USEDA, s->usedA);
    p32(ps1ram, O_USEDB, s->usedB);
    p32(ps1ram, O_CNT, s->cnt);
    p16(ps1ram, O_G6C, s->g6c);
    p16(ps1ram, O_G6E, s->g6e);
    p32(ps1ram, O_G48, s->g48);
    p32(ps1ram, O_G4C, s->g4c);
    p32(ps1ram, O_G50, s->g50);
}
static void get(St *s) {
    memset(s, 0, sizeof *s);
    memcpy(s->a, ps1ram + POOLA, AW);
    memcpy(s->b, ps1ram + POOLB, BW);
    memcpy(s->h, ps1ram + HUD, HW);
    memcpy(s->arg, ps1ram + ARG, GW);
    memcpy(s->q, ps1ram + TBLQ, QW);
    s->usedA = g32(ps1ram, O_USEDA);
    s->usedB = g32(ps1ram, O_USEDB);
    s->cnt = g32(ps1ram, O_CNT);
    s->g6c = g16(ps1ram, O_G6C);
    s->g6e = g16(ps1ram, O_G6E);
    s->g48 = g32(ps1ram, O_G48);
    s->g4c = g32(ps1ram, O_G4C);
    s->g50 = g32(ps1ram, O_G50);
}

/* the first free slot n (bit 31 - n of the word clear) of an n-slot pool, or -1; marks it and clears its header */
static int take(u32 *used, u8 *pool, u32 stride, int n) {
    int i;

    for (i = 0; i < n; i++) {
        if ((*used & ((1u << 31) >> i)) == 0) {
            u8 *s = pool + (u32)i * stride;

            p32(s, 0x10, 0);
            p32(s, 0x78, 0);
            *used |= (1u << 31) >> i;
            p16(s, 2, 0);
            p32(s, 4, 0);
            p32(s, 0xC, 0);
            p32(s, 8, 0);
            s[6] = 3; /* PS1-layout */
            p32(s, 0x74, 0);
            return i;
        }
    }
    return -1;
}

static void row_take(St *s, u32 obj, u32 bC, u32 w10, int flaw) {
    u32 i;

    if (flaw == 3 ? s->cnt > 3 : s->cnt >= 3)
        return;
    for (i = 0; i < 3; i++) {
        u8 *r = s->h + i * 0x24;

        if (r[0] == 0) { /* PS1-layout */
            p16(r, 0x18, 0);
            p16(r, 0x1A, 0);
            s->cnt += 1;
            r[0] = 3; /* PS1-layout */
            r[0xD] = 1; /* PS1-layout */
            r[0xC] = (u8)(flaw == 2 ? (bC == 0x60 ? 0x50 : 0x60) : bC); /* PS1-layout */
            p32(r, 0x10, w10);
            p32(r, 0x20, obj);
            return;
        }
    }
}

/* the clears, the words and the copies every record of the three paths gets */
static void motion(u8 *r, int clr56) {
    if (clr56)
        p16(r, 0x56, 0);
    p16(r, 0x58, 0);
    p16(r, 0x54, 0);
    p16(r, 0x48, 0);
    p16(r, 0x46, 0);
    p16(r, 0x44, 0);
    p32(r, 0x1C, (u32)(s32)(s16)g16(r, 0x14) << 16);
    p32(r, 0x20, (u32)(s32)(s16)g16(r, 0x16) << 16);
    p32(r, 0x24, (u32)(s32)(s16)g16(r, 0x18) << 16);
    memmove(r + 0x2C /* PS1-layout */, r + 0x14 /* PS1-layout */, 8);
    memmove(r + 0x34 /* PS1-layout */, r + 0x1C /* PS1-layout */, 0x10);
    memmove(r + 0x5C /* PS1-layout */, r + 0x54 /* PS1-layout */, 8);
}

static void model(St *s, int flaw) {
    u32 q8 = s->q[8], qA = s->q[0xA], qB = s->q[0xB]; /* PS1-layout */
    u32 f03 = s->arg[3]; /* PS1-layout */
    int i;

    s->g6e = (q8 << 5) & 0xFFFF;
    i = take(&s->usedA, s->a, 0x3C0, 16);
    if (i >= 0) {
        u8 *r = s->a + (u32)i * 0x3C0;

        r[0] = 1; /* PS1-layout */
        r[2] = 0xA; /* PS1-layout */
        r[4] = 1; /* PS1-layout */
        p16(r, 0x14, 0);
        r[3] = (u8)f03; /* PS1-layout */
        p16(r, 0x16, 0u - 0x400u);
        p16(r, 0x18, 0);
        motion(r, 1);
        p32(r, 0x328, addr(ARG));
        if (r[3] == 0) { /* PS1-layout */
            s->g6c = s->g6e;
            r[0xAC] = 0; /* PS1-layout */
            r[0xAD] = 0xFF; /* PS1-layout */
            r[0xC] = 0; /* PS1-layout */
        } else {
            s->g6c = (s->g6c + (qB << 5)) & 0xFFFF;
            if (flaw != 1 && (s32)(s16)s->g6c > (s32)(s16)s->g6e)
                s->g6c = s->g6e;
            r[0xAC] = 1; /* PS1-layout */
            r[0xAD] = 0xFF; /* PS1-layout */
            r[0xC] = 0x2E; /* PS1-layout */
        }
        s->g48 = addr(POOLA + (u32)i * 0x3C0);
    }
    /* Hud_row5_setup(0, 0, byte 0xA of Q): row 5 */
    s->h[0x6C] = 3; /* PS1-layout */
    s->h[0x6C + 0xC] = (u8)qA; /* PS1-layout */
    s->h[0x6C + 0xD] = 1; /* PS1-layout */
    p16(s->h, 0x6C + 0x18, 0);
    p16(s->h, 0x6C + 0x1A, 0);
    if (f03 == 0) {
        i = take(&s->usedA, s->a, 0x3C0, 16);
        if (i >= 0) {
            u8 *r = s->a + (u32)i * 0x3C0;

            p16(r, 0x14, 0);
            r[0] = 1; /* PS1-layout */
            r[2] = 0x66; /* PS1-layout */
            p16(r, 0x16, 0u - 0xC00u);
            p16(r, 0x18, 0x3070);
            r[3] = 0; /* PS1-layout */
            motion(r, 1);
            r[0xC] = 5; /* PS1-layout */
            s->g4c = addr(POOLA + (u32)i * 0x3C0);
        }
    } else {
        i = take(&s->usedB, s->b, 0x5A4, 4);
        if (i >= 0) {
            u8 *r = s->b + (u32)i * 0x5A4;
            u32 obj = addr(POOLB + (u32)i * 0x5A4);

            r[0] = 1; /* PS1-layout */
            if (f03 == 1) {
                r[2] = 0x12; /* PS1-layout */
                p16(r, 0x16, 0u - 0x1A00u);
                r[3] = 1; /* PS1-layout */
                p16(r, 0x14, 0);
                p16(r, 0x18, 0x600);
                p16(r, 0x56, 0);
                p16(r, 0xB0, 0);
                p16(r, 0x6E, 0);
                row_take(s, obj, 0x60, 0x2C004000u, flaw);
            } else {
                r[2] = 0xF; /* PS1-layout */
                p16(r, 0x16, 0u - 0x800u);
                p16(r, 0x18, 0x800);
                r[3] = 0; /* PS1-layout */
                p16(r, 0x14, 0);
                p16(r, 0x56, 0x400);
                p16(r, 0xB0, 0);
                p16(r, 0x6E, 0);
                row_take(s, obj, 0x50, 0x2C004080u, flaw);
            }
            r[4] = 0; /* PS1-layout */
            motion(r, 0);
            if (r[2] == 0x12) /* PS1-layout */
                p32(r, 0x3C0, addr(ARG));
            s->g50 = obj;
        }
    }
}

/* the whole grid for one flaw of the model; returns the number of disagreements */
static u32 run(int flaw, int report) {
    static const u32 USEDA[] = {0, 1u << 31, 0xFFFE0000u, 0xFFFF0000u, 0x7FFF0000u, 0xFFFC0000u, 0xAAAA5A5Au};
    static const u8 F03[] = {0, 1, 2, 0xFF};
    static const u8 QV[][3] = {{0, 0, 0}, {1, 2, 3}, {0xFF, 0x7F, 0x80}, {0x7F, 0xFF, 0xFF}, {0x40, 0x10, 0x20}};
    static const u32 CNT[] = {0, 1, 2, 3};
    static u8 noise[0x8000];
    static St in, exp, got;
    u32 a, b, c, d, e, f, k, bad = 0, n = 0, s = 0x1234567u;

    for (k = 0; k < sizeof noise; k++) {
        s = s * 1664525u + 1013904223u;
        noise[k] = (u8)(s >> 16);
    }
    for (a = 0; a < sizeof USEDA / sizeof USEDA[0]; a++)
        for (b = 0; b < 16; b++)
            for (c = 0; c < sizeof F03; c++)
                for (d = 0; d < 4; d++)
                    for (e = 0; e < 8; e++)
                        for (f = 0; f < sizeof QV / sizeof QV[0]; f++) {
                            u32 off = (n++ * 0x9B1u) % (sizeof noise - 0x6000u);

                            memset(&in, 0, sizeof in);
                            memcpy(in.a, noise + off, AW);
                            memcpy(in.b, noise + off + 0x100, BW);
                            memcpy(in.h, noise + off + 0x200, HW);
                            memcpy(in.arg, noise + off + 0x300, GW);
                            memcpy(in.q, noise + off + 0x400, QW);
                            in.arg[3] = F03[c]; /* PS1-layout */
                            in.q[8] = QV[f][0]; /* PS1-layout */
                            in.q[0xA] = QV[f][1]; /* PS1-layout */
                            in.q[0xB] = QV[f][2]; /* PS1-layout */
                            in.usedA = USEDA[a] | (noise[off + 0x500] & 0xFFu);
                            in.usedB = (b << 28) | (noise[off + 0x501] & 0xFFu);
                            in.cnt = CNT[d];
                            for (k = 0; k < 3; k++)
                                in.h[k * 0x24] = (e >> k & 1) ? 3 : 0; /* PS1-layout */
                            in.g6c = g16(noise, off + 0x510);
                            in.g6e = g16(noise, off + 0x512);
                            in.g48 = g32(noise, off + 0x514);
                            in.g4c = g32(noise, off + 0x518);
                            in.g50 = g32(noise, off + 0x51C);

                            exp = in;
                            model(&exp, flaw);
                            put(&in);
                            st17__Stg_spawn_linked_records(ps1ram + ARG);
                            get(&got);
                            if (memcmp(&got, &exp, sizeof got) != 0) {
                                if (report && bad < 3) {
                                    const u8 *g = (const u8 *)&got, *x = (const u8 *)&exp;

                                    for (k = 0; k < sizeof got; k++)
                                        if (g[k] != x[k]) {
                                            fprintf(stderr, "st17 Stg_spawn_linked_records (f03 %u usedA %08X usedB %08X cnt %u rows %u): first difference at image +0x%X: got 0x%02X, want 0x%02X\n",
                                                    F03[c], in.usedA, in.usedB, in.cnt, e, k, g[k], x[k]);
                                            break;
                                        }
                                }
                                bad++;
                            }
                        }
    return bad;
}

void functest_st17_Stg_spawn_linked_records(void) {
    static u8 keep_a[AW], keep_b[BW], keep_h[HW], keep_arg[GW], keep_p[0x30], keep_q[QW], keep_g[0x100];
    u32 bad;

    memcpy(keep_a, ps1ram + POOLA, AW);
    memcpy(keep_b, ps1ram + POOLB, BW);
    memcpy(keep_h, ps1ram + HUD, HW);
    memcpy(keep_arg, ps1ram + ARG, GW);
    memcpy(keep_p, ps1ram + TBLP, sizeof keep_p);
    memcpy(keep_q, ps1ram + TBLQ, QW);
    memcpy(keep_g, ps1ram + O_TBLP, 0x100); /* D_80098844 .. D_80098944: the in-use words 987E8, 98B20 and the count 98AF0 are outside; saved below */
    {
        u32 used_a = g32(ps1ram, O_USEDA), used_b = g32(ps1ram, O_USEDB), cnt = g32(ps1ram, O_CNT), g48 = g32(ps1ram, O_G48), g4c = g32(ps1ram, O_G4C),
            g50 = g32(ps1ram, O_G50), g6 = g32(ps1ram, O_G6C), g6e = g16(ps1ram, O_G6E);

        bad = run(0, 1);
        FT_CHECK(bad == 0);
        /* hand mutants of the model: the real function must disagree with each */
        FT_CHECK(run(1, 0) > 0); /* no clamp of D_800C1B6C */
        FT_CHECK(run(2, 0) > 0); /* the two Hud_row_take bytes swapped */
        FT_CHECK(run(3, 0) > 0); /* a count of 3 still takes a row */

        p32(ps1ram, O_USEDA, used_a);
        p32(ps1ram, O_USEDB, used_b);
        p32(ps1ram, O_CNT, cnt);
        p32(ps1ram, O_G48, g48);
        p32(ps1ram, O_G4C, g4c);
        p32(ps1ram, O_G50, g50);
        p32(ps1ram, O_G6C, g6);
        p16(ps1ram, O_G6E, g6e);
    }
    memcpy(ps1ram + O_TBLP, keep_g, 0x100);
    memcpy(ps1ram + POOLA, keep_a, AW);
    memcpy(ps1ram + POOLB, keep_b, BW);
    memcpy(ps1ram + HUD, keep_h, HW);
    memcpy(ps1ram + ARG, keep_arg, GW);
    memcpy(ps1ram + TBLP, keep_p, sizeof keep_p);
    memcpy(ps1ram + TBLQ, keep_q, QW);
}

/* The two callers execute the same stores after the independently modelled callee.
 * Compare whole player and callee images, including padding copied by the asm. */
void st17__St17_place_player_for_entry_mode_2(StgRec *);
void st17__St17_place_player_for_entry_mode_3(StgRec *);
#define PLAYER 0x000B51B0u
#define PLAYER_WIN 0x100u

static u32 placement_case(void (*fn)(StgRec *), int mutant) {
    static St in, exp, got;
    static u8 player[PLAYER_WIN], want[PLAYER_WIN];
    u32 i, mode, bad = 0;

    for (mode = 0; mode < 4; mode++) {
        memset(&in, 0, sizeof in);
        memset(in.a, 0xA5 + mode, sizeof in.a); memset(in.b, 0xA5 + mode, sizeof in.b);
        memset(in.h, 0xA5 + mode, sizeof in.h); memset(in.arg, 0xA5 + mode, sizeof in.arg);
        memset(in.q, 0xA5 + mode, sizeof in.q);
        in.g6c = 0x1234; in.g6e = 0x5678; in.g48 = 0x13579BDF; in.g4c = 0x2468ACE0; in.g50 = 0x10203040;
        in.arg[3] = (u8)mode;
        in.q[8] = 5; in.q[10] = 7; in.q[11] = 3;
        in.usedA = mode == 3 ? 0xFFFF0000u : (mode == 2 ? (1u << 31) : 0);
        in.usedB = mode == 3 ? 0xF0000000u : 0;
        in.cnt = mode;
        for (i = 0; i < PLAYER_WIN; i++) player[i] = (u8)(i * 17u + mode);
        memcpy(want, player, sizeof want);
        exp = in;
        model(&exp, 0);
        exp.arg[8] = 1; exp.arg[9] = 0; exp.arg[10] = 0; exp.arg[11] = 0;
        want[0] |= 3;
        p16(want, 0x14, 0); p16(want, 0x16, 0xFA3F); p16(want, 0x18, 0xFF00);
        p32(want, 0x1C, 0); p32(want, 0x20, 0xFA3F0000u); p32(want, 0x24, 0u - 0x1000000u);
        p16(want, 0x54, 0); p16(want, 0x56, mutant ? 0x801 : 0x800); p16(want, 0x58, 0);
        memcpy(want + 0x2C, want + 0x14, 8);
        memcpy(want + 0x34, want + 0x1C, 16);
        memcpy(want + 0x5C, want + 0x54, 8);
        want[0x76] = 1; want[0x74] = 0; p32(want, 0xC0, exp.g48);
        put(&in);
        memcpy(ps1ram + PLAYER, player, sizeof player);
        fn((StgRec *)(ps1ram + ARG));
        get(&got);
        if (memcmp(&got, &exp, sizeof got) || memcmp(ps1ram + PLAYER, want, sizeof want)) {
            if (!mutant) {
                const u8 *g = (const u8 *)&got, *x = (const u8 *)&exp;
                for (i = 0; i < sizeof got; i++) if (g[i] != x[i]) { fprintf(stderr, "callee mode %u offset %x got %02x want %02x\n", mode, i, g[i], x[i]); break; }
                for (i = 0; i < PLAYER_WIN; i++) if (ps1ram[PLAYER+i] != want[i]) { fprintf(stderr, "player mode %u offset %x got %02x want %02x\n", mode, i, ps1ram[PLAYER+i], want[i]); break; }
            }
            bad++;
        }
    }
    return bad;
}

static void placement_test(void (*fn)(StgRec *)) {
    static u8 keep_a[AW], keep_b[BW], keep_h[HW], keep_arg[GW], keep_p[0x30], keep_q[QW], keep_g[0x100], keep_player[PLAYER_WIN];
    u32 used_a = g32(ps1ram, O_USEDA), used_b = g32(ps1ram, O_USEDB), cnt = g32(ps1ram, O_CNT);
    u32 g48 = g32(ps1ram, O_G48), g4c = g32(ps1ram, O_G4C), g50 = g32(ps1ram, O_G50), g6 = g32(ps1ram, O_G6C);
    memcpy(keep_a, ps1ram + POOLA, AW); memcpy(keep_b, ps1ram + POOLB, BW); memcpy(keep_h, ps1ram + HUD, HW);
    memcpy(keep_arg, ps1ram + ARG, GW); memcpy(keep_p, ps1ram + TBLP, sizeof keep_p); memcpy(keep_q, ps1ram + TBLQ, QW);
    memcpy(keep_g, ps1ram + O_TBLP, sizeof keep_g); memcpy(keep_player, ps1ram + PLAYER, sizeof keep_player);
    FT_CHECK(placement_case(fn, 0) == 0);
    FT_CHECK(placement_case(fn, 1) > 0); /* mutant changes rotation y */
    p32(ps1ram, O_USEDA, used_a); p32(ps1ram, O_USEDB, used_b); p32(ps1ram, O_CNT, cnt);
    p32(ps1ram, O_G48, g48); p32(ps1ram, O_G4C, g4c); p32(ps1ram, O_G50, g50); p32(ps1ram, O_G6C, g6);
    memcpy(ps1ram + POOLA, keep_a, AW); memcpy(ps1ram + POOLB, keep_b, BW); memcpy(ps1ram + HUD, keep_h, HW);
    memcpy(ps1ram + ARG, keep_arg, GW); memcpy(ps1ram + TBLP, keep_p, sizeof keep_p); memcpy(ps1ram + TBLQ, keep_q, QW);
    memcpy(ps1ram + O_TBLP, keep_g, sizeof keep_g); memcpy(ps1ram + PLAYER, keep_player, sizeof keep_player);
}
void functest_st17_St17_place_player_for_entry_mode_2(void) { placement_test(st17__St17_place_player_for_entry_mode_2); }
void functest_st17_St17_place_player_for_entry_mode_3(void) { placement_test(st17__St17_place_player_for_entry_mode_3); }
