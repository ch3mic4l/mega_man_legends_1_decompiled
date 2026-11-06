/* DATA-OK: synthetic HUD records and tables, not game data. */
/* func_8005C9BC.s: set flag bit 0, choose the signed position, advance the
 * signed frame byte, optionally draw the blink sprite, then select a gauge
 * block and count its signed step byte down. Draw block sprites 0,2,1,3,
 * health units/remainder, then sprite 4. Height is (signed max >> 4)*5-10.
 * Each event includes the complete object and flag word at the call boundary.
 * Scripted draw effects exercise the blink, sprite-size and health reloads.
 * The model uses byte memory in asm order; every final RAM byte is compared.
 * Negative frame/step indices use synthetic bytes surrounding the table symbols.
 */
#include "functest.h"
#include "common.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void __real_func_8005C9BC(u8 *obj);
void __real_func_8005D298(u8 *rec, s32 x, s32 y, u32 size);

#define OBJ 0x140000u
#define FLAG 0x98B18u
#define MAXHP 0xB5260u
#define HP 0xB521Eu
#define BLOCKS 0x8D37Cu
#define BLINK 0x8D570u
#define FULL 0x8D5E8u
#define PART 0x8D5FCu
#define FRAMES 0x98020u
#define OPEN 0x8D7C8u
#define CLOSE 0x9802Cu
#define CAP 2060u /* signed positive health has at most 2047 complete units */

typedef struct {
    u32 sprite;
    s32 x, y;
    u32 size, flag;
    u8 obj[0x20];
} Event;
static Event actual[CAP], expected[CAP];
static Event *events;
static unsigned count, effect, active;
static u8 initial[PS1_RAM_SIZE], final[PS1_RAM_SIZE];

static u16 half(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, sizeof(v));
    return v;
}
static void put16(u32 off, u16 v) {
    memcpy(ps1ram + off, &v, sizeof(v));
}
static u32 word(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, sizeof(v));
    return v;
}
static void put32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, sizeof(v));
}
static s32 byte(u32 off) {
    return (s8)ps1ram[off];
}

static void draw(u32 sprite, s32 x, s32 y, u32 size) {
    Event *e;
    FT_CHECK(count < CAP);
    if (count >= CAP)
        return;
    e = &events[count++];
    *e = (Event){.sprite = sprite, .x = x, .y = y, .size = size, .flag = word(FLAG)};
    memcpy(e->obj, ps1ram + OBJ, sizeof(e->obj));
    /* Controlled opaque-call effects: verify the loads following each call.
     * The draw double changes no state unless this case requests it. */
    if (effect && sprite >= BLINK && sprite < FULL) {
        ps1ram[OBJ + 0xC] = effect == 1 ? 1 : 2;
        ps1ram[OBJ + 0xD] = 1;
        put16(MAXHP, 0x70);
    }
    if (effect && count == 3)
        put16(sprite - 20 + 8, 0xB96D); /* second block draw: sprite 2 -> sprite 1 */
    if (effect && sprite >= BLOCKS && sprite < BLINK && (sprite - BLOCKS) % 100 == 60)
        put16(HP, 33);
}

/* Same-unit calls need a weakened definition, rather than ld --wrap.
 * With this fixture inactive, all other tests use the real sprite routine. */
void func_8005D298(u8 *rec, s32 x, s32 y, u32 size) {
    if (active)
        draw((u32)(rec - ps1ram), x, y, size);
    else
        __real_func_8005D298(rec, x, y, size);
}

static void model(void) {
    s32 x = 8, y = 0x88, block = 0, height, low, units, remainder, i;
    u32 base;

    put32(FLAG, word(FLAG) | 1);
    if (ps1ram[OBJ + 0xE]) {
        x = (s16)half(OBJ + 0x14);
        y = (s16)half(OBJ + 0x16);
    }
    ps1ram[OBJ + 8]++;
    if (byte(OBJ + 8) >= 12)
        ps1ram[OBJ + 8] = 0;
    if (ps1ram[OBJ + 0xC])
        draw(BLINK + ps1ram[FRAMES + byte(OBJ + 8)] * 20, x, y, 0);
    if (ps1ram[OBJ + 0xC] == 1)
        ps1ram[OBJ + 0xC] = 0;
    switch (ps1ram[OBJ + 0xD]) {
    case 1:
        block = 4;
        break;
    case 2:
        block = ps1ram[OPEN + byte(OBJ + 9)];
        ps1ram[OBJ + 9]--;
        if (ps1ram[OBJ + 9] == 0)
            ps1ram[OBJ + 0xD] = 1;
        break;
    case 3:
        block = ps1ram[CLOSE + byte(OBJ + 9)];
        ps1ram[OBJ + 9]--;
        if (ps1ram[OBJ + 9] == 0)
            ps1ram[OBJ + 0xD] = 0;
        break;
    }
    base = BLOCKS + block * 100;
    height = ((s16)half(MAXHP) >> 4) * 5 - 10;
    low = (s16)(y - height);
    draw(base, (s16)x, low, 0);
    draw(base + 40, (s16)x, (s16)y, 0);
    draw(base + 20, (s16)x, low, (u16)(half(base + 28) | ((u32)height << 8)));
    draw(base + 60, (s16)x, (s16)y, 0);
    if ((s16)half(HP) > 0) {
        units = (s16)half(HP) >> 4;
        remainder = (s16)half(HP) - units * 16;
        for (i = 0; i < units; i++)
            draw(FULL, (s16)x, (s16)(y - 5 * i), 0);
        if (remainder)
            draw(PART, x, (s16)(y - 5 * units), 0);
    }
    draw(base + 80, x, (s16)(y - height), (((u32)(height + 16) << 8) | 16) & 0xFF10);
}

