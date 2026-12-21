/* DATA-OK: test file, not game data (offsets, flag bits and synthetic values only; the tables are formulas). */
/* Equivalence test of `Moji_cmd_97_choice_select` (MATCHING since m7-lane6big1, written for its FUNCTIONAL C; src/main/collide_moji_hud.c; asm: asm/us/main/nonmatchings/collide_moji_hud/Moji_cmd_97_choice_select.s of the matching
 * build's split, 1,200 bytes): the choice command of a menu window (a MojiCmdFn: the title's Continue and the card screens), on a text slot of Moji_work (m7-card-t8h).
 * The expectation is the asm read instruction by instruction, written as `choice_model()` below with its registers and labels over a shadow image of the windows, in the
 * asm's load/store order (flags word +0, delay counter s16 +4, the script position +0x6C and the byte target +0x74 (both PS1 addresses), cursor s8 +0x71, count u8 +0x72,
 * the cursor memories +0x79/+0x7A/+0x7B, the pad edge halfword +0xBA, the target-table word +0x44, the halfword +0xC2):
 *   - flags bit 0x1000000 clear (the first call): flags := (flags | 0x1000000) & ~0x8000, cnt := 5, then T = the script byte [+1] (read AFTER those stores: the script
 *     may lie over the slot): 0x40 set: (0x80 sets flag 0x8000) cursor := +0x79; else 0x20: +0x7A; else 0x10: +0x7B; else (0x80 sets 0x8000) cursor := [+1] & 0x3F;
 *   - every call: flags := (flags | 0x10000000) & ~0x400000; D_80098A58 |= 0x40000; cnt > 0 (signed): cnt - 1 stored, shade (+0x78) := 0x80, return 0;
 *   - flags & 0x4000 with cursor (signed) != count (signed) - 1 and no triangle bit 0x1000 of +0xBA: shade := 0x80, return 0;
 *   - no cross bit 0x4000: triangle with flags & 0x8000 chooses, else the start bit 8 chooses with the state byte Game_work (signed) = 4, else shade := 0x80, return 0;
 *     a choice: sound 0x83 and cursor := count - 1 when (triangle and flags & 0x8000) or (start and state 4), else sound 0x82 (the sound call is Sound_queue_command, production C:
 *     it writes the 0x14-byte record at the write end Sound_queue_tail unless that is Effect_sprite_queue; modelled here from its source, which `make check` proves identical to its asm);
 *   - D_80098A58 &= ~0xFF; script byte [0] = 0xEA with the cursor (signed) not 0 and not 5: cursors 1..4 call Buster_sort_parts_by_stat1 / Buster_sort_parts_by_stat2 / Buster_sort_parts_by_stat3 /
 *     Buster_sort_parts_by_stat4 (asm: stubs; C now, replaced by recording stand-ins), any other cursor calls nothing; either way shade := 0x80, return 0;
 *   - else D_80098A58 |= 0x40000000 | (0xE8: Moji_list_items[cursor signed]; else cursor unsigned); *[+0x74] := 0xED; cnt := 5; flags := (flags | 0x400000) & 0xEEFF97FF;
 *     then with the position loaded again: N = the script byte [cursor signed + 2], [+1] & 0x40: byte +0x79 := cursor, Moji_list_saved_scroll := Moji_list_scroll; [+1] & 0x20: +0x7A := +0x71;
 *     [+1] & 0x10: +0x7B := +0x71 (each [+1] read again from the position); N = 0xFF: position += count (signed) + 2; else +0xC2 := N, the next script = Moji_script_table[N] or
 *     (+0x44 != 0) +0x44 + the halfword at +0x44 + 2N; +0x48 := +0x6C := it, +0x3E := +0x3C := +0x72 := 0; shade := 0x80, return 1.
 * Three independent views: (1) literal rows (below): each a complete expected image of the windows worked out by hand from the asm (no model); (2) `choice_model()`; (3) the C.
 * The model is checked against every literal row, the C against both; ALL of ps1ram and the scratchpad are compared after every choice_call (sf_diff, whose stray-byte controls go
 * through the same detection), with collateral-store controls in the slot, the queue and the scratchpad. Flawed models (FLAW_MAX) must each be rejected by the literal rows
 * and by the seeded sweep. The sweep has families: 0 plain (script, byte target, table and queue in their own windows), 1 the byte target over a slot byte or one of the
 * globals, 2 the script position over the slots, 3 the queue write end over the slots and the globals (including over its own variable), 4 the target-table word over the
 * slots; a family-1..4 case is kept only if the model's run is valid (it stays in the windows and dereferences KSEG0/KSEG1 pointers only: sf_oob), counted.
 * NOT COVERED: the four callees (Buster_sort_parts_by_stat1, Buster_sort_parts_by_stat2, Buster_sort_parts_by_stat3, Buster_sort_parts_by_stat4; stubs until m7-userpath59, C now with a stand-in hook each) are, in a case that may reach one, replaced by
 * stand-ins that record the call and return (no effect): which of the four is called, and that it is called at most once, is checked per case; their arguments (the script position) and
 * effects are NOT observable here (the stubs took none), so only the choice of the callee is covered. Those cases ran in a forked child until m7-ftcap1 (the stubs printed their line once,
 * and the child's stderr was read); the stand-ins now record in-process, with the same answer (0 no call, 1..4 exactly one call of that callee, -1 more than one call), and no fork:
 * the fork of an ASan process cost most of this test's time under pc-san. */
#include "functest.h"
#include "screenfix.h"
#include "pagediff.h"
#include "mojislot.h"
#include "wraps.h"

#include <stdlib.h>

#define SCR 0x00130000u /* the script area; the script position lies in SCR + 0x80 .. 0x17F, so that [cursor + 2] (cursor -128..127) stays inside */
#define SCR_LEN 0x300u
#define P0 (SCR + 0x100u)
#define W74 0x00131000u /* the byte target */
#define W74_LEN 0x20u
#define TBL 0x00132000u /* the table +0x44 points to: 0x200 halfwords */
#define TBL_LEN 0x400u
#define A_88F4 0x000988F4u /* Moji_list_saved_scroll */
#define A_899C 0x0009899Cu /* Moji_list_scroll */
#define A_8938 0x00098938u /* Sound_queue_tail: the write end of the sound queue */
#define A_GAME 0x000C1B10u /* Game_work: the game state byte */
#define A_BE2F8 0x000BE2F8u /* Moji_list_items: the byte table indexed by the signed cursor */
#define A_CACC 0x0008CACCu /* Moji_script_table: the word table indexed by the next-script byte */
#define A_QUEUE 0x000BE4F8u /* Sound_command_queue */
#define A_QEND 0x000BE6D8u  /* Effect_sprite_queue */
#define O_FLAGS 0x00u
#define O_CNT 0x04u
#define O_W44 0x44u
#define O_W48 0x48u
#define O_W6C 0x6Cu
#define O_B71 0x71u
#define O_B72 0x72u
#define O_W74 0x74u
#define O_SHADE 0x78u
#define O_B79 0x79u
#define O_B7A 0x7Au
#define O_B7B 0x7Bu
#define O_HBA 0xBAu
#define O_SC2 0xC2u
#define O_COLOR 0x3Eu
#define O_COLORSET 0x3Cu
#define FLAW_MAX 24

static int g_callee; /* the callee the last model run reached (0 none, 1..4 Buster_sort_parts_by_stat1 .. Buster_sort_parts_by_stat4) */
static int g_cov;
static u32 c_first, c_first_br[4], c_first_flag, c_dec, c_early, c_nopress, c_cross, c_tri_flag, c_start4, c_start_other, c_83, c_82, c_ea[7], c_e8, c_other, c_m40, c_m20, c_m10,
    c_ff, c_tbl0, c_tbl44, c_qfull;
static u32 c_try[5], c_valid[5], c_forks;
static u32 lit_detect[FLAW_MAX + 1];

#define CV(x)         \
    do {              \
        if (g_cov)    \
            (x)++;    \
    } while (0)

static u32 kp(u32 off) {
    return PS1_KSEG0_BASE | off;
}
/* a PS1 pointer value to an offset; a value that is not KSEG0/KSEG1 is not a valid run */
static u32 po(u32 a) {
    if ((a >> 29) != 4u && (a >> 29) != 5u) {
        sf_oob++;
    }
    return a & 0x1FFFFFFFu;
}

