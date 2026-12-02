/* DATA-OK: synthetic fixtures. Family 937 (176 B, MATCHING, two copies: st06 Stg_follow_slot0_jitter_step, st0b Stg_follow_slot0_jitter_step; both
 * bodies changed in m7-stgunblock5 r1's formlint repair: the local v u16 -> u32, the (s8) cast on the f0C store dropped,
 * a NEEDED comment on the f0C reread). The model is written from the st0b asm with the record's asm offsets (PS1-layout),
 * never from the C:
 *   s = lw Scene_slot_actors; the 8 bytes s+0x14..+0x1B to +0x14..+0x1B (unaligned); the words s+0x1C..+0x28 to +0x1C..+0x28;
 *   sb lbu +0x0C ^ 1 at +0x0C; the 8 bytes +0x14..+0x1B to +0xAC..+0xB3; sh lhu +0xAC + 8 (lbu +0x0C & 1) or - 8 at +0xAC.
 * No calls. Cases also put the source record at the record itself (s == r). */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st06__Stg_follow_slot0_jitter_step(StgRec *);
void st0b__Stg_follow_slot0_jitter_step(StgRec *);

#define JS_REC 0x150000u
#define JS_SRC 0x151000u
#define JS_LEN 0xC0u
#define JS_SLOT 0x000C4C6Cu /* Scene_slot_actors[0] */

static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r32(const u8 *p) { u32 x; memcpy(&x, p, 4); return x; }
static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }

static void model(u8 *ram) {
    u8 *r = ram + JS_REC;
    u8 *s = ram + (r32(ram + JS_SLOT) - PS1_KSEG0_BASE);
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    memmove(r + 0x14, s + 0x14, 8); /* PS1-layout */
    memmove(r + 0x1C, s + 0x1C, 16); /* PS1-layout */
    r[0x0C] = (u8)(r[0x0C] ^ 1); /* PS1-layout */
    memmove(r + 0xAC, r + 0x14, 8); /* PS1-layout */
    w16(r + 0xAC, (r[0x0C] & 1) ? r16(r + 0xAC) + 8 : r16(r + 0xAC) - 8); /* PS1-layout */
}

static void run(void (*fn)(StgRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 64; c++) {
        unsigned j;
        for (j = 0; j < JS_LEN; j++) {
            ps1ram[JS_REC + j] = (u8)(j * 67 + c * 23 + 11);
            ps1ram[JS_SRC + j] = (u8)(j * 41 + c * 7 + 3);
        }
        if (c % 8 == 1) w16(ps1ram + JS_SRC + 0x14 /* PS1-layout */, 0xFFFCu); /* +8 wraps */
        if (c % 8 == 2) w16(ps1ram + JS_SRC + 0x14 /* PS1-layout */, 0x0004u); /* -8 wraps */
        w32(ps1ram + JS_SLOT, PS1_KSEG0_BASE + (c % 16 == 15 ? JS_REC : JS_SRC));
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want);
        fn((StgRec *)(ps1ram + JS_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st0b_Stg_follow_slot0_jitter_step(void) {
    run(st06__Stg_follow_slot0_jitter_step);
    run(st0b__Stg_follow_slot0_jitter_step);
}