static void run(unsigned frame, unsigned blink, unsigned gauge, unsigned steps,
                unsigned own, s16 hp, s16 maxhp, unsigned perturb) {
    unsigned want, i;
    effect = perturb;
    memset(ps1ram, 0xA6, PS1_RAM_SIZE);
    /* PS1-layout: synthetic table windows include the negative signed indices. */
    for (i = OPEN - 128; i < OPEN + 128; i++)
        ps1ram[i] = (u8)((i * 3 + 1) % 5);
    for (i = FRAMES - 128; i < CLOSE + 128; i++)
        ps1ram[i] = (u8)((i * 7 + 2) % 5);
    for (i = 0; i < 5; i++)
        put16(BLOCKS + 100 * i + 28, (u16)(0x1234 + i * 0x111));
    ps1ram[OBJ + 8] = frame;
    ps1ram[OBJ + 9] = steps;
    ps1ram[OBJ + 0xC] = blink;
    ps1ram[OBJ + 0xD] = gauge;
    ps1ram[OBJ + 0xE] = own;
    put16(OBJ + 0x14, 0xFEDC);
    put16(OBJ + 0x16, (frame & 1) ? 0x8000 : 0x7FFF);
    put16(HP, hp);
    put16(MAXHP, maxhp);
    put32(FLAG, (frame & 1) ? 0x34560001 : 0x56340010);
    memcpy(initial, ps1ram, PS1_RAM_SIZE);
    memset(expected, 0, sizeof(expected));
    memset(actual, 0, sizeof(actual));
    events = expected;
    count = 0;
    model();
    want = count;
    memcpy(final, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, initial, PS1_RAM_SIZE);
    events = actual;
    count = 0;
    active = 1;
    __real_func_8005C9BC(ps1ram + OBJ);
    active = 0;
    FT_CHECK(count == want);
    FT_CHECK(memcmp(actual, expected, want * sizeof(Event)) == 0);
    FT_CHECK(memcmp(ps1ram, final, PS1_RAM_SIZE) == 0);
    if (count != want || memcmp(actual, expected, want * sizeof(Event)) || memcmp(ps1ram, final, PS1_RAM_SIZE))
        fprintf(stderr, "HUD case frame=%u blink=%u gauge=%u steps=%u own=%u hp=%d max=%d effect=%u\n",
                frame, blink, gauge, steps, own, hp, maxhp, perturb);
}

void functest_main_func_8005C9BC(void) {
    static const u8 frames[] = {0, 10, 11, 12, 126, 127, 128, 254, 255};
    static const u8 gauges[] = {0, 1, 2, 3, 4, 255};
    static const u8 steps[] = {0, 1, 2, 127, 128, 255};
    static const s16 health[] = {-32768, -1, 0, 1, 15, 16, 17, 32, 47, 32767};
    unsigned i, j, k;

    for (i = 0; i < sizeof(frames); i++)
        for (j = 0; j < sizeof(gauges); j++)
            for (k = 0; k < sizeof(steps); k++)
                run(frames[i], (i + j) % 3, gauges[j], steps[k], k & 1,
                    health[(i + j + k) % 10], (s16)((i + 1) * 16), 0);
    for (i = 0; i < 3; i++)
        run(10, 2, 2, 2, i & 1, 0, 48, i);
    run(11, 0, 0, 0, 0, 0, 0, 0); /* negative height, no signed shift in the model */
    /* Literal witness independent of model(): block 4, height 5, one full
     * unit and one remainder, default position (8,136). */
    run(0, 0, 1, 0, 0, 17, 48, 0);
    FT_CHECK(count == 7);
    FT_CHECK(actual[0].sprite == 0x8D50C && actual[0].x == 8 && actual[0].y == 131);
    FT_CHECK(actual[1].sprite == 0x8D534 && actual[1].y == 136);
    FT_CHECK(actual[2].sprite == 0x8D520 && actual[2].y == 131 && actual[2].size == 0x1778);
    FT_CHECK(actual[3].sprite == 0x8D548 && actual[3].y == 136);
    FT_CHECK(actual[4].sprite == FULL && actual[4].y == 136);
    FT_CHECK(actual[5].sprite == PART && actual[5].y == 131);
    FT_CHECK(actual[6].sprite == 0x8D55C && actual[6].y == 131 && actual[6].size == 0x1510);
    FT_CHECK(actual[0].flag == 0x56340011 && actual[0].obj[8] == 1);
}
