/* DATA-OK: synthetic actor positions and pool records, no game data.
 * Assembly oracle: two players, three pools of 16/4/32 records, signed coordinate
 * differences rounded down in half units, unsigned squared distance, strict
 * > 0x10000000 cutoff, and independent per-player words at record +0x80/+0x84.
 * Even a zero flag is visited: the assembly ORs the byte with 1 before testing it. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void Actor_pools_update_distances(void);
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u32 seed = 0x3606C;
static const u32 bases[] = {0x9F108,0xC3580,0x9CF88};
static const unsigned counts[] = {16,4,32}, strides[] = {0x3C0,0x5A4,0x10C};
static u32 rng(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static void put16(u32 off, s16 value) { memcpy(ps1ram + off, &value, 2); }
static s32 get16(u32 off) { s16 value; memcpy(&value, ps1ram + off, 2); return value; }
static s32 half_floor(s32 value) { return value >= 0 ? value / 2 : -((-value + 1) / 2); }
static void one(int boundary) {
    unsigned p, pool, record;
    memset(ps1ram, 0xA5, PS1_RAM_SIZE);
    for (p = 0; p < 2; ++p) {
        s16 x = (s16)rng(), z = (s16)rng();
        if (boundary >= 0) { x = boundary == 3 ? 1 : -16384; z = 0; }
        put16(0xB51B0 + p * 0x5F4 + 0x14, x);
        put16(0xB51B0 + p * 0x5F4 + 0x18, z);
    }
    for (pool = 0; pool < 3; ++pool) for (record = 0; record < counts[pool]; ++record) {
        u32 off = bases[pool] + record * strides[pool];
        s16 x = (s16)rng(), z = (s16)rng();
        ps1ram[off] = (u8[]){0,1,2,0xFE,0xFF}[record % 5];
        if (boundary >= 0 && record == 0) { x = boundary == 3 ? 0 : 16382 + boundary * 2; z = 0; }
        put16(off + 0x14, x); put16(off + 0x18, z);
    }
    memcpy(expected, ps1ram, PS1_RAM_SIZE);
    for (p = 0; p < 2; ++p) for (pool = 0; pool < 3; ++pool) for (record = 0; record < counts[pool]; ++record) {
        u32 off = bases[pool] + record * strides[pool], out;
        s32 dx = half_floor(get16(off + 0x14) - get16(0xB51B0 + p * 0x5F4 + 0x14));
        s32 dz = half_floor(get16(off + 0x18) - get16(0xB51B0 + p * 0x5F4 + 0x18));
        uint64_t distance = (int64_t)dx * dx + (int64_t)dz * dz;
        out = distance > 268435456 ? 0xFFFFFFFFu : (u32)(distance * 4);
        memcpy(expected + off + 0x80 + p * 4, &out, 4);
        if (boundary >= 0 && record == 0) {
            static const u32 literal[] = {0x3FFE0004,0x40000000,0xFFFFFFFF,4};
            FT_CHECK(out == literal[boundary]);
        }
    }
    Actor_pools_update_distances();
    for (pool = 0; pool < 3; ++pool) for (record = 0; record < counts[pool]; ++record) {
        u32 off = bases[pool] + record * strides[pool];
        FT_CHECK(memcmp(ps1ram + off + 0x80, expected + off + 0x80, 8) == 0);
    }
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
}
void functest_Actor_pools_update_distances(void) {
    unsigned i;
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (i = 0; i < 4; ++i) one((int)i);
    for (i = 0; i < 200; ++i) one(-1);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
