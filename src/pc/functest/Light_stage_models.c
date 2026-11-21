/* DATA-OK: synthetic RAM. The assembly sets back colour and two matrices,
 * then walks 8-byte stage-list entries until a zero word. Each target supplies
 * six tagged header addresses at +0x18; bits 8..13 count 8-byte items, starting
 * after 4 + 4*(header & 255). Calls and the whole RAM image are checked. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "psyq/libgte.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>

void Light_stage_models(void);
enum { MAX_EVENTS = 3 + 3 * 6 * 63 };
typedef struct { int kind; s32 rgb[3]; s16 matrix[9]; u32 item; } Event;
static Event events[MAX_EVENTS];
static unsigned count, cursor;
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u32 seed = 0x3A538;
static const u32 light[] = {0x98870,0x98872,0x98874,0x98878,0x9887A,0x9887C,0x98880,0x98882,0x98884};
static const u32 colour[] = {0x98858,0x9885C,0x98860,0x98859,0x9885D,0x98861,0x9885A,0x9885E,0x98862};
static u32 rng(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static void put32(u32 off, u32 value) { memcpy(ps1ram + off, &value, 4); }
static void put16(u32 off, u16 value) { memcpy(ps1ram + off, &value, 2); }
static Event *add(int kind) {
    Event *event;
    FT_CHECK(count < MAX_EVENTS);
    event = &events[count++]; memset(event, 0, sizeof *event); event->kind = kind;
    return event;
}
static long long hook(int kind, long long a, long long b, long long c) {
    Event *event;
    unsigned i;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    event = &events[cursor++];
    FT_CHECK(kind == event->kind);
    if (kind == FTG_BACKCOL) {
        FT_CHECK((s32)a == event->rgb[0]); FT_CHECK((s32)b == event->rgb[1]); FT_CHECK((s32)c == event->rgb[2]);
    } else if (kind == FTG_LIGHTM || kind == FTG_COLORM) {
        const MATRIX *m = (const MATRIX *)(intptr_t)a;
        for (i = 0; i < 9; ++i) FT_CHECK(m->m[i / 3][i % 3] == event->matrix[i]);
    } else if (kind == FTG_3A918) {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + event->item);
    } else {
        FT_CHECK(0);
    }
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    return 0;
}
static void one(unsigned serial, unsigned entries, unsigned mode) {
    unsigned i, entry, slot;
    Event *event;
    memset(ps1ram, 0xA5, PS1_RAM_SIZE); count = cursor = 0;
    event = add(FTG_BACKCOL);
    for (i = 0; i < 3; ++i) { u32 value = rng(); put32(0x98900 + 4 * i, value); event->rgb[i] = (s32)value; }
    event = add(FTG_LIGHTM);
    for (i = 0; i < 9; ++i) {
        u16 value = (u16)rng();
        if (serial == 0) value = (u16[]){0,1,0x7FFF,0x8000,0xFFFF,2,0x8001,0xFFFE,0x1234}[i];
        put16(light[i], value); event->matrix[i] = (s16)value;
    }
    event = add(FTG_COLORM);
    for (i = 0; i < 9; ++i) {
        u8 value = (u8)rng();
        if (serial == 0) value = (u8[]){0,1,127,128,255,2,129,254,42}[i];
        ps1ram[colour[i]] = value; event->matrix[i] = value * 16;
    }
    for (entry = 0; entry < entries; ++entry) {
        u32 record = 0x160000 + entry * 0x100;
        put32(0x13A004 + entry * 8, record | ((entry + 0x80u) << 24));
        put32(0x13A008 + entry * 8, rng()); /* the second entry word is ignored */
        for (slot = 0; slot < 6; ++slot) {
            u32 header = 0x170000 + (entry * 6 + slot) * 0x800;
            u32 size, items, tag, bits;
            size = rng() & 255;
            items = rng() % 9;
            tag = rng() & 255;
            bits = rng() & 0xFFFFC000u;
            if (mode == 0) { size = (u32[]){0,1,255,128,7,0}[slot]; items = (u32[]){0,1,63,2,0,31}[slot]; }
            if (mode == 1) items = 0;
            put32(record + 0x18 + slot * 4, header | (tag << 24));
            put32(header, bits | (items << 8) | size);
            for (i = 0; i < items; ++i) {
                event = add(FTG_3A918); event->item = header + 4 + size * 4 + i * 8;
            }
        }
    }
    put32(0x13A004 + entries * 8, 0);
    /* Poison after the terminator: reading another entry must not occur. */
    put32(0x13A00C + entries * 8, 0xFFFFFFFCu);
    memcpy(expected, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = hook; Light_stage_models(); ft_gen_hook = NULL;
    FT_CHECK(cursor == count);
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
}
void functest_Light_stage_models(void) {
    unsigned i;
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    one(0, 0, 0); one(1, 1, 0); one(2, 3, 0); one(3, 3, 1);
    for (i = 0; i < 36; ++i) one(4 + i, 1 + i % 3, 2);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