static void choice_add_windows(SfImg *m) {
    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, SCR, SCR_LEN);
    sf_add(m, W74, W74_LEN);
    sf_add(m, TBL, TBL_LEN);
    sf_add(m, 0x000988E0u, 0x20u);            /* Moji_list_saved_scroll */
    sf_add(m, 0x00098900u, 0x40u);            /* Sound_queue_tail and what its record can reach when the variable points at itself */
    sf_add(m, 0x00098990u, 0x20u);            /* Moji_list_scroll */
    sf_add(m, 0x00098A40u, 0x30u);            /* D_80098A58 */
    sf_add(m, A_GAME, 0x10u);                 /* Game_work */
    sf_add(m, A_BE2F8 - 0x80u, 0x100u);       /* the byte table, cursor -128..127 */
    sf_add(m, A_CACC, 0x400u);                /* the word table, N 0..255 */
    sf_add(m, A_QUEUE - 0x20u, 0x1E0u + 0x60u); /* the sound queue: 24 records, the end, and slack */
}

/* ---- the model: the asm, with its registers, on the image ---- */
static void choice_sound(SfImg *m, u32 code, int fl) {
    u32 p = sf_ld32(m, A_8938), q;

    if (p == kp(A_QEND)) {
        CV(c_qfull);
        return;
    }
    sf_st8(m, po(p), 0);
    q = fl == 20 ? p : sf_ld32(m, A_8938); /* the C and the asm load the write end again after the first store */
    sf_st16(m, po(q) + 2, (u16)code);
    sf_st32(m, po(q) + 4, 1);
    sf_st32(m, po(q) + 8, 0);
    sf_st32(m, A_8938, q + 0x14);
}

static void choice_set_flag(SfImg *m, u32 r) {
    u32 v0 = sf_ld32(m, r + O_FLAGS);

    sf_st32(m, r + O_FLAGS, v0 | 0x8000u);
}

static s32 choice_model(SfImg *m, u32 r, int fl) {
    u32 flags, v0, v1, a0, a1, a2, hba, t = 0, apre = 0;
    s32 st, b71, b72;

    g_callee = 0;
    flags = sf_ld32(m, r + O_FLAGS);
    if ((flags & 0x1000000u) != 0) {
        goto L54F5C;
    }
    CV(c_first);
    v0 = (flags | 0x1000000u) & (fl == 3 ? 0xFFFFFFFFu : 0xFFFF7FFFu);
    if (fl == 12) {
        a0 = sf_ld32(m, r + O_W6C);
        t = sf_ld8(m, po(a0) + 1); /* flawed: the script byte before the stores */
    }
    v1 = sf_ld32(m, r + O_W6C);
    sf_st32(m, r + O_FLAGS, v0);
    sf_st16(m, r + O_CNT, fl == 2 ? 4 : 5);
    if (fl != 12) {
        t = sf_ld8(m, po(v1) + 1);
    }
    if ((t & 0x40u) != 0) {
        CV(c_first_br[0]);
        if ((t & 0x80u) != 0) {
            CV(c_first_flag);
            choice_set_flag(m, r);
        }
        v0 = sf_ld8(m, r + (fl == 4 ? O_B7A : O_B79));
        sf_st8(m, r + O_B71, (u8)v0);
    } else if ((t & 0x20u) != 0) {
        CV(c_first_br[1]);
        if ((t & 0x80u) != 0) {
            choice_set_flag(m, r);
        }
        v0 = sf_ld8(m, r + (fl == 4 ? O_B79 : O_B7A));
        sf_st8(m, r + O_B71, (u8)v0);
    } else if ((t & 0x10u) != 0) {
        CV(c_first_br[2]);
        if ((t & 0x80u) != 0) {
            choice_set_flag(m, r);
        }
        v0 = sf_ld8(m, r + O_B7B);
        sf_st8(m, r + O_B71, (u8)v0);
    } else {
        CV(c_first_br[3]);
        if ((t & 0x80u) != 0) {
            choice_set_flag(m, r);
        }
        v0 = sf_ld32(m, r + O_W6C);
        v0 = sf_ld8(m, po(v0) + 1) & 0x3Fu;
        sf_st8(m, r + O_B71, (u8)v0);
    }
L54F5C:
    v0 = sf_ld32(m, r + O_FLAGS);
    v0 = (v0 | 0x10000000u) & 0xFFBFFFFFu;
    sf_st32(m, r + O_FLAGS, v0);
    v0 = sf_ld32(m, SF_FLAGS);
    a0 = (u32)(s32)(s16)sf_ld16(m, r + O_CNT);
    sf_st32(m, SF_FLAGS, v0 | 0x40000u);
    if ((s32)a0 > 0) {
        CV(c_dec);
        sf_st16(m, r + O_CNT, (u16)(a0 - (fl == 1 ? 2u : 1u)));
        goto L552E4;
    }
    v0 = sf_ld32(m, r + O_FLAGS) & 0x4000u;
    if (v0 == 0) {
        goto L54FD0;
    }
    b72 = (s8)sf_ld8(m, r + O_B72);
    b71 = (s8)sf_ld8(m, r + O_B71);
    if (fl != 10 && b71 != b72 - 1) {
        hba = sf_ld16(m, r + O_HBA);
        if ((hba & 0x1000u) == 0) {
            CV(c_early);
            goto L552E8;
        }
    }
L54FD0:
    v1 = sf_ld16(m, r + O_HBA);
    if ((v1 & 0x4000u) != 0) {
        CV(c_cross);
        v0 = v1 & 0x1000u;
        goto L5502C;
    }
    v0 = v1 & 0x1000u;
    if (v0 == 0) {
        v0 = v1 & 8u;
        goto L55004;
    }
    v0 = sf_ld32(m, r + O_FLAGS) & 0x8000u;
    if (fl == 9) {
        v0 = 1;
    }
    if (v0 != 0) {
        v0 = v1 & 0x1000u;
        goto L5502C;
    }
    v0 = v1 & 8u;
L55004:
    if (v0 == 0) {
        CV(c_nopress);
        goto L552E4;
    }
    st = (s8)sf_ld8(m, A_GAME);
    if (st != (fl == 8 ? 3 : 4)) {
        CV(c_start_other);
        goto L552E8;
    }
    v1 = sf_ld16(m, r + O_HBA);
    v0 = v1 & 0x1000u;
L5502C:
    if (v0 == 0) {
        v0 = v1 & 8u;
        goto L5504C;
    }
    v0 = sf_ld32(m, r + O_FLAGS) & 0x8000u;
    if (fl == 9) {
        v0 = 1;
    }
    if (v0 != 0) {
        CV(c_tri_flag);
        a0 = fl == 7 ? 0x82u : 0x83u;
        goto L5506C;
    }
    v0 = v1 & 8u;
L5504C:
    if (v0 == 0) {
        a0 = 0x82;
        goto L55088;
    }
    st = (s8)sf_ld8(m, A_GAME);
    if (st != (fl == 8 ? 3 : 4)) {
        a0 = 0x82;
        goto L55088;
    }
    CV(c_start4);
    a0 = 0x83;
L5506C:
    CV(c_83);
    v0 = sf_ld8(m, r + O_B72);
    sf_st8(m, r + O_B71, (u8)(v0 - 1));
    goto L55090;
L55088:
    CV(c_82);
L55090:
    choice_sound(m, a0, fl);
    v1 = fl == 13 ? 0xFFFF0000u : 0xFFFFFF00u;
    v0 = sf_ld32(m, SF_FLAGS);
    a0 = sf_ld32(m, r + O_W6C);
    sf_st32(m, SF_FLAGS, v0 & v1);
    v1 = sf_ld8(m, po(a0));
    if (v1 != 0xEAu) {
        goto L55150;
    }
    v1 = (u32)(s32)(s8)sf_ld8(m, r + O_B71);
    if ((v1 == 5u && fl != 19) || v1 == 0) {
        goto L55150;
    }
    if (v1 == 2u) {
        g_callee = fl == 18 ? 1 : 2;
    } else if ((s32)v1 < 3) {
        if (v1 == 1u) {
            g_callee = fl == 18 ? 2 : 1;
        } else {
            CV(c_ea[6]);
            goto L552E8;
        }
    } else if (v1 == 3u) {
        g_callee = 3;
    } else if (v1 == 4u) {
        g_callee = 4;
    } else {
        CV(c_ea[v1 == 5u ? 5 : 6]);
        goto L552E8;
    }
    CV(c_ea[g_callee - 1 < 4 ? v1 - 1 : 0]);
    goto L552E8;
L55150:
    v0 = sf_ld32(m, r + O_W6C);
    v1 = sf_ld8(m, po(v0));
    if (v1 != 0xE8u) {
        CV(c_other);
        v1 = sf_ld32(m, SF_FLAGS);
        a0 = fl == 5 ? (u32)(s32)(s8)sf_ld8(m, r + O_B71) : sf_ld8(m, r + O_B71);
        v1 |= 0x40000000u;
        v1 |= a0;
        sf_st32(m, SF_FLAGS, v1);
    } else {
        CV(c_e8);
        a0 = 0x40000000u;
        v1 = fl == 6 ? sf_ld8(m, r + O_B71) : (u32)(s32)(s8)sf_ld8(m, r + O_B71);
        v0 = sf_ld32(m, SF_FLAGS);
        v1 = sf_ld8(m, A_BE2F8 + v1);
        v0 |= a0;
        v0 |= v1;
        sf_st32(m, SF_FLAGS, v0);
    }
    if (fl == 11) {
        apre = sf_ld32(m, r + O_W6C); /* flawed: the position before the byte target's store */
    }
    v1 = sf_ld32(m, r + O_W74);
    sf_st8(m, po(v1), 0xED);
    sf_st16(m, r + O_CNT, 5);
    v0 = sf_ld32(m, r + O_FLAGS);
    v0 = (v0 | 0x400000u) & 0xEEFF97FFu;
    v1 = (u32)(s32)(s8)sf_ld8(m, r + O_B71);
    a0 = fl == 11 ? apre : sf_ld32(m, r + O_W6C);
    sf_st32(m, r + O_FLAGS, v0);
    a1 = v1;
    v1 += a0;
    v0 = sf_ld8(m, po(a0) + 1);
    a2 = sf_ld8(m, po(v1) + 2);
    if ((v0 & 0x40u) != 0) {
        CV(c_m40);
        sf_st8(m, r + O_B79, (u8)a1);
        if (fl != 14) {
            v0 = sf_ld8(m, A_899C);
            sf_st8(m, A_88F4, (u8)v0);
        }
    }
    v0 = sf_ld32(m, r + O_W6C);
    v0 = sf_ld8(m, po(v0) + 1) & (fl == 22 ? 0x10u : 0x20u);
    if (v0 != 0) {
        CV(c_m20);
        v0 = sf_ld8(m, r + O_B71);
        sf_st8(m, r + O_B7A, (u8)v0);
    }
    v0 = sf_ld32(m, r + O_W6C);
    v0 = sf_ld8(m, po(v0) + 1) & (fl == 22 ? 0x20u : 0x10u);
    a0 = a2 & 0xFFu;
    if (v0 != 0) {
        CV(c_m10);
        v0 = sf_ld8(m, r + O_B71);
        sf_st8(m, r + O_B7B, (u8)v0);
    }
    if (a0 != 0xFFu) {
        goto L55280;
    }
    CV(c_ff);
    v0 = fl == 15 ? sf_ld8(m, r + O_B72) : (u32)(s32)(s8)sf_ld8(m, r + O_B72);
    v1 = sf_ld32(m, r + O_W6C);
    v0 += 2;
    v1 += v0;
    sf_st32(m, r + O_W6C, v1);
    if (fl == 24) {
        sf_st8(m, r + O_B72, 0);
    }
    goto L552CC;
L55280:
    v1 = sf_ld32(m, r + O_W44);
    sf_st16(m, r + O_SC2, (u16)a2);
    if (v1 == 0) {
        CV(c_tbl0);
        v0 = sf_ld32(m, A_CACC + a0 * 4u);
    } else {
        CV(c_tbl44);
        v0 = a0 << 1;
        v0 += v1;
        v0 = sf_ld16(m, po(v0));
        v0 = fl == 16 ? v0 : v1 + v0;
    }
    sf_st32(m, r + O_W48, v0);
    sf_st32(m, r + O_W6C, v0);
    if (fl != 17) {
        sf_st8(m, r + O_COLOR, 0);
        sf_st8(m, r + O_COLORSET, 0);
    }
    if (fl != 23) {
        sf_st8(m, r + O_B72, 0);
    }
L552CC:
    sf_st8(m, r + O_SHADE, 0x80);
    return 1;
L552E4:
    if (fl == 21) {
        return 0;
    }
L552E8:
    sf_st8(m, r + O_SHADE, 0x80);
    return 0;
}

