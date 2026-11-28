/* DATA-OK: synthetic packed corners and injected library results, no game data.
 * The assembly decodes nine corner bytes, calls cross/normalize/colour in order,
 * scales the maximum absolute normal strictly below 0x6883, and replaces RGB
 * while retaining the primitive's high byte. Whole RAM is checked at every call.
 * The three library doubles are enabled only during this fixture. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "wraps.h"
#include "psyq/libgpu.h"
#include <string.h>

void Light_bake_item_faces(u32 *);
enum { ITEM = 0x150000, PRIMS = 0x160000 };
typedef struct { s32 edge[2][3], normal[3], scaled[3], unit[3]; u32 address, colour; } Event;
static Event events[255];
static unsigned count, cursor, phase;
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u32 seed = 0x3A918;
static u32 rng(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static void put32(u32 address, u32 value) { memcpy(ps1ram + address, &value, 4); }
static s32 component(VECTOR *v, unsigned i) { return i == 0 ? v->vx : i == 1 ? v->vy : v->vz; }
static void vector(VECTOR *v, const s32 *value) { v->vx = value[0]; v->vy = value[1]; v->vz = value[2]; }
static Event *next(unsigned want) {
    FT_CHECK(cursor < count); FT_CHECK(phase == want);
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    return &events[cursor < count ? cursor : 0];
}
static void cross_hook(VECTOR *a, VECTOR *b, VECTOR *out) {
    Event *event = next(0); unsigned i;
    for (i = 0; i < 3; ++i) {
        FT_CHECK(component(a, i) == event->edge[0][i]);
        FT_CHECK(component(b, i) == event->edge[1][i]);
    }
    vector(out, event->normal); phase = 1;
}
static s32 normal_hook(VECTOR *in, VECTOR *out) {
    Event *event = next(1); unsigned i;
    for (i = 0; i < 3; ++i) FT_CHECK(component(in, i) == event->scaled[i]);
    vector(out, event->unit); phase = 2; return 0x13579;
}
static void colour_hook(SVECTOR *in, CVECTOR *rgb, CVECTOR *out) {
    Event *event = next(2); u32 word;
    FT_CHECK(in->vx == (s16)event->unit[0]); FT_CHECK(in->vy == (s16)event->unit[1]); FT_CHECK(in->vz == (s16)event->unit[2]);
    FT_CHECK(rgb->r == 128 && rgb->g == 128 && rgb->b == 128);
    out->r = event->colour; out->g = event->colour >> 8; out->b = event->colour >> 16; out->cd = 0xDE;
    memcpy(&word, expected + event->address, 4);
    word = (word & ~(u32)PSX_TAG_ADDR_MASK) | event->colour;
    memcpy(expected + event->address, &word, 4);
    ++cursor; phase = 0;
}
static s32 floor_shift(s32 value, unsigned shift) {
    s32 divisor = 1 << shift;
    return value >= 0 ? value / divisor : -((-value + divisor - 1) / divisor);
}
static void one(unsigned amount, int boundary) {
    unsigned i, axis;
    count = cursor = phase = 0;
    memset(ps1ram, 0xA5, PS1_RAM_SIZE);
    put32(ITEM + 4, (amount << 24) | PRIMS);
    for (i = 0; i < amount; ++i) {
        u8 bytes[12]; u32 flags = rng(); s32 vertex[3][3], maximum = 0; unsigned shift = 0;
        Event *event;
        for (axis = 0; axis < 12; ++axis) bytes[axis] = (u8)rng();
        if (boundary >= 0) {
            static const u8 literal[12] = {0x80,255,0x7F,0x7F,0,0x80,0,128,1,0xFE,0xDC,0xBA};
            memcpy(bytes, literal, sizeof bytes); flags = 0xA5123456;
        }
        put32(PRIMS + i * 16, flags);
        memcpy(ps1ram + PRIMS + i * 16 + 4, bytes, 12);
        if ((flags & 0x05000000u) == 0x04000000u) continue;
        event = &events[count++]; memset(event, 0, sizeof *event); event->address = PRIMS + i * 16;
        for (axis = 0; axis < 9; ++axis) {
            int byte = bytes[axis];
            vertex[axis / 3][axis % 3] = axis % 3 == 1 ? -byte : byte < 128 ? byte : byte - 256;
        }
        for (axis = 0; axis < 3; ++axis) {
            event->edge[0][axis] = vertex[1][axis] - vertex[0][axis];
            event->edge[1][axis] = vertex[2][axis] - vertex[0][axis];
            event->normal[axis] = (s32)(rng() % 260101) - 130050;
            event->unit[axis] = (s32)rng();
        }
        if (boundary >= 0) {
            static const s32 values[] = {0,0x6882,0x6883,0x6884,-0x6882,-0x6883,-0x6884,0xD106,-0xD106};
            unsigned which = (unsigned)boundary / 3;
            for (axis = 0; axis < 3; ++axis) event->normal[axis] = 0;
            event->normal[(unsigned)boundary % 3] = values[which];
            /* Hand-derived from the literal nine bytes, independently of word packing. */
            FT_CHECK(event->edge[0][0] == 255 && event->edge[0][1] == 255 && event->edge[0][2] == -255);
            FT_CHECK(event->edge[1][0] == 128 && event->edge[1][1] == 127 && event->edge[1][2] == -126);
        }
        for (axis = 0; axis < 3; ++axis) {
            s32 magnitude = event->normal[axis] < 0 ? -event->normal[axis] : event->normal[axis];
            if (maximum < magnitude) maximum = magnitude;
        }
        while (maximum >= 0x6883) { maximum /= 2; ++shift; }
        for (axis = 0; axis < 3; ++axis) event->scaled[axis] = floor_shift(event->normal[axis], shift);
        event->colour = rng() & PSX_TAG_ADDR_MASK;
    }
    memcpy(expected, ps1ram, PS1_RAM_SIZE);
    ft_hook_OuterProduct0 = cross_hook; ft_hook_VectorNormal = normal_hook; ft_hook_NormalColorCol = colour_hook;
    Light_bake_item_faces((u32 *)(ps1ram + ITEM));
    ft_hook_OuterProduct0 = NULL; ft_hook_VectorNormal = NULL; ft_hook_NormalColorCol = NULL;
    FT_CHECK(cursor == count && phase == 0);
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
}
void functest_Light_bake_item_faces(void) {
    unsigned i;
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    one(0,-1); one(1,-1); one(2,-1); one(255,-1);
    for (i = 0; i < 27; ++i) one(1, (int)i);
    for (i = 0; i < 100; ++i) one(i % 16, -1);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
