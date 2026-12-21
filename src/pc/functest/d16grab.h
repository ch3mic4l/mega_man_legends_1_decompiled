/* DATA-OK: synthetic bytes only. PS1-layout player and record images.
 * m7-d16sweep4 r1: the player-grab step that 16 stage handlers share. ASM: in the step `case DG_CASE` of the
 * record's byte +9, call Actor_end_check(Player_work); when it returns non-zero, store byte 3 to player +8, byte 0
 * to +9 and one zero word to +0xC (f0C, f0D, f0E, f0F: STG_SET_BYTE_QUAD), then step +9 on; when it returns 0,
 * store nothing. The test drives both branches with the callee through the generic hook (FTG_42238) and checks
 * the player's bytes +0..+0x1F one by one: the four macro fields cleared, nothing beside them touched. Its own
 * negative controls: the check refuses a clear of f0C/f0D only (the store the PC side would make if the macro
 * wrote two fields) and a clear that spills into +0x10.
 * Player byte +0x448 (f448): four of the handlers (st03 Stg_tile_script_event_run, st05 St05_step_scene_670, st13 Stg_tile_script_event_run, st1b
 * Stg_tile_script_event_run) also store 0x30 there on a grab; their files define DG_F448 0x30. Each case seeds f448 with a value
 * other than 0x30, and the test checks the grab's store (DG_F448) or that the byte is kept (no DG_F448, or no grab).
 * The fixture saves and puts back Player_work +0..+0x1F, f448 and the record: later functests share the same RAM
 * (src/pc/functest/d16grab_restore.c runs every user of this header and checks those bytes are put back).
 * A file defines DG_SYM (the overlay symbol), DG_ENTRY, DG_CASE (the step value), DG_F448 when the grab stores f448,
 * DG_STEP when the step byte is not +9 (m7-d16sweep6 r1: st05 St05_hold_player_when_free grabs on every call and steps +0xC),
 * and includes this header. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void DG_SYM(StgRec *);

#ifndef DG_STEP
#define DG_STEP 9u /* the record byte the handler switches on and steps after a grab */
#endif

#define DG_REC 0x140000u  /* the record: a free area of ps1ram, saved and put back */
#define DG_PL 0xB51B0u    /* Player_work (docs/key-facts.md) */
#define DG_WIN 0x20u
#define DG_RECWIN 0x10u
#define DG_F448_OFF 0x448u /* PL_WORK f448 (include/plwork.h) */

static unsigned dg_calls;
static s32 dg_ret;

static long long dg_hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_42238);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + DG_PL && b == 0 && c == 0);
    dg_calls++;
    return dg_ret;
}

/* the player's bytes after a grab: +8 = 3, +9 = 0, +0xC..+0xF = 0, every other byte as before */
static int dg_pl_ok(const u8 *now, const u8 *before) {
    unsigned i;
    for (i = 0; i < DG_WIN; i++) {
        u8 want = before[i];
        if (i == 8) {
            want = 3;
        } else if (i == 9 || (i >= 0xC && i <= 0xF)) {
            want = 0;
        }
        if (now[i] != want) {
            return 0;
        }
    }
    return 1;
}

void DG_ENTRY(void) {
    u8 savepl[DG_WIN], saverec[DG_RECWIN], before[DG_WIN], recb[DG_RECWIN], img[DG_WIN];
    FtGenHook *old = ft_gen_hook;
    unsigned seed, i, grab;
    u8 savef448, f448b;

    /* negative controls of the check */
    for (i = 0; i < DG_WIN; i++) {
        before[i] = (u8)(0x11 * i + 0x5B) | 1;
    }
    memcpy(img, before, DG_WIN);
    img[8] = 3; img[9] = 0; img[0xC] = 0; img[0xD] = 0;
    FT_CHECK(!dg_pl_ok(img, before));   /* f0E and f0F left: refused */
    img[0xE] = 0; img[0xF] = 0;
    FT_CHECK(dg_pl_ok(img, before));
    img[0x10] = 0;
    FT_CHECK(!dg_pl_ok(img, before));   /* a spill past f0F: refused */

    memcpy(savepl, ps1ram + DG_PL, DG_WIN);
    memcpy(saverec, ps1ram + DG_REC, DG_RECWIN);
    savef448 = ps1ram[DG_PL + DG_F448_OFF];
    ft_gen_hook = dg_hook;
    for (seed = 0; seed < 64; seed++) {
        for (grab = 0; grab < 2; grab++) {
            for (i = 0; i < DG_WIN; i++) {
                before[i] = (u8)(i * 37 + seed * 11 + 1);
            }
            for (i = 0xC; i <= 0xF; i++) {
                before[i] |= 0x80;   /* the four fields start non-zero */
            }
            memcpy(ps1ram + DG_PL, before, DG_WIN);
            f448b = (u8)(0x80 | (seed * 13 + grab)); /* never 0x30: a missing grab store shows */
            ps1ram[DG_PL + DG_F448_OFF] = f448b;
            for (i = 0; i < DG_RECWIN; i++) {
                ps1ram[DG_REC + i] = (u8)(i * 29 + seed);
            }
            ps1ram[DG_REC + DG_STEP] = DG_CASE;
            memcpy(recb, ps1ram + DG_REC, DG_RECWIN);
            dg_calls = 0;
            dg_ret = grab ? (s32)(seed * 0x01010101u + 1) : 0;
            DG_SYM((StgRec *)(ps1ram + DG_REC));
            FT_CHECK(dg_calls == 1);
            if (grab) {
                FT_CHECK(dg_pl_ok(ps1ram + DG_PL, before));
                FT_CHECK(ps1ram[DG_REC + DG_STEP] == DG_CASE + 1);
#ifdef DG_F448
                FT_CHECK(ps1ram[DG_PL + DG_F448_OFF] == DG_F448);
#else
                FT_CHECK(ps1ram[DG_PL + DG_F448_OFF] == f448b);
#endif
            } else {
                FT_CHECK(ps1ram[DG_PL + DG_F448_OFF] == f448b);
                FT_CHECK(memcmp(ps1ram + DG_PL, before, DG_WIN) == 0);
                FT_CHECK(memcmp(ps1ram + DG_REC, recb, DG_RECWIN) == 0);
            }
        }
    }
    ft_gen_hook = old;
    memcpy(ps1ram + DG_PL, savepl, DG_WIN);
    ps1ram[DG_PL + DG_F448_OFF] = savef448;
    memcpy(ps1ram + DG_REC, saverec, DG_RECWIN);
}