/* ---- running the C: with recording stand-ins when a callee may be reached ---- */
static u32 stub_calls; /* the stand-in calls of the current run */
static int stub_last;  /* the callee of the last of them, 1..4 */

static s32 choice_call(u32 r) {
    return Moji_cmd_97_choice_select((MojiSlot *)(ps1ram + r));
}

/* the four sorts are C (Buster_sort_parts_by_stat4 since m7-userpath58, the others since m7-userpath59; they were asm stubs): in a stand-in run their wraps (wraps.c, ft_hook_func_<name>) call
 * these stand-ins, which record the call and do nothing else (the stubs did nothing but print their name) */
#define SORT_STAND_IN(name, id)              \
    static void name##_stand_in(u8 *p) {     \
        (void)p;                             \
        stub_calls++;                        \
        stub_last = (id);                    \
    }
SORT_STAND_IN(Buster_sort_parts_by_stat1, 1)
SORT_STAND_IN(Buster_sort_parts_by_stat2, 2)
SORT_STAND_IN(Buster_sort_parts_by_stat3, 3)
SORT_STAND_IN(Buster_sort_parts_by_stat4, 4)

/* the callee the run reached: 0 none, 1..4 exactly one call of that callee, -1 more than one call (the rule the child's stderr lines gave before m7-ftcap1) */
static int stub_id(void) {
    return stub_calls == 0 ? 0 : stub_calls == 1 ? stub_last : -1;
}

/* the image to ps1ram and the call; use_child (the name kept from the forked child it once meant): the four callees replaced by the recording stand-ins for the call; *sid = the callee it reached */
static s32 exec_c(SfImg *pre, u32 r, int use_child, int *sid) {
    s32 ret;

    *sid = 0;
    if (!use_child) {
        sf_to_ram(pre);
        return choice_call(r);
    }
    c_forks++;
    stub_calls = 0;
    stub_last = 0;
    ft_hook_Buster_sort_parts_by_stat1 = Buster_sort_parts_by_stat1_stand_in;
    ft_hook_Buster_sort_parts_by_stat2 = Buster_sort_parts_by_stat2_stand_in;
    ft_hook_Buster_sort_parts_by_stat3 = Buster_sort_parts_by_stat3_stand_in;
    ft_hook_Buster_sort_parts_by_stat4 = Buster_sort_parts_by_stat4_stand_in;
    sf_to_ram(pre);
    ret = choice_call(r);
    ft_hook_Buster_sort_parts_by_stat1 = NULL;
    ft_hook_Buster_sort_parts_by_stat2 = NULL;
    ft_hook_Buster_sort_parts_by_stat3 = NULL;
    ft_hook_Buster_sort_parts_by_stat4 = NULL;
    *sid = stub_id();
    return ret;
}

/* screenfix.h's sf_diff() with the same answer (0, or the first differing offset + 1: RAM first, the scratchpad as PS1_RAM_SIZE + offset + 1), the same restore after a
 * difference and the same stray-byte controls, but comparing only the pages pagediff.h has marked (m7-ftcap1: sf_diff's three full scans of 2 MiB per call were most of the time).
 * Exact: the tracking began (pd_epoch) with ps1ram equal to sf_shadow; an unmarked page has not been stored to since, in ps1ram, and the shadow changes only by the overlay
 * of the expected windows below, whose pages are marked first (pd_mark), and by nothing else (sf_restore copies the shadow into ps1ram). So on every unmarked page ps1ram equals
 * the shadow, and the first difference lies on a marked page, found in address order. The stray RAM byte 0x1EFFFF lies on a page nothing else writes: its control store
 * faults, marks the page and must then be found there. Every PD_AUDIT-th call also runs sf_find() over all 2 MiB and checks the same answer. Without tracking: sf_diff(). */
