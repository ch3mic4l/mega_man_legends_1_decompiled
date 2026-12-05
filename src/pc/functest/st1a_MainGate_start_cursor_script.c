/* DATA-OK: synthetic stage-object records (seeded bytes) and a seeded script-table slot, no game data. */
/* Behaviour test of the D16 split-macro site of m7-stgapply23 r1: st1a MainGate_start_cursor_script (src/ovl/st1a/text_8010C530.c), whose cast word
 * store over f04..f07 became PS1_SET_BYTE_QUAD_WORD (include/ps1ops.h, ps1-split R1). The real helper (__real_, past the st1a double
 * of wraps.c) runs on a seeded record with a seeded word in St1a_start_cursor_scripts[index]: state (+0x0A) and f08 must be 0, f09 0xFF, f04..f07
 * the word's four bytes in little-endian order, and every other byte unchanged. Negative control: the half-width model (only f04/f05
 * written, the halfword store) must disagree with the result, as must the big-endian byte order. */
#include "functest.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void __real_st1a__MainGate_start_cursor_script(void *unused, StgRec *cursor, s32 index);
extern u32 St1a_start_cursor_scripts[];

#define REC 0x1c0000u
#define RSIZE 0x40u

static void case_cursor(unsigned s) {
    static const u32 words[4] = {0x7012A3B4u, 0x00000001u, 0xFEDCBA98u, 0x00123456u}; /* seeded script words */
    s32 index = (s32)(1 + s * 5); /* the callers' script indexes run 1..0x10 */
    u32 word = words[s & 3];
    u32 saved = St1a_start_cursor_scripts[index];
    u8 before[RSIZE], half[4], be[4];
    unsigned i;
    for (i = 0; i < RSIZE; i++) {
        ps1ram[REC + i] = (u8)(0x5A + s * 23 + i * 13);
    }
    memcpy(before, ps1ram + REC, RSIZE);
    St1a_start_cursor_scripts[index] = word;
    __real_st1a__MainGate_start_cursor_script(NULL, (StgRec *)(ps1ram + REC), index);
    St1a_start_cursor_scripts[index] = saved;
    /* PS1-layout: f04..f07, then f08, f09 and state (+0x0A) */
    FT_CHECK(ps1ram[REC + 0x04] == (u8)word && ps1ram[REC + 0x05] == (u8)(word >> 8));
    FT_CHECK(ps1ram[REC + 0x06] == (u8)(word >> 16) && ps1ram[REC + 0x07] == (u8)(word >> 24));
    FT_CHECK(ps1ram[REC + 0x08] == 0 && ps1ram[REC + 0x09] == 0xFF && ps1ram[REC + 0x0A] == 0);
    for (i = 0; i < RSIZE; i++) {
        if (i < 0x04 || i > 0x0A) {
            FT_CHECK(ps1ram[REC + i] == before[i]);
        }
    }
    /* negative controls: a halfword store (f04/f05 only) and the big-endian lane order */
    half[0] = (u8)word;
    half[1] = (u8)(word >> 8);
    half[2] = before[0x06];
    half[3] = before[0x07];
    be[0] = (u8)(word >> 24);
    be[1] = (u8)(word >> 16);
    be[2] = (u8)(word >> 8);
    be[3] = (u8)word;
    FT_CHECK(memcmp(half, ps1ram + REC + 0x04, 4) != 0);
    FT_CHECK(memcmp(be, ps1ram + REC + 0x04, 4) != 0);
}

void functest_st1a_MainGate_start_cursor_script(void) {
    u8 saved[RSIZE];
    unsigned s;
    memcpy(saved, ps1ram + REC, sizeof saved);
    for (s = 0; s < 4; s++) {
        case_cursor(s);
    }
    memcpy(ps1ram + REC, saved, sizeof saved);
}
