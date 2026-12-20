/* DATA-OK: synthetic fixtures. Family 898 (212 B, MATCHING, two copies: st13 Stg_spark_emitter_init, st1a Stg_spark_emitter_init; the st1a
 * body changed in m7-stgunblock5 r1's formlint repair: the locals y, z and x u16 -> u32, the st13 copy's form). The model
 * is written from the st13 asm with the record's asm offsets (PS1-layout), never from the C:
 *   x, y, z = lhu +0x1E, +0x22, +0x26; sb 1 at +0x08, 0 at +0x09..+0x0D, 0x18 at +0x0E; sh x at +0x14 and +0x90, y at
 *   +0x16 and +0x92, z at +0x18 and +0x94; the words +0x1C..+0x28 to +0x34..+0x40; the 8 bytes +0x14..+0x1B to
 *   +0x2C..+0x33 (after the stores above); sw ratan2(lh Player_work_pos - lh +0x14, lh D_800B51C8 - lh +0x18) at +0xCC.
 * ratan2 is the build's own (as in Backdrop_draw_layers), called by the model with the asm's arguments. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "playerpos.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_spark_emitter_init(StgRec *);
void st1a__Stg_spark_emitter_init(StgRec *);
s32 ratan2(s32 y, s32 x);

#define SE_REC 0x150000u
#define SE_LEN 0x110u

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }

static void model(u8 *r) {
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    u32 x = r16(r + 0x1E), y = r16(r + 0x22), z = r16(r + 0x26);
    unsigned j;
    r[0x08] = 1;
    for (j = 0x09; j <= 0x0D; j++) r[j] = 0;
    r[0x0E] = 0x18;
    w16(r + 0x14, x);
    w16(r + 0x90, x);
    w16(r + 0x16, y);
    w16(r + 0x92, y);
    w16(r + 0x18, z);
    w16(r + 0x94, z);
    memmove(r + 0x34, r + 0x1C, 16);
    memmove(r + 0x2C, r + 0x14, 8);
    w32(r + 0xCC, (u32)ratan2(Player_work_pos[0] - (s16)r16(r + 0x14), D_800B51C8[0] - (s16)r16(r + 0x18)));
}

static void run(void (*fn)(StgRec *)) {
    static const s16 px[] = {0, 0x100, -0x100, 0x7FFF, -0x8000, 0x1234, -0x4321, 5};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    s16 kx = Player_work_pos[0], kz = D_800B51C8[0];
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 128; c++) {
        unsigned j;
        u8 *r = ps1ram + SE_REC;
        for (j = 0; j < SE_LEN; j++) r[j] = (u8)(j * 67 + c * 23 + 11);
        if (c % 4 == 0) {
            /* PS1-layout: equal halfwords +0x1E/+0x26 and the player at the record (dx = dz = 0) */
            w16(r + 0x1E, 0);
            w16(r + 0x26, 0);
        }
        Player_work_pos[0] = (s16)(px[c % 8] + (s16)(c * 0x91));
        D_800B51C8[0] = (s16)(px[(c / 8) % 8] - (s16)(c * 0x35));
        if (c % 4 == 0) Player_work_pos[0] = D_800B51C8[0] = 0;
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want + SE_REC);
        fn((StgRec *)(ps1ram + SE_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    Player_work_pos[0] = kx;
    D_800B51C8[0] = kz;
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st13_Stg_spark_emitter_init(void) {
    run(st13__Stg_spark_emitter_init);
    run(st1a__Stg_spark_emitter_init);
}