static u32 choice_find(void) {
    u32 p, i;

    for (p = 0; p < PD_NPAGE; p++) {
        if (pd_dirty[p] && memcmp(ps1ram + p * PD_PAGE, sf_shadow + p * PD_PAGE, PD_PAGE) != 0) {
            for (i = p * PD_PAGE;; i++) {
                if (ps1ram[i] != sf_shadow[i]) {
                    return i + 1;
                }
            }
        }
    }
    i = sf_sp_find(sf_shadow_sp);
    return i ? PS1_RAM_SIZE + i : 0;
}
static u32 choice_diff_calls;
static u32 choice_diff(SfImg *want) {
    u32 w, d, p;

    if (!pd_on) {
        return sf_diff(want);
    }
    FT_CHECK(sf_have_shadow);
    for (w = 0; w < want->n; w++) {
        pd_mark(want->lo[w], want->len[w]);
        memcpy(sf_shadow + want->lo[w], want->buf + want->at[w], want->len[w]);
    }
    d = choice_find();
    if (++choice_diff_calls % PD_AUDIT == 1) {
        if (sf_find() != d) {
            FT_CHECK(sf_find() == d);
        }
        pd_audits++;
    }
    if (d != 0) {
        for (p = 0; p < PD_NPAGE; p++) { /* sf_restore() on the marked pages: the others are equal already */
            if (pd_dirty[p]) {
                memcpy(ps1ram + p * PD_PAGE, sf_shadow + p * PD_PAGE, PD_PAGE);
            }
        }
        memcpy(g_scratch, sf_shadow_sp, PS1_SCRATCH_SIZE);
        return d;
    }
    ps1ram[SF_STRAY] ^= 0x01u;
    d = choice_find();
    ps1ram[SF_STRAY] ^= 0x01u;
    FT_CHECK(d == SF_STRAY + 1u);
    g_scratch[SF_SP_STRAY] ^= 0x01u;
    d = choice_find();
    g_scratch[SF_SP_STRAY] ^= 0x01u;
    FT_CHECK(d == PS1_RAM_SIZE + SF_SP_STRAY + 1u);
    return 0;
}

/* one comparison: the C against the model `fl` on the image; nonzero = a difference (the return value, the callee, any byte of RAM or of the scratchpad) */
static int choice_mismatch(SfImg *pre, u32 r, int fl, int use_child, u32 *at) {
    SfImg fw = *pre;
    s32 ret, rm;
    int sid;
    u32 d;

    ret = exec_c(pre, r, use_child, &sid);
    sf_quiet = 1;
    sf_oob = 0;
    rm = choice_model(&fw, r, fl);
    sf_quiet = 0;
    d = choice_diff(&fw);
    if (at != NULL) {
        *at = d;
    }
    return d != 0 || ret != rm || (use_child ? sid != g_callee : g_callee != 0);
}

