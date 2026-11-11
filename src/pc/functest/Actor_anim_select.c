/* Actor_anim_select: the matching MIPS reads a table word, adds entry_idx<<3,
 * stores +F8/+FC/+104, then unconditionally lw 0(entry), sw +100. There is no
 * null test. In particular animation 0x80 at Cardon's front door reads low RAM.
 * Synthetic tables exercise every byte ID, signed alternate selectors, entry
 * offsets, zero and nonzero KUSEG addresses. The expectation is the instruction
 * contract, applied to a byte snapshot; no production pointer helper is used. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include <string.h>

void Actor_anim_select(void *rec, s32 unused, u32 anim_id, s32 entry_idx);

#define REC_OFF 0x000C0000u
#define REC_SIZE 0x1B4u
#define GUARD 0x20u
#define DATA_OFF 0x00150000u

static const u32 tables[] = {
    ANIM_TABLE_0, ANIM_TABLE_4A, ANIM_TABLE_4B,
    ANIM_TABLE_6A, ANIM_TABLE_6B, ANIM_TABLE_8
};

static void put32(u8 *p, u32 v) { memcpy(p, &v, sizeof(v)); }
static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, sizeof(v)); return v; }

void functest_Actor_anim_select(void) {
    static const s8 selectors[] = {0, 1, -128};
    static const s32 indices[] = {-1, 0, 2};
    u8 before[REC_SIZE + 2 * GUARD], expected[sizeof(before)];
    u8 *record = ps1ram + REC_OFF;
    unsigned id, a, b, kind, n, t, k;

    for (id = 0; id < 256; ++id)
        for (a = 0; a < 3; ++a)
            for (b = 0; b < 3; ++b)
                for (kind = 0; kind < 3; ++kind)
                    for (n = 0; n < 3; ++n) {
                        unsigned selected = id < 0x40 ? 0 : id < 0x60 ?
                            (a == 0 ? 1 : 2) : id < 0x80 ? (b == 0 ? 3 : 4) : 5;
                        u32 pointers[6], entry, first, offset;
                        s32 index = indices[n];
                        if (kind == 1 && index < 0) continue;
                        for (k = 0; k < sizeof(before); ++k)
                            before[k] = (u8)(k * 37u + id + kind * 19u);
                        before[GUARD + 0x170] = (u8)selectors[a];
                        before[GUARD + 0x171] = (u8)selectors[b];
                        memcpy(record - GUARD, before, sizeof(before));
                        memcpy(expected, before, sizeof(expected));
                        for (t = 0; t < 6; ++t) {
                            pointers[t] = PS1_KSEG0_BASE + DATA_OFF + t * 0x100u + 0x20u;
                            if (t == selected && kind != 0)
                                pointers[t] = kind == 1 ? 0u : 8u;
                            put32(ps1ram + (tables[t] - PS1_KSEG0_BASE) + id * 4u, pointers[t]);
                        }
                        entry = pointers[selected] + (u32)index * 8u;
                        offset = kind == 0 ? entry - PS1_KSEG0_BASE : entry;
                        first = 0xA153007Du ^ (id << 16) ^ (a << 8) ^ (b << 4) ^ (kind + n);
                        put32(ps1ram + offset, first);
                        put32(expected + GUARD + 0xF8, pointers[selected]);
                        put32(expected + GUARD + 0xFC, entry);
                        expected[GUARD + 0x104] = (u8)id;
                        put32(expected + GUARD + 0x100, first);
                        Actor_anim_select(record, (s32)0xDEADBEEFu, id, index);
                        FT_CHECK(memcmp(record - GUARD, expected, sizeof(expected)) == 0);
                        FT_CHECK(get32(ps1ram + offset) == first);
                        for (t = 0; t < 6; ++t)
                            FT_CHECK(get32(ps1ram + (tables[t] - PS1_KSEG0_BASE) + id * 4u) == pointers[t]);
                    }
    memset(record - GUARD, 0, sizeof(before));
    memset(ps1ram, 0, 0x20);
    memset(ps1ram + DATA_OFF, 0, 0x600);
    for (t = 0; t < 6; ++t)
        memset(ps1ram + tables[t] - PS1_KSEG0_BASE, 0, 0x400);
}
