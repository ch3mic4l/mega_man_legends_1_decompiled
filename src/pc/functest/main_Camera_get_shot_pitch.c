/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and values chosen by hand. */
/* Equivalence test of the FUNCTIONAL `Camera_get_shot_pitch` (src/main/game_80037534.c): the camera's "word if active" read. The expectation is the asm
 * (Camera_get_shot_pitch.s): `lbu Camera_shot_pitch_enabled`; zero returns 0 (v0 = 0 in the delay slot), any other byte returns `lw D_800A396C`. The byte is read unsigned, so 0x80..0xFF
 * count as set (a signed `> 0` test would not); the word comes back whole, negative values included. Nothing is written.
 * wraps.c wraps the function behind the generic hook (FTG_39B80), so the test calls `__real_Camera_get_shot_pitch`. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 __real_Camera_get_shot_pitch(void);

#define FLAG 0x000A3960u /* Camera_shot_pitch_enabled (byte) */
#define WORD 0x000A396Cu /* D_800A396C (word) */

static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}

/* the asm, by hand */
static s32 model(void) {
    return ps1ram[FLAG] != 0 ? (s32)rd32(WORD) : 0;
}

static void run_case(u8 flag, u32 word) {
    u8 before[0x10], after[0x10];
    s32 want, got;

    ps1ram[FLAG] = flag;
    ps1ram[FLAG + 1] = 0x5A; /* neighbours: only byte +0 counts */
    ps1ram[FLAG - 1] = 0xA5;
    wr32(WORD, word);
    want = model();
    memcpy(before, ps1ram + FLAG, sizeof before);
    got = __real_Camera_get_shot_pitch();
    memcpy(after, ps1ram + FLAG, sizeof after);
    if (want != got) {
        printf("  Camera_get_shot_pitch flag %02X word %08X: want %08X got %08X\n", flag, word, (u32)want, (u32)got);
    }
    FT_CHECK(want == got);
    FT_CHECK(memcmp(before, after, sizeof before) == 0);
}

void functest_main_Camera_get_shot_pitch(void) {
    /* off: the word is not returned, even when it is set */
    run_case(0x00, 0x12345678u);
    run_case(0x00, 0xFFFFFFFFu);
    /* on: the word, positive, zero and negative */
    run_case(0x01, 0x12345678u);
    run_case(0x01, 0);
    run_case(0x7F, 0x00000400u);
    /* bytes with bit 7 set count (lbu, a nonzero test) */
    run_case(0x80, 0xFFFFF000u);
    run_case(0xFF, 1u << 31);
    /* literal checks of the model */
    ps1ram[FLAG] = 0x80;
    wr32(WORD, 0xDEADBEEFu);
    FT_CHECK((u32)__real_Camera_get_shot_pitch() == 0xDEADBEEFu);
    ps1ram[FLAG] = 0;
    FT_CHECK(__real_Camera_get_shot_pitch() == 0);
    printf("Camera_get_shot_pitch: done\n");
}