static void choice_report(const char *what, u32 d) {
    fprintf(stderr, "Moji_cmd_97_choice_select: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

/* ---- the base image and the literal rows ---- */
static void choice_base_image(SfImg *m) {
    u32 i;

    sf_reset(m);
    choice_add_windows(m);
    memset(m->buf, 0xA5, m->used);
    for (i = 0; i < 0x100u; i++) {
        sf_st8(m, A_BE2F8 - 0x80u + i, (u8)(0xC0u + i - 0x80u)); /* the byte at index idx (-128..127) is 0xC0 + idx */
    }
    for (i = 0; i < 0x100u; i++) {
        sf_st32(m, A_CACC + 4u * i, kp(0x00100000u) + 0x100u * i); /* the word for N is 0x80100000 + 0x100 N */
    }
    for (i = 0; i < 0x200u; i++) {
        sf_st16(m, TBL + 2u * i, (u16)(0x100u + 4u * i)); /* the halfword for 2N bytes in is 0x100 + 4 i */
    }
}

typedef struct {
    SfImg pre, want;
    u32 r;
    s32 ret;
    int callee;
    int child;
} Row;

/* setup: both images */
static void su8(Row *R, u32 off, u32 v) {
    sf_st8(&R->pre, off, (u8)v);
    sf_st8(&R->want, off, (u8)v);
}
static void su16(Row *R, u32 off, u32 v) {
    sf_st16(&R->pre, off, (u16)v);
    sf_st16(&R->want, off, (u16)v);
}
static void su32(Row *R, u32 off, u32 v) {
    sf_st32(&R->pre, off, v);
    sf_st32(&R->want, off, v);
}
/* expectation: the wanted image only */
static void e8(Row *R, u32 off, u32 v) {
    sf_st8(&R->want, off, (u8)v);
}
static void e16(Row *R, u32 off, u32 v) {
    sf_st16(&R->want, off, (u16)v);
}
static void e32(Row *R, u32 off, u32 v) {
    sf_st32(&R->want, off, v);
}

/* a row: the slot, flags, cnt, cursor, count, pad edge, the script bytes at the position */
static void choice_row_init(Row *R, u32 slot, u32 F, u32 cnt, u32 b71, u32 b72, u32 hba, const u8 *sc, u32 nsc) {
    u32 i, r = SF_REC + slot * SF_RECLEN;

    choice_base_image(&R->pre);
    R->want = R->pre;
    R->r = r;
    R->ret = 0;
    R->callee = 0;
    R->child = 0;
    su32(R, r + O_FLAGS, F);
    su16(R, r + O_CNT, cnt);
    su32(R, r + O_W44, 0);
    su32(R, r + O_W6C, kp(P0));
    su32(R, r + O_W74, kp(W74));
    su8(R, r + O_B71, b71);
    su8(R, r + O_B72, b72);
    su8(R, r + O_B79, 0x31);
    su8(R, r + O_B7A, 0x32);
    su8(R, r + O_B7B, 0x33);
    su16(R, r + O_HBA, hba);
    su16(R, r + O_SC2, 0x1234);
    for (i = 0; i < nsc; i++) {
        su8(R, P0 + i, sc[i]);
    }
    su32(R, SF_FLAGS, 0x10);
    su8(R, A_88F4, 0x11);
    su8(R, A_899C, 0x22);
    su32(R, A_8938, kp(A_QUEUE));
    su8(R, A_GAME, 0);
}

static u32 ncalls_sp;

static void choice_row_run(Row *R, const char *name) {
    u32 r = R->r, d, k, fl;
    int sid, use_child = R->callee != 0 || R->child;
    s32 ret;

    /* the model against the literal row */
    {
        SfImg mi = R->pre;
        s32 rm;

        sf_quiet = 1;
        sf_oob = 0;
        rm = choice_model(&mi, r, 0);
        sf_quiet = 0;
        if (sf_oob != 0 || rm != R->ret || g_callee != R->callee || sf_diff_img(&mi, &R->want) != 0) {
            fprintf(stderr, "Moji_cmd_97_choice_select: row %s: the model differs from the literal row (oob %u, ret %d/%d, callee %d/%d, at 0x%X)\n", name, sf_oob, rm, R->ret, g_callee,
                    R->callee, sf_diff_img(&mi, &R->want));
        }
        FT_CHECK(sf_oob == 0 && rm == R->ret && g_callee == R->callee && sf_diff_img(&mi, &R->want) == 0);
    }
    ret = exec_c(&R->pre, r, use_child, &sid);
    d = choice_diff(&R->want);
    if (d != 0) {
        choice_report(name, d);
    }
    FT_CHECK(d == 0);
    if (ret != R->ret || (use_child && sid != R->callee)) {
        fprintf(stderr, "Moji_cmd_97_choice_select: row %s: returned %d (want %d), callee %d (want %d)\n", name, ret, R->ret, sid, R->callee);
    }
    FT_CHECK(ret == R->ret);
    FT_CHECK(!use_child || sid == R->callee);
    /* collateral-store controls: one stray byte in the slot, one in the queue record area, three in the scratchpad */
    exec_c(&R->pre, r, use_child, &sid);
    ps1ram[r + 0x30u] ^= 0x01u;
    FT_CHECK(choice_diff(&R->want) == r + 0x30u + 1u);
    exec_c(&R->pre, r, use_child, &sid);
    ps1ram[A_QUEUE + 0x1Cu] ^= 0x01u;
    FT_CHECK(choice_diff(&R->want) == A_QUEUE + 0x1Cu + 1u);
    for (k = 0; k < 3; k++) {
        static const u32 SP_AT[3] = {0, 0x40, 0x1FFF};

        exec_c(&R->pre, r, use_child, &sid);
        g_scratch[SP_AT[k]] ^= 0x01u;
        FT_CHECK(choice_diff(&R->want) == PS1_RAM_SIZE + SP_AT[k] + 1u);
        ncalls_sp++;
    }
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (choice_mismatch(&R->pre, r, (int)fl, use_child, NULL)) {
            lit_detect[fl]++;
        }
    }
}

static void choice_literal_rows(void) {
    static Row R;
    static const u8 SC_PLAIN[] = {0xE9, 0x00, 0x05, 0x06, 0x07}; /* a script: type E9, [1] = 0, entries 5, 6, 7 */
    u32 r;
    u32 i;

    /* ---- the first choice_call (flag 0x1000000 clear): the cursor, flag 0x8000, cnt 5 then counted down to 4 ---- */
    choice_row_init(&R, 0, 0x0040800Fu, 0x0077, 0x00, 0x03, 0, (const u8[]){0xE9, 0x45}, 2);
    r = R.r;
    /* F' = (F | 0x1000000) & ~0x8000 = 0x0140000F; T = 0x45 has 0x40 (no 0x80): cursor := +0x79 = 0x31; top: | 0x10000000, & ~0x400000 = 0x1100000F */
    e32(&R, r + O_FLAGS, 0x1100000Fu);
    e16(&R, r + O_CNT, 4);
    e8(&R, r + O_B71, 0x31);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "first 0x40");
    choice_row_init(&R, 1, 0, 0, 0x00, 0x03, 0, (const u8[]){0xE9, 0xA5}, 2);
    r = R.r; /* T = 0xA5: 0x40 clear, 0x20 set, 0x80 set: flag 0x8000, cursor := +0x7A = 0x32; flags 0x01000000 | 0x8000, top | 0x10000000 */
    e32(&R, r + O_FLAGS, 0x11008000u);
    e16(&R, r + O_CNT, 4);
    e8(&R, r + O_B71, 0x32);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "first 0x20 flag");
    choice_row_init(&R, 2, 0, 0, 0x00, 0x03, 0, (const u8[]){0xE9, 0x10}, 2);
    r = R.r; /* T = 0x10: cursor := +0x7B = 0x33, no flag */
    e32(&R, r + O_FLAGS, 0x11000000u);
    e16(&R, r + O_CNT, 4);
    e8(&R, r + O_B71, 0x33);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "first 0x10");
    choice_row_init(&R, 3, 0, 0, 0x00, 0x03, 0, (const u8[]){0xE9, 0x8F}, 2);
    r = R.r; /* T = 0x8F: none of 0x40/0x20/0x10, 0x80 sets the flag, cursor := [1] & 0x3F = 0x0F */
    e32(&R, r + O_FLAGS, 0x11008000u);
    e16(&R, r + O_CNT, 4);
    e8(&R, r + O_B71, 0x0F);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "first low six bits");
    choice_row_init(&R, 4, 0, 0, 0x00, 0x03, 0, (const u8[]){0xE9, 0xF0}, 2);
    r = R.r; /* T = 0xF0: 0x40 first (+0x79) with the flag */
    e32(&R, r + O_FLAGS, 0x11008000u);
    e16(&R, r + O_CNT, 4);
    e8(&R, r + O_B71, 0x31);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "first 0xF0");
    choice_row_init(&R, 0, 0, 0, 0x00, 0x03, 0, (const u8[]){0xE9, 0x3F}, 2);
    r = R.r; /* T = 0x3F: 0x20 before 0x10, no 0x80: +0x7A, no flag */
    e32(&R, r + O_FLAGS, 0x11000000u);
    e16(&R, r + O_CNT, 4);
    e8(&R, r + O_B71, 0x32);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "first 0x3F");
    /* the script over the slot: the position is r + 3, so [1] is the low byte of the cnt halfword (+4), read AFTER the store of 5: T = 5 (none of the bits, cursor := 5),
     * where a read before the store would see 0xFF (0x40 and 0x80: +0x79 = 0x31 with the flag) */
    choice_row_init(&R, 0, 0, 0xFF, 0x00, 0x03, 0, NULL, 0);
    r = R.r;
    su32(&R, r + O_W6C, kp(r + 3));
    e32(&R, r + O_FLAGS, 0x11000000u);
    e16(&R, r + O_CNT, 4);
    e8(&R, r + O_B71, 0x05);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "first, script over the cnt");

    /* ---- the count down (gate set) ---- */
    choice_row_init(&R, 0, 0x01000000u, 3, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    e32(&R, r + O_FLAGS, 0x11000000u);
    e16(&R, r + O_CNT, 2);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "count 3 (a press is not looked at)");
    choice_row_init(&R, 0, 0x01000000u, 1, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    e32(&R, r + O_FLAGS, 0x11000000u);
    e16(&R, r + O_CNT, 0);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "count 1");
    choice_row_init(&R, 0, 0x01000000u, 0x7FFF, 0x01, 0x03, 0, SC_PLAIN, 5);
    r = R.r;
    e32(&R, r + O_FLAGS, 0x11000000u);
    e16(&R, r + O_CNT, 0x7FFE);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "count 0x7FFF");
    choice_row_init(&R, 0, 0x01000000u, 0xFFFF, 0x01, 0x03, 0, SC_PLAIN, 5);
    r = R.r; /* cnt = -1 is not above 0: goes on, no press: nothing but the top's stores */
    e32(&R, r + O_FLAGS, 0x11000000u);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "count -1, no press");
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0, SC_PLAIN, 5);
    r = R.r;
    e32(&R, r + O_FLAGS, 0x11000000u);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "count 0, no press");
    /* window flag 0x4000, cursor 1 != count 3 - 1, cross pressed, no triangle: returns at once */
    choice_row_init(&R, 0, 0x01004000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    e32(&R, r + O_FLAGS, 0x11004000u);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "flag 0x4000, cursor not last, cross: nothing");

    /* ---- the choice with the plain script (type E9, entries 5, 6, 7): cursor 1, cross, sound 0x82 ----
     * D_80098A58 = 0x10 | 0x40000 = 0x40010, & ~0xFF = 0x40000, | 0x40000000 | cursor; the byte target gets 0xED; cnt := 5; flags := (0x11000000 | 0x400000) & 0xEEFF97FF = 0x00400000;
     * N = [cursor + 2]; the next script Moji_script_table[N] = 0x80100000 + 0x100 N; the first queue record {byte 0, halfword@2 = code, word@4 = 1, word@8 = 0}, the write end + 0x14 */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00100600u));
    e32(&R, r + O_W6C, kp(0x00100600u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "choice cross, cursor 1");
    choice_row_init(&R, 1, 0x01000000u, 0, 0x02, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r; /* the last entry (cursor 2 = count - 1): N = [4] = 7; also flag 0x4000 does not stop it */
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040002u);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 7);
    e32(&R, r + O_W48, kp(0x00100700u));
    e32(&R, r + O_W6C, kp(0x00100700u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "choice cross, last entry");
    /* the same with flag 0x4000 and the cursor on the last entry: the early return does not apply */
    choice_row_init(&R, 1, 0x01004000u, 0, 0x02, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u); /* (0x11004000 | 0x400000) & 0xEEFF97FF: 0x4000 is cleared by the mask */
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040002u);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 7);
    e32(&R, r + O_W48, kp(0x00100700u));
    e32(&R, r + O_W6C, kp(0x00100700u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "choice, flag 0x4000, cursor last");
    /* the clear of the low byte of D_80098A58 keeps bits 8..15: pre 0x5A10 -> (0x5A10 | 0x40000) & ~0xFF = 0x45A00, | 0x40000000 | cursor 2 */
    choice_row_init(&R, 1, 0x01004000u, 0, 0x02, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, SF_FLAGS, 0x00005A10u);
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40045A02u);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 7);
    e32(&R, r + O_W48, kp(0x00100700u));
    e32(&R, r + O_W6C, kp(0x00100700u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "low byte clear keeps bits 8..15");
    /* triangle with flag 0x8000 (no cross): sound 0x83, cursor := count - 1 = 2; flags (0x11008000 | 0x400000) & mask = 0x00408000 (0x8000 is kept by the mask) */
    choice_row_init(&R, 2, 0x01008000u, 0, 0x00, 0x03, 0x1000, SC_PLAIN, 5);
    r = R.r;
    R.ret = 1;
    e8(&R, r + O_B71, 2);
    e32(&R, r + O_FLAGS, 0x00408000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040002u);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x83);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 7);
    e32(&R, r + O_W48, kp(0x00100700u));
    e32(&R, r + O_W6C, kp(0x00100700u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "choice triangle with flag 0x8000");
    /* triangle without the flag, no cross, no start: nothing */
    choice_row_init(&R, 2, 0x01000000u, 0, 0x00, 0x03, 0x1000, SC_PLAIN, 5);
    r = R.r;
    e32(&R, r + O_FLAGS, 0x11000000u);
    e32(&R, SF_FLAGS, 0x40010);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "triangle without the flag: nothing");
    /* start, state 4: sound 0x83, cursor := 2; the same with state 3: nothing; cross + start + state 4: 0x83; cross + start + state 3: 0x82 */
    for (i = 0; i < 4; i++) {
        static const u32 HBA[4] = {0x0008, 0x0008, 0x4008, 0x4008};
        static const u32 STATE[4] = {4, 3, 4, 3};

        choice_row_init(&R, 3, 0x01000000u, 0, 0x00, 0x03, HBA[i], SC_PLAIN, 5);
        r = R.r;
        su8(&R, A_GAME, STATE[i]);
        if (i == 1) {
            e32(&R, r + O_FLAGS, 0x11000000u);
            e32(&R, SF_FLAGS, 0x40010);
            e8(&R, r + O_SHADE, 0x80);
        } else {
            u32 snd = i == 3 ? 0x82 : 0x83, cur = i == 3 ? 0 : 2;

            R.ret = 1;
            e8(&R, r + O_B71, cur);
            e32(&R, r + O_FLAGS, 0x00400000u);
            e16(&R, r + O_CNT, 5);
            e32(&R, SF_FLAGS, 0x40040000u | cur);
            e8(&R, W74, 0xED);
            e8(&R, A_QUEUE, 0);
            e16(&R, A_QUEUE + 2, snd);
            e32(&R, A_QUEUE + 4, 1);
            e32(&R, A_QUEUE + 8, 0);
            e32(&R, A_8938, kp(A_QUEUE + 0x14));
            e16(&R, r + O_SC2, cur == 0 ? 5 : 7);
            e32(&R, r + O_W48, cur == 0 ? kp(0x00100500u) : kp(0x00100700u));
            e32(&R, r + O_W6C, cur == 0 ? kp(0x00100500u) : kp(0x00100700u));
            e8(&R, r + O_COLOR, 0);
            e8(&R, r + O_COLORSET, 0);
            e8(&R, r + O_B72, 0);
            e8(&R, r + O_SHADE, 0x80);
        }
        choice_row_run(&R, i == 0 ? "start, state 4" : i == 1 ? "start, state 3: nothing" : i == 2 ? "cross + start, state 4" : "cross + start, state 3");
    }

    /* ---- the type EA script: cursors 1..4 call the callees (stand-in runs), the others nothing ----
     * D_80098A58 = 0x40010 & ~0xFF = 0x40000, then the shade and return 0; flags 0x11000000 (the top's stores only); the sound 0x82 was played */
    for (i = 0; i < 7; i++) {
        static const u32 CUR[7] = {1, 2, 3, 4, 6, 0xFF, 0x7F};

        choice_row_init(&R, 0, 0x01000000u, 0, CUR[i], 0x08, 0x4000, (const u8[]){0xEA, 0x00, 0x05, 0x06, 0x07}, 5);
        r = R.r;
        R.callee = i < 4 ? (int)i + 1 : 0;
        e32(&R, r + O_FLAGS, 0x11000000u);
        e32(&R, SF_FLAGS, 0x40000);
        e8(&R, A_QUEUE, 0);
        e16(&R, A_QUEUE + 2, 0x82);
        e32(&R, A_QUEUE + 4, 1);
        e32(&R, A_QUEUE + 8, 0);
        e32(&R, A_8938, kp(A_QUEUE + 0x14));
        e8(&R, r + O_SHADE, 0x80);
        R.child = 1;
        choice_row_run(&R, i == 0 ? "EA cursor 1" : i == 1 ? "EA cursor 2" : i == 2 ? "EA cursor 3" : i == 3 ? "EA cursor 4" : i == 4 ? "EA cursor 6" : i == 5 ? "EA cursor -1" : "EA cursor 127");
    }
    /* EA with cursor 0 and 5 is a choice like the others (the type is not E8): D_80098A58 | 0x40000000 | cursor */
    for (i = 0; i < 2; i++) {
        u32 cur = i == 0 ? 0 : 5;

        choice_row_init(&R, 1, 0x01000000u, 0, cur, 0x08, 0x4000, (const u8[]){0xEA, 0x00, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A}, 8);
        r = R.r;
        R.ret = 1;
        R.child = 1;
        e32(&R, r + O_FLAGS, 0x00400000u);
        e16(&R, r + O_CNT, 5);
        e32(&R, SF_FLAGS, 0x40040000u | cur);
        e8(&R, W74, 0xED);
        e8(&R, A_QUEUE, 0);
        e16(&R, A_QUEUE + 2, 0x82);
        e32(&R, A_QUEUE + 4, 1);
        e32(&R, A_QUEUE + 8, 0);
        e32(&R, A_8938, kp(A_QUEUE + 0x14));
        e16(&R, r + O_SC2, 5 + cur);
        e32(&R, r + O_W48, kp(0x00100000u) + 0x100u * (5 + cur));
        e32(&R, r + O_W6C, kp(0x00100000u) + 0x100u * (5 + cur));
        e8(&R, r + O_COLOR, 0);
        e8(&R, r + O_COLORSET, 0);
        e8(&R, r + O_B72, 0);
        e8(&R, r + O_SHADE, 0x80);
        choice_row_run(&R, i == 0 ? "EA cursor 0" : "EA cursor 5");
    }

    /* ---- the type E8: the byte Moji_list_items[cursor signed] (0xC0 + cursor) ---- */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x02, 0x03, 0x4000, (const u8[]){0xE8, 0x00, 0x05, 0x06, 0x07}, 5);
    r = R.r;
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x400400C2u); /* 0x40000 | 0x40000000 | (0xC0 + 2) */
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 7);
    e32(&R, r + O_W48, kp(0x00100700u));
    e32(&R, r + O_W6C, kp(0x00100700u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "E8 cursor 2");
    /* cursor -2 (0xFE): the table byte 0xC0 - 2 = 0xBE, N = [-2 + 2] = [0] = 0xE8: entry 0x80100000 + 0x100 * 0xE8; 0xFE is not "the last entry" with count 0x03 */
    choice_row_init(&R, 0, 0x01000000u, 0, 0xFE, 0x03, 0x4000, (const u8[]){0xE8, 0x00, 0x05, 0x06, 0x07}, 5);
    r = R.r;
    R.ret = 1;
    R.child = 0;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x400400BEu);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 0xE8);
    e32(&R, r + O_W48, kp(0x0010E800u));
    e32(&R, r + O_W6C, kp(0x0010E800u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "E8 cursor -2");
    /* cursor 0x85 (-123): the E8 table byte at index -123 is 0xC0 - 123 = 0x45; other types OR the UNSIGNED byte 0x85 */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x85, 0x03, 0x4000, (const u8[]){0xE8, 0x00}, 2);
    r = R.r;
    R.ret = 1;
    su8(&R, P0 - 121, 0x03); /* N = [-123 + 2] */
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040045u);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 3);
    e32(&R, r + O_W48, kp(0x00100300u));
    e32(&R, r + O_W6C, kp(0x00100300u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "E8 cursor 0x85");
    choice_row_init(&R, 0, 0x01000000u, 0, 0x85, 0x03, 0x4000, (const u8[]){0xE9, 0x00}, 2);
    r = R.r;
    R.ret = 1;
    su8(&R, P0 - 121, 0x03);
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040085u); /* 0x40000 | 0x40000000 | 0x85, NOT sign-extended */
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 3);
    e32(&R, r + O_W48, kp(0x00100300u));
    e32(&R, r + O_W6C, kp(0x00100300u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "type E9 cursor 0x85");

    /* ---- the cursor memories (script [1] bits), next script FF, the target table +0x44 ---- */
    for (i = 0; i < 4; i++) {
        static const u8 B1[4] = {0x70, 0x40, 0x20, 0x10};

        choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, (const u8[]){0xE9, B1[i], 0x05, 0x06, 0x07}, 5);
        r = R.r;
        R.ret = 1;
        e32(&R, r + O_FLAGS, 0x00400000u);
        e16(&R, r + O_CNT, 5);
        e32(&R, SF_FLAGS, 0x40040001u);
        e8(&R, W74, 0xED);
        e8(&R, A_QUEUE, 0);
        e16(&R, A_QUEUE + 2, 0x82);
        e32(&R, A_QUEUE + 4, 1);
        e32(&R, A_QUEUE + 8, 0);
        e32(&R, A_8938, kp(A_QUEUE + 0x14));
        e16(&R, r + O_SC2, 6);
        e32(&R, r + O_W48, kp(0x00100600u));
        e32(&R, r + O_W6C, kp(0x00100600u));
        e8(&R, r + O_COLOR, 0);
        e8(&R, r + O_COLORSET, 0);
        e8(&R, r + O_B72, 0);
        e8(&R, r + O_SHADE, 0x80);
        if ((B1[i] & 0x40) != 0) {
            e8(&R, r + O_B79, 1);
            e8(&R, A_88F4, 0x22); /* Moji_list_saved_scroll := Moji_list_scroll */
        }
        if ((B1[i] & 0x20) != 0) {
            e8(&R, r + O_B7A, 1);
        }
        if ((B1[i] & 0x10) != 0) {
            e8(&R, r + O_B7B, 1);
        }
        choice_row_run(&R, i == 0 ? "memories 0x70" : i == 1 ? "memory 0x40" : i == 2 ? "memory 0x20" : "memory 0x10");
    }
    /* N = 0xFF: the position moves by count (signed) + 2 only; nothing else of the next-script branch */
    for (i = 0; i < 3; i++) {
        static const u32 CNTB[3] = {0x03, 0xFE, 0x80};
        static const s32 DELTA[3] = {5, 0, -126};

        choice_row_init(&R, 0, 0x01000000u, 0, 0x01, CNTB[i], 0x4000, (const u8[]){0xE9, 0x00, 0x05, 0xFF, 0x07}, 5);
        r = R.r;
        R.ret = 1;
        e32(&R, r + O_FLAGS, 0x00400000u);
        e16(&R, r + O_CNT, 5);
        e32(&R, SF_FLAGS, 0x40040001u);
        e8(&R, W74, 0xED);
        e8(&R, A_QUEUE, 0);
        e16(&R, A_QUEUE + 2, 0x82);
        e32(&R, A_QUEUE + 4, 1);
        e32(&R, A_QUEUE + 8, 0);
        e32(&R, A_8938, kp(A_QUEUE + 0x14));
        e32(&R, r + O_W6C, kp(P0 + (u32)DELTA[i]));
        e8(&R, r + O_SHADE, 0x80);
        choice_row_run(&R, i == 0 ? "next FF, count 3" : i == 1 ? "next FF, count -2" : "next FF, count -128");
    }
    /* the table +0x44 = TBL + 0x10: N = 6: the halfword at TBL + 0x10 + 12 = TBL + 0x1C is entry 14: 0x100 + 56 = 0x138; the next script = 0x80132000 + 0x10 + 0x138 */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, r + O_W44, kp(TBL + 0x10));
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, W74, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00132148u));
    e32(&R, r + O_W6C, kp(0x00132148u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "table +0x44");

    /* ---- the byte target over the slot and the globals: the store of 0xED comes before the loads that follow it ---- */
    /* over the script position's low byte: the position becomes 0x801301ED, where the script is {E9, 0, FF, FF, FF}: N = 0xFF, position := 0x801301ED + 3 + 2 */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, r + O_W74, kp(r + O_W6C));
    su8(&R, SCR + 0x1ED, 0xE9);
    su8(&R, SCR + 0x1EE, 0x00);
    su8(&R, SCR + 0x1EF, 0xFF);
    su8(&R, SCR + 0x1F0, 0xFF);
    su8(&R, SCR + 0x1F1, 0xFF);
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e32(&R, r + O_W6C, kp(SCR + 0x1ED + 5));
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "byte target over the position");
    /* over the cursor (+0x71 := 0xED = -19): N = [-19 + 2] = [-17] = 0xFF; D_80098A58 holds the OLD cursor 1 */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, r + O_W74, kp(r + O_B71));
    su8(&R, P0 - 17, 0xFF);
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, r + O_B71, 0xED);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e32(&R, r + O_W6C, kp(P0 + 5));
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "byte target over the cursor");
    /* over the flags' low byte: flags are loaded after the store: (0x110000ED | 0x400000) & 0xEEFF97FF = 0x004000ED */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, r + O_W74, kp(r + O_FLAGS));
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x004000EDu);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00100600u));
    e32(&R, r + O_W6C, kp(0x00100600u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "byte target over the flags");
    /* over D_80098A58's low byte: it was stored before (0x40040001), the target store follows: 0x400400ED */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, r + O_W74, kp(SF_FLAGS));
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x400400EDu);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00100600u));
    e32(&R, r + O_W6C, kp(0x00100600u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "byte target over D_80098A58");
    /* over Moji_list_scroll with the memory bit: the byte is stored first, then copied into Moji_list_saved_scroll */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, (const u8[]){0xE9, 0x40, 0x05, 0x06, 0x07}, 5);
    r = R.r;
    su32(&R, r + O_W74, kp(A_899C));
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, A_899C, 0xED);
    e8(&R, A_88F4, 0xED);
    e8(&R, r + O_B79, 1);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x82);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00100600u));
    e32(&R, r + O_W6C, kp(0x00100600u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "byte target over Moji_list_scroll");
    /* over the record's halfword: the sound was written first, then the target store changes its low byte: 0x82 -> 0xED */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, r + O_W74, kp(A_QUEUE + 2));
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, A_QUEUE, 0);
    e16(&R, A_QUEUE + 2, 0x00ED);
    e32(&R, A_QUEUE + 4, 1);
    e32(&R, A_QUEUE + 8, 0);
    e32(&R, A_8938, kp(A_QUEUE + 0x14));
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00100600u));
    e32(&R, r + O_W6C, kp(0x00100600u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "byte target over the sound record");

    /* ---- the sound queue: full (the write end is Effect_sprite_queue): nothing written; the write end over its own variable ---- */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, A_8938, kp(A_QEND));
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, W74, 0xED);
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00100600u));
    e32(&R, r + O_W6C, kp(0x00100600u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "queue full");
    /* the write end = &Sound_queue_tail: the first store (byte 0 := 0) turns the variable into 0x80098900; the write end is loaded again, so the record goes to 0x98900:
     * halfword@2 = 0x82, word@4 = 1, word@8 = 0, the variable := 0x80098914 */
    choice_row_init(&R, 0, 0x01000000u, 0, 0x01, 0x03, 0x4000, SC_PLAIN, 5);
    r = R.r;
    su32(&R, A_8938, kp(A_8938));
    R.ret = 1;
    e32(&R, r + O_FLAGS, 0x00400000u);
    e16(&R, r + O_CNT, 5);
    e32(&R, SF_FLAGS, 0x40040001u);
    e8(&R, W74, 0xED);
    e16(&R, 0x98902, 0x82);
    e32(&R, 0x98904, 1);
    e32(&R, 0x98908, 0);
    e32(&R, A_8938, kp(0x00098914u));
    e16(&R, r + O_SC2, 6);
    e32(&R, r + O_W48, kp(0x00100600u));
    e32(&R, r + O_W6C, kp(0x00100600u));
    e8(&R, r + O_COLOR, 0);
    e8(&R, r + O_COLORSET, 0);
    e8(&R, r + O_B72, 0);
    e8(&R, r + O_SHADE, 0x80);
    choice_row_run(&R, "write end over its own variable");
}

