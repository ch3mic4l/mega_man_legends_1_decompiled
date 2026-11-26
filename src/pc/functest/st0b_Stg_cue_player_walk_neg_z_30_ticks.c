/* DATA-OK: synthetic fixtures. Family 1010 (124 B, MATCHING, two copies: st0b Stg_cue_player_walk_neg_z_30_ticks, st0c Stg_cue_player_walk_neg_z_30_ticks; the
 * st0b body changed in m7-stgunblock5 r1's formlint repair: the local step s8 -> s32, the (s8)/(u8) casts on the f0D
 * and f0E increments dropped, a NEEDED comment on the f0E reread (the st0c copy's form)). The model is written
 * from the st0b asm with the record's asm offsets (PS1-layout), never from the C:
 *   switch lb +0x0D: 0: sb 0xD at +0x448, sb 0 at +0x0E, sb lbu +0x0D + 1 at +0x0D. 1: sb lbu +0x0E + 1 at +0x0E; sw
 *   lw +0x430 + 0xFFFB0000 at +0x430; lb +0x0E (reloaded) == 0x1E: sb 0 at +0x0C and +0x0D. Any other value: nothing.
 * No calls. The cases cover f0D 0, 1, 2, -1, -0x7F, -0x80, 0x7F, 0x41 and f0E values either side of 0x1E (and 0x9D, whose increment is 0x1E only as u8). */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0b__Stg_cue_player_walk_neg_z_30_ticks(StgRec *);
void st0c__Stg_cue_player_walk_neg_z_30_ticks(StgRec *);

#define PW_REC 0x150000u
#define PW_LEN 0x460u

static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r32(const u8 *p) { u32 x; memcpy(&x, p, 4); return x; }

static void model(u8 *r) {
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    switch ((s8)r[0x0D]) { /* PS1-layout */
    case 0:
        r[0x448] = 0xD; /* PS1-layout */
        r[0x0E] = 0; /* PS1-layout */
        r[0x0D] = (u8)(r[0x0D] + 1); /* PS1-layout */
        break;
    case 1:
        r[0x0E] = (u8)(r[0x0E] + 1); /* PS1-layout */
        w32(r + 0x430, r32(r + 0x430) + 0xFFFB0000u); /* PS1-layout */
        if ((s8)r[0x0E] == 0x1E) { r[0x0C] = 0; r[0x0D] = 0; } /* PS1-layout */
        break;
    }
}

static void run(void (*fn)(StgRec *)) {
    static const u8 f0ds[] = {0, 1, 2, 0xFF, 0x81, 0x80, 0x7F, 0x41};
    static const u8 f0es[] = {0x1D, 0x1C, 0x1E, 0x9D, 0xFF, 0, 0x7F, 0x1D};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 64; c++) {
        unsigned j;
        u8 *r = ps1ram + PW_REC;
        for (j = 0; j < PW_LEN; j++) r[j] = (u8)(j * 67 + c * 23 + 11);
        /* PS1-layout: the bytes +0x0D and +0x0E */
        r[0x0D] = f0ds[c % 8];
        r[0x0E] = f0es[(c / 8) % 8];
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want + PW_REC);
        fn((StgRec *)(ps1ram + PW_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st0b_Stg_cue_player_walk_neg_z_30_ticks(void) {
    run(st0b__Stg_cue_player_walk_neg_z_30_ticks);
    run(st0c__Stg_cue_player_walk_neg_z_30_ticks);
}
