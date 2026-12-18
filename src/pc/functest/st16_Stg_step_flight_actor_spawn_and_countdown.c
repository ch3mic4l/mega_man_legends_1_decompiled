/* DATA-OK: synthetic bytes only. PS1-layout record and effect images.
 * m7-d16classe1 r1 (from m7-d16sweep8 r1): st16 Stg_step_flight_actor_spawn_and_countdown (MATCHING), the flight actor's countdown at +0xC: in states 3,
 * 4, 5 and 6 the halfword over the byte pair f0C/f0D is decremented through STG_SET_BYTE_PAIR_HALF(f0C, f0D, STG_GET_BYTE_PAIR_HALF(f0C, f0D) - 1)
 * (the E class, the 11-10 computed-pair and read macros) and then tested as a signed halfword.
 * ASM, on the record r (r+N the byte offset N): states 3, 4, 5: lhu r+0xC, addiu -1, sh r+0xC; a non-zero result changes
 * nothing else (the test drives these paths only: the zero paths call the overlay's own StgFx_spawn_attached). State 6: the halfword
 * r+0x16 -= 2, r+0x14 += 0x18, r+0x58 -= 0x10, Actor_move_by_heading(r, 0x900, -0xFA, 0), then the same decrement; when it gives 0:
 * byte +8 of the two effects whose PS1 addresses are in St16_flight_actor_plus_x_fx / St16_flight_actor_minus_x_fx := 2, r+0x14/+0x16/+0x18 := -0x12AC, -0x76C,
 * 0x118, state (r+0xA) += 1.
 * The callee goes through the recording hook ft_hook_Actor_move_by_heading, which checks its arguments and that the decrement has
 * not happened yet. Each case compares the record (bytes +0..+0x5F) and both effect images (bytes +0..+0x47) with a model.
 * Negative controls (each counted, each must be hit): models that decrement only the low byte (no borrow from f0D), write
 * only the high byte, or spill into +0xE must each differ from the C's image. Saved and put back: the windows and both words. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st16__Stg_step_flight_actor_spawn_and_countdown(StgRec *);
extern u32 St16_flight_actor_plus_x_fx;
extern u32 St16_flight_actor_minus_x_fx;

#define CD_REC 0x140000u
#define CD_FX0 0x140100u
#define CD_FX1 0x140200u
#define CD_RWIN 0x60u
#define CD_FWIN 0x48u

static unsigned cd_moves;
static u8 cd_pre_move[CD_RWIN];

static u16 cd_rd16(const u8 *p, unsigned o) { return (u16)((u32)p[o] | (u32)p[o + 1] << 8); }
static void cd_wr16(u8 *p, unsigned o, u16 v) { p[o] = (u8)v; p[o + 1] = (u8)(v >> 8); }

static void cd_move(u8 *rec, s32 a, s32 b, s32 c) {
    cd_moves++;
    FT_CHECK(rec == ps1ram + CD_REC);
    FT_CHECK(a == 0x900 && b == -0xFA && c == 0);
    /* the position and f58 stores are made, the countdown is not yet decremented */
    FT_CHECK(memcmp(rec, cd_pre_move, CD_RWIN) == 0);
}

