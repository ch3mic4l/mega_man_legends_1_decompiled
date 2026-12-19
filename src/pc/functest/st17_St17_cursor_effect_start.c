/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and table addresses read off the asm; the table bytes are made-up indices and offsets. */
/* Equivalence test of the FUNCTIONAL `St17_cursor_effect_start` of the st17 overlay (src/ovl/st17/text_80109334.c; the C symbol of the PC build is st17__St17_cursor_effect_start). The expectation comes from the original
 * asm, read instruction by instruction: Actor_anim_select_yaw_pose(rec, 9, 0); halfword +0x4E2 = 0x96; halfword +0x44 = 0x280; halfword +0x4E4 = 0; halfword +0x46 = 1; Sound_key_off_voice(0x11), Sound_key_off_voice(0x13)
 * (SsUtKeyOffV, recorded by the sound stub). Then four rounds i = 0..3 with j = 2 * i: a copy of the 8-byte vector rec[0x180 + 8 * St17_cursor_effect_picks[j]], its vy lowered by the byte D_8011BCC9[j], handed to
 * Stg_particle_emitter_spawn_warmed(&vec, 0x80, 1, 0x10, -8) (five arguments: the sixth, the flag, is whatever the stack holds, so the test does not look at bit 0x20 of byte +6 of the record it returns); the returned
 * pool record's PS1 address goes into the word at rec + 0x504 + 4 * i. At the end byte +9 = 3 and byte +0xA = 0. Stg_particle_emitter_spawn_warmed is C (the real one runs): the pool allocator Pool_take_small_effect is steered
 * through ft_hook_debris to four fake records, whose byte +0xB starts at 0x20 so the 16 calls of Stg_particle_emitter_step never reach the value 8 (nothing else runs in that routine). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "snd.h"

#include <stdint.h>
#include <string.h>

void st17__St17_cursor_effect_start(StgRec *r);

#define REC 0x00140000u
#define POOL 0x00150000u /* four fake pool records, POOL + 0x80 * k */
#define POOLSZ 0x80u
#define T8 0x0011BCC8u /* St17_cursor_effect_picks: vector index bytes */
#define T9 0x0011BCC9u /* D_8011BCC9: vy offsets, same stride 2 */
#define RECLEN 0x580u

static u32 n_22a8, n_pool;
static intptr_t a_22a8;
static s32 b_22a8, c_22a8;

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8) {
        a_22a8 = (intptr_t)a;
        b_22a8 = (s32)b;
        c_22a8 = (s32)c;
        n_22a8++;
    }
    return 0;
}

