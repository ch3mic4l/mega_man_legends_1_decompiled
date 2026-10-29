/* DATA-OK: test fixtures, not game data. The hex literals are scene numbers, record offsets and animation ids derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80114E60(rec)` of the st19 overlay (src/ovl/st19/text_801141F4.c; the C symbol of the PC build is st19__func_80114E60): a switch on the word
 * D_800C4C58 (the scene number). The asm, per scene, in order (A(n) = func_800322A8(rec, n, 0); E(i) = func_80114FC4(rec, rec + 0x4E0, i), which sets the s16 +8 and +2 of the sub-record to -1,
 * +4, +0, +0xA, +6 to 0 and the words +0xC and +0x10 to D_80119E68[i]):
 *   0xBA: A(2), E(4);  0xEB: E(5);  0x104: A(3), E(6);  0x17C: E(7);  0x1F4: A(4);  0x168 and 0x214: E(8);  0x258: A(5);  any other scene: nothing.
 * The sub-record address is rec + 0x4E0 (the asm loads it once, in the first block, into s1).
 *
 * Expectations. `model()` replays that on the synthetic image: the sub-record writes by hand (E) and the real func_800322A8 (A: its effects on a zeroed record are the animation id byte +0xAC
 * and the cached addresses; they are not re-derived here, the test checks that the C makes the same calls with the same arguments in the same state); the whole of ps1ram and the
 * scratchpad must equal the C's afterwards. Model-only controls (each must differ from the asm model on at least three cases): the animation id of 0xBA, 0x104, 0x1F4, 0x258 each off by
 * one, the index of 0xBA, 0xEB, 0x104, 0x17C, 0x168 each off by one, 0x214 left out, 0x1F4 and 0x258 and 0xEB and 0x17C each with an extra call, an unlisted scene with a call. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__func_80114E60(u8 *arg0);
void func_800322A8(u8 *rec, s32 anim_id, s32 entry_idx);

#define REC 0x001F0000u   /* the record arg0 */
#define SCENE 0x000C4C58u /* D_800C4C58 */
#define TAB 0x00119E68u   /* D_80119E68 */
#define ATAB 0x001F1000u  /* the animation table the record's word +0x90 points at: 8 words, each the address of a blank animation */
#define ANIM 0x001F1100u  /* the blank animations: 8 of 0x20 bytes */
#define SETS 0x001F1200u  /* the frame-set table the word +0xA0 points at: 8 words, each the address of a frame list */
#define FRL 0x001F1300u   /* the frame lists: 8 of 0x20 bytes, 4 words each (frame addresses) */
#define FRM 0x001F1500u   /* the frames: 4 blocks of 0x80 bytes */
#define VECT 0x001F1800u  /* the vector table the word +0x9C points at: 0x80 bytes */
#define NFLAW 15
#define NCASE 120

typedef struct {
    int anim; /* A(anim) or -1 */
    int idx;  /* E(idx) or -1 */
} Step;

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

/* the asm (flaw 0) or a flawed variant for the scene `sc`: the calls A then E, in order */
static Step steps(u32 sc, int flaw) {
    Step st = {-1, -1};

    switch (sc) {
    case 0xBA:
        st.anim = flaw == 1 ? 3 : 2;
        st.idx = flaw == 5 ? 5 : 4;
        break;
    case 0xEB:
        st.idx = flaw == 6 ? 4 : 5;
        if (flaw == 12) {
            st.anim = 2;
        }
        break;
    case 0x104:
        st.anim = flaw == 2 ? 2 : 3;
        st.idx = flaw == 7 ? 7 : 6;
        break;
    case 0x17C:
        st.idx = flaw == 8 ? 6 : 7;
        if (flaw == 13) {
            st.anim = 3;
        }
        break;
    case 0x1F4:
        st.anim = flaw == 3 ? 5 : 4;
        if (flaw == 10) {
            st.idx = 8;
        }
        break;
    case 0x168:
        st.idx = flaw == 9 ? 7 : 8;
        break;
    case 0x214:
        st.idx = flaw == 14 ? -1 : 8;
        break;
    case 0x258:
        st.anim = flaw == 4 ? 4 : 5;
        if (flaw == 11) {
            st.idx = 8;
        }
        break;
    default:
        if (flaw == 15) {
            st.idx = 5;
        }
        break;
    }
    return st;
}