void functest_st16_Stg_step_flight_actor_spawn_and_countdown(void) {
    static const u16 counts[] = {0, 1, 2, 0x00FF, 0x0100, 0x0101, 0x7FFF, 0x8000, 0x8001, 0xFF00, 0xFFFF, 0x0046, 0x1200};
    static const u8 states[] = {3, 4, 5, 6};
    u8 save_rec[CD_RWIN], save_fx0[CD_FWIN], save_fx1[CD_FWIN], want[CD_RWIN], want0[CD_FWIN], want1[CD_FWIN], alt[CD_RWIN];
    u32 save_w0 = St16_flight_actor_plus_x_fx, save_w1 = St16_flight_actor_minus_x_fx;
    FtMove *old_move = ft_hook_Actor_move_by_heading;
    u8 *r = ps1ram + CD_REC, *fx0 = ps1ram + CD_FX0, *fx1 = ps1ram + CD_FX1;
    unsigned a, s, i, seed = 0, noborrow = 0, hionly = 0, spill = 0, zeros = 0, runs = 0;

    memcpy(save_rec, r, CD_RWIN); memcpy(save_fx0, fx0, CD_FWIN); memcpy(save_fx1, fx1, CD_FWIN);
    ft_hook_Actor_move_by_heading = cd_move;
    for (s = 0; s < sizeof states; s++)
    for (a = 0; a < sizeof counts / sizeof counts[0]; a++) {
        u16 pre = counts[a], post = (u16)(pre - 1);
        if (states[s] != 6 && post == 0) {
            continue; /* states 3-5 reach StgFx_spawn_attached at 0: not driven here */
        }
        seed++;
        for (i = 0; i < CD_RWIN; i++) {
            r[i] = (u8)(i * 37 + seed * 11 + 3);
        }
        for (i = 0; i < CD_FWIN; i++) {
            fx0[i] = (u8)(i * 29 + seed * 13 + 1);
            fx1[i] = (u8)(i * 23 + seed * 5 + 7);
        }
        r[0xA] = states[s]; /* PS1-layout: state */
        cd_wr16(r, 0xC, pre);
        St16_flight_actor_plus_x_fx = PS1_KSEG0_BASE + CD_FX0;
        St16_flight_actor_minus_x_fx = PS1_KSEG0_BASE + CD_FX1;
        /* the model */
        memcpy(want, r, CD_RWIN); memcpy(want0, fx0, CD_FWIN); memcpy(want1, fx1, CD_FWIN);
        if (states[s] == 6) {
            cd_wr16(want, 0x16, (u16)(cd_rd16(want, 0x16) - 2));
            cd_wr16(want, 0x14, (u16)(cd_rd16(want, 0x14) + 0x18));
            cd_wr16(want, 0x58, (u16)(cd_rd16(want, 0x58) - 0x10));
            memcpy(cd_pre_move, want, CD_RWIN);
        }
        cd_wr16(want, 0xC, post);
        if (states[s] == 6 && post == 0) {
            want0[8] = 2;
            want1[8] = 2;
            cd_wr16(want, 0x14, (u16)-0x12AC);
            cd_wr16(want, 0x16, (u16)-0x76C);
            cd_wr16(want, 0x18, 0x118);
            want[0xA]++;
            zeros++;
        }
        cd_moves = 0;
        st16__Stg_step_flight_actor_spawn_and_countdown((StgRec *)r);
        runs++;
        FT_CHECK(cd_moves == (states[s] == 6 ? 1u : 0u));
        FT_CHECK(memcmp(r, want, CD_RWIN) == 0);
        FT_CHECK(memcmp(fx0, want0, CD_FWIN) == 0);
        FT_CHECK(memcmp(fx1, want1, CD_FWIN) == 0);
        /* negative controls on the pair */
        memcpy(alt, want, CD_RWIN);
        alt[0xC] = (u8)(pre - 1);
        alt[0xD] = (u8)(pre >> 8); /* the low byte only: no borrow */
        if (memcmp(alt, want, CD_RWIN) != 0) {
            FT_CHECK(memcmp(r, alt, CD_RWIN) != 0);
            noborrow++;
        }
        memcpy(alt, want, CD_RWIN);
        alt[0xC] = (u8)pre; /* the high byte only */
        if (memcmp(alt, want, CD_RWIN) != 0) {
            FT_CHECK(memcmp(r, alt, CD_RWIN) != 0);
            hionly++;
        }
        memcpy(alt, want, CD_RWIN);
        alt[0xE] ^= 0xFF; /* a store past the pair */
        FT_CHECK(memcmp(r, alt, CD_RWIN) != 0);
        spill++;
    }
    FT_CHECK(runs > 0 && zeros > 0 && noborrow > 0 && hionly > 0 && spill > 0);
    ft_hook_Actor_move_by_heading = old_move;
    St16_flight_actor_plus_x_fx = save_w0; St16_flight_actor_minus_x_fx = save_w1;
    memcpy(r, save_rec, CD_RWIN); memcpy(fx0, save_fx0, CD_FWIN); memcpy(fx1, save_fx1, CD_FWIN);
}