static long long pool(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == FTG_31618 && n_pool < 4) {
        u8 *p = ps1ram + POOL + POOLSZ * n_pool++;

        return (long long)(intptr_t)p;
    }
    return 0;
}

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static u16 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
void functest_st17_St17_cursor_effect_start(void) {
    /* four table sets: plain, a repeated index, offsets that push vy below zero (the halfword wraps), and the st17 table (indices 1, 4, 8, 14: the last is the end of the 15 vectors) */
    static const u8 IDX[4][8] = {{0, 0, 1, 0, 2, 0, 3, 0}, {5, 0, 5, 0, 5, 0, 5, 0}, {10, 0, 9, 0, 0, 0, 7, 0}, {1, 0, 4, 0, 8, 0, 14, 0}};
    static const u8 SUB[4][8] = {{0, 0x10, 0, 0x20, 0, 0x30, 0, 0x40}, {0, 1, 0, 2, 0, 3, 0, 4}, {0, 0xFF, 0, 0xF0, 0, 0x80, 0, 0x7F}, {0, 0x08, 0, 0x18, 0, 0x28, 0, 0x38}};
    static const s16 VY[4] = {0x100, 0x0001, 0x0040, 0x0200};
    static u8 keep_rec[RECLEN], keep_pool[4 * POOLSZ], keep_t[16];
    u32 set, i, k;

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_pool, ps1ram + POOL, sizeof(keep_pool));
    memcpy(keep_t, ps1ram + T8, sizeof(keep_t));
    ft_gen_hook = gen;
    ft_hook_debris = pool;
    for (set = 0; set < 4; set++) {
        u16 vec[15][4];

        memset(ps1ram + REC, 0xA5, RECLEN);
        for (i = 0; i < 15; i++) {
            vec[i][0] = (u16)(0x1000 + 0x111 * i);
            vec[i][1] = (u16)(VY[set] + i);
            vec[i][2] = (u16)(0x3000 + 0x77 * i);
            vec[i][3] = (u16)(0x5A00 + i);
            memcpy(ps1ram + REC + 0x180 + 8 * i, vec[i], 8);
        }
        memset(ps1ram + T8, 0xEE, 16);
        /* St17_cursor_effect_picks[j] is the index and D_8011BCC9[j] the offset: even and odd bytes of one run */
        for (k = 0; k < 8; k++) {
            ps1ram[T8 + k] = k & 1 ? SUB[set][k] : IDX[set][k];
        }
        for (k = 0; k < 4; k++) {
            memset(ps1ram + POOL + POOLSZ * k, 0xCD, POOLSZ);
            ps1ram[POOL + POOLSZ * k + 0xB] = 0x20;
        }
        pc_snd_reset();
        n_22a8 = n_pool = 0;
        st17__St17_cursor_effect_start((StgRec *)(ps1ram + REC));

        FT_CHECK(n_22a8 == 1 && a_22a8 == (intptr_t)(ps1ram + REC) && b_22a8 == 9 && c_22a8 == 0);
        FT_CHECK(pc_snd_record(PC_SND_SsUtKeyOffV)->calls == 2 && pc_snd_record(PC_SND_SsUtKeyOffV)->arg[0] == 0x13);
        FT_CHECK(n_pool == 4);
        FT_CHECK(rd16(REC + 0x4E2) == 0x96 && rd16(REC + 0x44) == 0x280 && rd16(REC + 0x4E4) == 0 && rd16(REC + 0x46) == 1);
        FT_CHECK(ps1ram[REC + 9] == 3 && ps1ram[REC + 0xA] == 0);
        for (i = 0; i < 4; i++) {
            const u8 *p = ps1ram + POOL + POOLSZ * i;
            u8 vi = ps1ram[T8 + 2 * i];
            u16 want_vy = (u16)(vec[vi][1] - ps1ram[T9 + 2 * i]);

            /* PS1-layout: the fake pool record p is read at the offsets Stg_particle_emitter_spawn_warmed writes (0..0x2C) */
            FT_CHECK(rd32(REC + 0x504 + 4 * i) == PS1_KSEG0_BASE + POOL + POOLSZ * i);
            FT_CHECK(p[0] == 1 && p[2] == 0 && p[3] == 0 && p[0xC] == 0 && p[0xE] == 0x80 && p[0xF] == 1);
            FT_CHECK(rd16(POOL + POOLSZ * i + 0x1C) == vec[vi][0]);
            FT_CHECK(rd16(POOL + POOLSZ * i + 0x1E) == want_vy);
            FT_CHECK(rd16(POOL + POOLSZ * i + 0x20) == vec[vi][2]);
            FT_CHECK(rd16(POOL + POOLSZ * i + 0x26) == 0x10);
            FT_CHECK(rd32(POOL + POOLSZ * i + 0x28) == 0xFFFFFFF8u);
            FT_CHECK(p[0xB] == 0x30); /* 0x20 plus one increment per Stg_particle_emitter_step call */
            /* the bytes Stg_particle_emitter_spawn_warmed does not write stay as they were (byte +6 is the flag-dependent one) */
            FT_CHECK(p[1] == 0xCD && p[4] == 0xCD && p[5] == 0xCD && p[7] == 0xCD && p[0xA] == 0xCD && p[0xD] == 0xCD);
            FT_CHECK(p[0x10] == 0xCD && p[0x1B] == 0xCD && p[0x22] == 0xCD && p[0x25] == 0xCD && p[0x2C] == 0xCD && p[POOLSZ - 1] == 0xCD);
        }
        /* nothing else of the record changed: the vectors, the bytes around the written halfwords and words, the end of the window */
        for (i = 0; i < 15; i++) {
            FT_CHECK(memcmp(ps1ram + REC + 0x180 + 8 * i, vec[i], 8) == 0);
        }
        FT_CHECK(ps1ram[REC + 8] == 0xA5 && ps1ram[REC + 0xB] == 0xA5 && ps1ram[REC + 0x43] == 0xA5 && ps1ram[REC + 0x48] == 0xA5);
        FT_CHECK(ps1ram[REC + 0x1F8] == 0xA5 && ps1ram[REC + 0x4E1] == 0xA5 && ps1ram[REC + 0x4E6] == 0xA5 && ps1ram[REC + 0x503] == 0xA5 && ps1ram[REC + 0x514] == 0xA5);
        FT_CHECK(ps1ram[REC + RECLEN - 1] == 0xA5);
    }
    ft_hook_debris = NULL;
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + POOL, keep_pool, sizeof(keep_pool));
    memcpy(ps1ram + T8, keep_t, sizeof(keep_t));
}