/* ---- the seeded sweep ---- */
static u32 choice_pick(const u32 *list, u32 n) {
    return list[sf_rng() % n];
}

static void choice_gen_case(SfImg *pre, u32 slot, u32 fam) {
    u32 r = SF_REC + slot * SF_RECLEN, i, x, F, P, cnt, b72, b71, hba, p0, p1, k;
    static const u32 P0S[5] = {0xE8, 0xEA, 0xEA, 0xE9, 0};

    sf_reset(pre);
    choice_add_windows(pre);
    sf_random(pre);
    x = sf_rng();
    F = sf_rng();
    if ((x & 3u) != 0) {
        F |= 0x1000000u;
    } else {
        F &= ~0x1000000u;
    }
    sf_st32(pre, r + O_FLAGS, F);
    x = sf_rng() % 8u;
    cnt = x < 4 ? 0u : x == 4 ? 1u + sf_rng() % 6u : x == 5 ? 0xFFFFu : x == 6 ? 0x7FFFu : (sf_rng() & 0xFFFFu);
    sf_st16(pre, r + O_CNT, cnt);
    P = P0 - 0x80u + sf_rng() % 0x100u;
    for (i = 0; i < SCR_LEN; i++) {
        x = sf_rng();
        sf_st8(pre, SCR + i, (x % 3u) == 0 ? 0xFFu : (u8)(x >> 8));
    }
    p0 = P0S[sf_rng() % 5u];
    if (p0 == 0) {
        p0 = sf_rng() & 0xFFu;
    }
    p1 = sf_rng() & 0xFFu;
    if ((sf_rng() & 3u) == 0) {
        p1 &= 0x8Fu; /* often none of 0x40/0x20/0x10 */
    }
    sf_st8(pre, P, p0);
    sf_st8(pre, P + 1, p1);
    sf_st32(pre, r + O_W6C, kp(P));
    b72 = sf_rng() % 10u < 7 ? sf_rng() % 7u : (sf_rng() & 0xFFu);
    x = sf_rng() % 10u;
    b71 = x < 4 ? sf_rng() % 7u : x < 6 ? (b72 - 1u) & 0xFFu : (sf_rng() & 0xFFu);
    sf_st8(pre, r + O_B71, b71);
    sf_st8(pre, r + O_B72, b72);
    x = sf_rng();
    hba = (x & 0xA7F7u) | ((x & 0x10000u) ? 0x4000u : 0) | ((x & 0x20000u) ? 0x1000u : 0) | ((x & 0x40000u) ? 8u : 0);
    sf_st16(pre, r + O_HBA, hba);
    sf_st8(pre, A_GAME, (sf_rng() & 1u) ? 4u : (sf_rng() & 0xFFu));
    sf_st32(pre, r + O_W44, (sf_rng() & 1u) ? 0u : kp(TBL + 2u * (sf_rng() % 0x100u)));
    sf_st32(pre, r + O_W74, kp(W74 + sf_rng() % 0x18u));
    k = sf_rng() % 25u;
    sf_st32(pre, A_8938, kp(A_QUEUE + 0x14u * k));
    switch (fam) {
    case 1: {
        static const u32 SLOTB[] = {0, 1, 2, 3, 4, 5, 0x44, 0x45, 0x46, 0x47, 0x48, 0x6C, 0x6D, 0x6E, 0x6F, 0x71, 0x72, 0x74, 0x75, 0x78, 0x79, 0x7A, 0x7B, 0xBA, 0xBB, 0xC2, 0x3C, 0x3E};
        static const u32 GLOB[] = {SF_FLAGS, SF_FLAGS + 1, SF_FLAGS + 3, A_88F4, A_899C, A_8938, A_8938 + 1, A_8938 + 3, A_GAME, A_QUEUE + 2, A_QUEUE + 4, A_QUEUE + 0x14 + 2};
        x = sf_rng() % 8u;
        sf_st32(pre, r + O_W74, kp(x == 0 ? r + O_W6C : x == 1 ? r + O_B71 : x < 4 ? r + choice_pick(SLOTB, sizeof(SLOTB) / 4) : x < 6 ? choice_pick(GLOB, sizeof(GLOB) / 4) : r + (sf_rng() % SF_RECLEN)));
        break;
    }
    case 2:
        x = sf_rng() % 4u;
        sf_st32(pre, r + O_W6C, kp(x == 3 ? r - 1u + sf_rng() % 7u : x == 0 ? r - 0x10u + sf_rng() % 0xD0u : SF_REC + (sf_rng() % 5u) * SF_RECLEN + sf_rng() % SF_RECLEN));
        break;
    case 3: {
        static const u32 WE[] = {A_8938, A_8938 - 2, A_8938 - 4, A_8938 - 8, A_8938 - 0x10, SF_FLAGS - 0x10, SF_FLAGS - 4, A_899C - 8, A_88F4 - 8};
        x = sf_rng() % 4u;
        sf_st32(pre, A_8938, kp(x == 0 ? ((sf_rng() & 1u) ? A_8938 : choice_pick(WE, sizeof(WE) / 4)) : x == 1 ? r + (sf_rng() % 0xB0u) : x == 2 ? r - 0x14u + (sf_rng() % 0x40u) : A_QUEUE + (sf_rng() % 0x1E0u)));
        break;
    }
    case 4:
        sf_st32(pre, r + O_W44, kp((sf_rng() & 1u) ? r + (sf_rng() % 0xB0u) : SF_FLAGS - 0x20u + (sf_rng() % 0x30u)));
        break;
    default:
        break;
    }
}