/* run the steps on the image `ram` (in place) */
static void model(u8 *ram, u32 sc, int flaw) {
    Step st = steps(sc, flaw);

    if (st.anim >= 0) {
        func_800322A8(ram + REC, st.anim, 0);
    }
    if (st.idx >= 0) {
        u8 *e = ram + REC + 0x4E0;
        u32 v = rd32(ram + TAB + 4 * (u32)st.idx);

        /* PS1-layout: test-side byte view of the sub-record at REC + 0x4E0 */
        wr16(e + 8, 0xFFFF);
        wr16(e + 2, 0xFFFF);
        wr16(e + 4, 0);
        wr16(e + 0, 0);
        wr16(e + 0xA, 0);
        wr16(e + 6, 0);
        wr32(e + 0xC, v);
        wr32(e + 0x10, v);
    }
}

void functest_st19_func_80114E60(void) {
    static const u32 scenes[] = {0xBA, 0xEB, 0x104, 0x17C, 0x1F4, 0x168, 0x214, 0x258, 0x100, 0, 0xB9, 0xBB, 0x259, 0xFFFFFFFFu};
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE], fl_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x114E60u;
    int diff[NFLAW + 1] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        u32 sc = scenes[(u32)c % 14u];
        int k;

        memset(ps1ram + REC, 0, 0x600); /* a blank record: the animation steps then read and write inside ps1ram only */
        for (k = 0; k < 8; k++) {       /* the index table: distinct words */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + TAB + 4 * (u32)k, s | 0x01000000u);
        }
        for (k = 0; k < 0x14; k += 4) { /* noise over the sub-record, to see every store */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + 0x4E0 + k, s);
        }
        wr32(ps1ram + REC + 0x90, PS1_KSEG0_BASE + ATAB);
        for (k = 0; k < 8; k++) {
            wr32(ps1ram + ATAB + 4 * (u32)k, PS1_KSEG0_BASE + ANIM + 0x20u * (u32)k);
        }
        wr32(ps1ram + REC + 0xA0, PS1_KSEG0_BASE + SETS);
        wr32(ps1ram + REC + 0x9C, PS1_KSEG0_BASE + VECT);
        for (k = 0; k < 8; k++) {
            int j;

            wr32(ps1ram + SETS + 4 * (u32)k, PS1_KSEG0_BASE + FRL + 0x20u * (u32)k);
            for (j = 0; j < 4; j++) {
                wr32(ps1ram + FRL + 0x20u * (u32)k + 4 * (u32)j, PS1_KSEG0_BASE + FRM + 0x80u * (u32)j);
            }
        }
        for (k = 0; k < 0x80 / 4; k++) {
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + FRM + 4 * (u32)k, s);
            wr32(ps1ram + FRM + 0x80 + 4 * (u32)k, s ^ 0x5A5A5A5Au);
            wr32(ps1ram + VECT + 4 * (u32)k, s >> 3);
        }
        wr32(ps1ram + SCENE, sc);
        memcpy(fl, ps1ram, PS1_RAM_SIZE);
        memcpy(fl_scr, g_scratch, PS1_SCRATCH_SIZE);

        {
            model(ps1ram, sc, 0); /* ps1ram is the live image: the model runs on it, then it is restored */
            memcpy(exp, ps1ram, PS1_RAM_SIZE);
            memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);
            for (f = 1; f <= NFLAW; f++) {
                memcpy(ps1ram, fl, PS1_RAM_SIZE);
                memcpy(g_scratch, fl_scr, PS1_SCRATCH_SIZE);
                model(ps1ram, sc, f);
                if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                    diff[f]++;
                }
            }
            memcpy(ps1ram, fl, PS1_RAM_SIZE);
            memcpy(g_scratch, fl_scr, PS1_SCRATCH_SIZE);
        }

        st19__func_80114E60(ps1ram + REC);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
