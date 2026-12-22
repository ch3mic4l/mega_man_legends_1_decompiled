/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_spawn_radial_effect_38(center_xz, heading, radial_speed, variant)` of the st1e overlay (src/ovl/st1e/ending_scene.c; the C symbol of the PC build is
 * st1e__Stg_spawn_radial_effect_38). The asm:
 *   p = Pool_take_class60_actor(); p == NULL: return NULL; otherwise v = byte p+0; byte +2 = 0x38, +3 = variant, +0 = v | 1; word +0xCC = center_xz[0]; z = center_xz[1];
 *   halfwords +0xDC = 0, +0xDE = heading, +0xE0 = radial_speed; word +0xD4 = z; return p.
 * Pool_take_class60_actor is a recording double (wraps.c ft_hook_Pool_take_class60_actor) returning a ps1ram record or NULL. center_xz points into ps1ram, sometimes inside the new record, so the
 * order of its two reads against the stores shows (at +0xC8 the second read sees the new +0xCC, at +0xD8 it sees the old +0xDC).
 * Expectations: `model()` replays the asm on a copy of ps1ram; the image, the call count and the returned pointer must equal the C's. Model-only controls (each must differ from
 * the asm on at least three cases): bit 0 not set, +2 = 0x39, +3 = 0, z read after the +0xDC store, z read before the +0xCC store, heading and speed swapped, +0xDC left
 * alone, +0xCC from center_xz[1], the record returned when the pool is full. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
StgRec *st1e__Stg_spawn_radial_effect_38(s32 *center_xz, s16 heading, s16 radial_speed, s8 variant);

#define REC 0x001F0000u
#define SRC 0x001F0400u
#define NFLAW 10
#define NCASE 3000

static int calls;
static int rec_null;

static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 x = (u16)v;

    memcpy(p, &x, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static u8 *alloc(void) {
    calls++;
    return rec_null ? NULL : ps1ram + REC;
}

/* the asm on the image `ram`, flaw 0 = the asm; returns the ps1ram offset of the result or -1 */
static long model(u8 *ram, u32 src, u32 heading, u32 speed, u32 variant, int flaw) {
    u32 v, z = 0;

    if (rec_null)
        return flaw == 9 ? (long)REC : -1;
    v = ram[REC];
    ram[REC + 2] = flaw == 2 ? 0x39 : 0x38;
    ram[REC + 3] = flaw == 3 ? 0 : (u8)variant;
    ram[REC] = (u8)(flaw == 1 ? v : v | 1);
    if (flaw == 5)
        z = rd32(ram + src + 4);
    wr32(ram + REC + 0xCC, rd32(ram + src + (flaw == 8 ? 4 : 0)));
    if (flaw != 4 && flaw != 5)
        z = rd32(ram + src + 4);
    if (flaw != 7)
        wr16(ram + REC + 0xDC, 0);
    if (flaw == 4)
        z = rd32(ram + src + 4);
    wr16(ram + REC + 0xDE, flaw == 6 ? speed : heading);
    wr16(ram + REC + 0xE0, flaw == 6 ? heading : speed);
    wr32(ram + REC + 0xD4, z);
    return (long)REC;
}

void functest_st1e_Stg_spawn_radial_effect_38(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u32 s = 0x101930u;
    int diff[NFLAW] = {0};
    int c, f, k, paths[4] = {0};

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < NCASE; c++) {
        static const u32 srcs[] = {SRC, SRC, SRC + 0x10, REC + 0xC8, REC + 0xD8, REC + 0xD0, REC + 0xDC};
        u32 src, heading, speed, variant;
        long mret, fret;
        StgRec *got;

        for (k = 0; k < 0xF0; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[REC + (u32)k] = (u8)(s >> 16) & 0xFE; /* bit 0 of +0 clear, so a skipped set shows */
        }
        for (k = 0; k < 0x20; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[SRC + (u32)k] = (u8)(s >> 16);
        }
        s = s * 1664525u + 1013904223u;
        src = srcs[(s >> 8) % (sizeof srcs / sizeof srcs[0])];
        rec_null = ((s >> 20) & 7) == 0;
        variant = (s >> 24) | 1; /* never zero, so +3 = 0 shows */
        s = s * 1664525u + 1013904223u;
        heading = s >> 16;
        speed = s & 0xFFFF;

        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        mret = model(exp, src, heading, speed, variant, 0);
        for (f = 1; f < NFLAW; f++) {
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            fret = model(fl, src, heading, speed, variant, f);
            if (fret != mret || memcmp(fl, exp, PS1_RAM_SIZE) != 0)
                diff[f]++;
        }
        paths[rec_null ? 0 : src == REC + 0xC8 ? 1 : src == REC + 0xD8 ? 2 : 3]++;

        calls = 0;
        ft_hook_Pool_take_class60_actor = alloc;
        got = st1e__Stg_spawn_radial_effect_38((s32 *)(ps1ram + src), (s16)heading, (s16)speed, (s8)variant);
        ft_hook_Pool_take_class60_actor = NULL;
        FT_CHECK(calls == 1);
        FT_CHECK((got == NULL ? -1L : (long)((u8 *)got - ps1ram)) == mret);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f < NFLAW; f++)
        FT_CHECK(diff[f] >= 3);
    for (k = 0; k < 4; k++)
        FT_CHECK(paths[k] >= 100);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