static u32 choice_sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        SfImg pre, f;
        u32 slot = sf_rng() % 5u, x = sf_rng() % 100u, fam, r, oob0, d;
        int callee0, use_child;
        s32 rm;

        fam = x < 55 ? 0u : x < 70 ? 1u : x < 82 ? 2u : x < 92 ? 3u : 4u;
        choice_gen_case(&pre, slot, fam);
        r = SF_REC + slot * SF_RECLEN;
        /* the faithful model decides whether the run is valid and whether a callee stub may be reached */
        f = pre;
        sf_quiet = 1;
        sf_oob = 0;
        g_cov = fl == 0;
        rm = choice_model(&f, r, 0);
        g_cov = 0;
        (void)rm;
        sf_quiet = 0;
        oob0 = sf_oob;
        callee0 = g_callee;
        if (fl == 0) {
            c_try[fam]++;
        }
        if (oob0 != 0) {
            if (fam == 0) {
                fprintf(stderr, "Moji_cmd_97_choice_select: a plain case left the windows (fixture error)\n");
                FT_CHECK(0);
            }
            continue;
        }
        if (fl == 0) {
            c_valid[fam]++;
        }
        use_child = callee0 != 0 || fam != 0 || sf_ld8(&pre, po(sf_ld32(&pre, r + O_W6C))) == 0xEAu;
        if (choice_mismatch(&pre, r, fl, use_child, &d)) {
            bad++;
            if (fl == 0) {
                char what[48];

                snprintf(what, sizeof(what), "sweep case %u (family %u, slot %u)", i, fam, slot);
                choice_report(what, d);
                FT_CHECK(0);
                return bad;
            }
        }
    }
    return bad;
}

