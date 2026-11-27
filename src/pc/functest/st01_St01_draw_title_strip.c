/* DATA-OK: invented packets, ordering tables and colours. Assembly oracle:
 * st01 0x80100A70, 248 B. It advances the scratch cursor by 40, writes the
 * packet, then preserves the two tag high bytes while linking at DB +0x78. */
#include "functest.h"
#include "runtime.h"
#include "gamedb.h"
#include "ovl/stgrec.h"
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

void st01__St01_draw_title_strip(StgRec *, s32, s32, u32);
extern u32 D_80098934[1];
STATIC_ASSERT(offsetof(GameDB, ot[2]) == 0x78, strip_ot_entry_offset);
#define PACKET 0x1c0000u
#define BUFFER 0x1c1000u
static u8 *expected;
static void half(unsigned offset, u32 value) {
    u16 v = value;
    memcpy(expected + offset, &v, 2);
}
static void word(unsigned offset, u32 value) {
    memcpy(expected + offset, &value, 4);
}
static u32 load(unsigned offset) {
    u32 value;
    memcpy(&value, expected + offset, 4);
    return value;
}
static void one(s32 row, s32 depth, u32 colour, unsigned variant) {
    u8 scratch[PS1_SCRATCH_SIZE];
    u32 packet = PACKET + (variant & 1) * 0x100;
    u32 buffer = BUFFER + (variant & 1) * sizeof(GameDB);
    u32 cursor = PS1_KSEG0_BASE | packet;
    unsigned i;
    for (i = PACKET; i < BUFFER + 2 * sizeof(GameDB); i++)
        ps1ram[i] = (u8)(i * 37 + variant);
    memset(g_scratch, 0x91 ^ variant, PS1_SCRATCH_SIZE);
    D_80098934[0] = PS1_KSEG0_BASE | buffer;
    memcpy(g_scratch + 0x70, &cursor, 4);
    memcpy(expected, ps1ram, PS1_RAM_SIZE);
    memcpy(scratch, g_scratch, sizeof(scratch));
    if (depth >= 0 && depth < 0x400) {
        u32 ot = buffer + 0x78;
        cursor += 40;
        memcpy(scratch + 0x70, &cursor, 4);
        word(packet, 0x09000000u);
        word(packet + 4, colour | 0x2c000000u);
        half(packet + 0x0e, 0x7c00);
        half(packet + 0x16, (0x15 + ((u32)depth >> 8)) | 0x20);
        expected[packet + 0x24] = expected[packet + 0x14] = 0xff;
        expected[packet + 0x1c] = expected[packet + 0x0c] = 0;
        expected[packet + 0x15] = expected[packet + 0x0d] = depth;
        expected[packet + 0x25] = expected[packet + 0x1d] = depth;
        half(packet + 0x18, 0x20); half(packet + 8, 0x20);
        half(packet + 0x20, 0x11f); half(packet + 0x10, 0x11f);
        half(packet + 0x22, (u32)row + 1); half(packet + 0x1a, (u32)row + 1);
        half(packet + 0x12, row); half(packet + 0x0a, row);
        word(packet, (load(packet) & ~(u32)PSX_TAG_ADDR_MASK) | (load(ot) & 0x00ffffffu));
        word(ot, (load(ot) & ~(u32)PSX_TAG_ADDR_MASK) | packet);
    }
    st01__St01_draw_title_strip(NULL, row, depth, colour);
    FT_CHECK(!memcmp(ps1ram, expected, PS1_RAM_SIZE));
    FT_CHECK(!memcmp(g_scratch, scratch, sizeof(scratch)));
}
void functest_st01_St01_draw_title_strip(void) {
    static const s32 rows[] = {INT_MIN, -65537, -32769, -1, 0, 1, 32767, 65535, INT_MAX-1, INT_MAX};
    static const s32 depths[] = {INT_MIN, -1, 0, 0xff, 0x100, 0x2ff, 0x3ff, 0x400, INT_MAX};
    static const u32 colours[] = {0, 1, 0x00ffffff, 0xffffffff, 0x12345678, ((1u<<31)|0xff0081u), 0x01020408, ~(u32)PSX_TAG_ADDR_MASK};
    u8 *saved = malloc(PS1_RAM_SIZE);
    u8 scratch[PS1_SCRATCH_SIZE];
    unsigned i, r, d, c, variant;
    expected = malloc(PS1_RAM_SIZE);
    FT_CHECK(saved && expected);
    if (!saved || !expected) { free(saved); free(expected); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(scratch, g_scratch, sizeof(scratch));
    for (i = 0; i < 2048; i++)
        one(rows[i % 10], i % 1024, i * 0x01010101u, i);
    for (r = 0; r < 10; r++) for (d = 0; d < 9; d++)
        for (c = 0; c < 8; c++) for (variant = 0; variant < 2; variant++)
            one(rows[r], depths[d], colours[c], variant);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, scratch, sizeof(scratch));
    free(expected); free(saved); expected = NULL;
}