void functest_Moji_cmd_97_choice_select(void) {
    u32 fl, bad, i;

    memset(lit_detect, 0, sizeof(lit_detect));
    {
        static Row R0;

        choice_base_image(&R0.pre);
        sf_to_ram(&R0.pre);
        sf_snapshot();
        pd_epoch(sf_shadow); /* ps1ram equals the shadow: the tracking for choice_diff() begins */
    }
    choice_literal_rows();
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "Moji_cmd_97_choice_select: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(choice_sweep(6000, 0) == 0);
    FT_CHECK(c_valid[0] > 2800 && c_valid[1] > 500 && c_valid[2] > 200 && c_valid[3] > 300 && c_valid[4] > 200);
    FT_CHECK(c_first > 800 && c_first_br[0] > 100 && c_first_br[1] > 100 && c_first_br[2] > 100 && c_first_br[3] > 100 && c_first_flag > 100);
    FT_CHECK(c_dec > 500 && c_early > 100 && c_nopress > 100 && c_cross > 300 && c_tri_flag > 50 && c_start4 > 100 && c_start_other > 50 && c_83 > 200 && c_82 > 200);
    FT_CHECK(c_ea[0] > 20 && c_ea[1] > 20 && c_ea[2] > 20 && c_ea[3] > 20 && c_ea[6] > 20 && c_e8 > 100 && c_other > 100);
    FT_CHECK(c_m40 > 100 && c_m20 > 100 && c_m10 > 100 && c_ff > 100 && c_tbl0 > 100 && c_tbl44 > 100 && c_qfull > 20);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        sf_quiet = 1;
        bad = choice_sweep(500, (int)fl);
        if (bad == 0) {
            bad = choice_sweep(4000, (int)fl); /* the flaws only a few cases show (a byte store on the position, the write end, the script byte) */
        }
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Moji_cmd_97_choice_select: flaw %u not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    (void)i;
    fprintf(stderr,
            "Moji_cmd_97_choice_select: sweep valid/tried: plain %u/%u, byte target %u/%u, position %u/%u, write end %u/%u, table %u/%u; %u stand-in runs; first %u dec %u early %u "
            "83 %u 82 %u EA %u/%u/%u/%u/%u/%u/%u E8 %u other %u FF %u tbl0 %u tbl44 %u qfull %u\n",
            c_valid[0], c_try[0], c_valid[1], c_try[1], c_valid[2], c_try[2], c_valid[3], c_try[3], c_valid[4], c_try[4], c_forks, c_first, c_dec, c_early, c_83, c_82, c_ea[0],
            c_ea[1], c_ea[2], c_ea[3], c_ea[4], c_ea[5], c_ea[6], c_e8, c_other, c_ff, c_tbl0, c_tbl44, c_qfull);
    pd_end();
}
