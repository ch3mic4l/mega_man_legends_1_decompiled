/* DATA-OK: invented work bytes, pad words and callback addresses.
 * Card_screen_step, original instructions 0x665FC..0x66660: lhu edge at C0C2A,
 * lhu pad at C0C26, lb state at 98914; sh mode at 98912, edge at 9891A,
 * pad at 98918, then jalr table 8FD10[state] with a0 = 98910. Return v0.
 * All 256 signed state bytes select an invented entry, including negative
 * indexes. Four modes exercise halfword truncation. Distinct edge/pad words
 * expose swapped stores. The callback checks the entire entry image, changes
 * the state and pad itself and returns positive/negative values; those changes
 * must survive. Compare every RAM/scratchpad byte, including untouched margins.
 */
#include "fullmem.h"
#include "cardwork.h"
#include "r4.h"

s32 Card_screen_step(s32 mode);
#define WORK 0x98910u
#define TABLE 0x8FD10u
#define EDGE 0xC0C2Au
#define PAD 0xC0C26u
static FmImg saved, before_call, expected, actual;
static unsigned calls, selected;
static s32 result;
static void put16(u8 *p, u32 at, u16 v) { memcpy(p + at, &v, 2); }
static void put32(u8 *p, u32 at, u32 v) { memcpy(p + at, &v, 4); }
static s32 callback(ScreenWork *p, unsigned which) {
    FT_CHECK((u8 *)p == ps1ram + WORK);
    FT_CHECK(calls++ == 0 && which == selected);
    fm_save(&actual);
    FT_CHECK(fm_equal(&actual, &before_call));
    ps1ram[WORK + 4] ^= 0xA5;
    put16(ps1ram, WORK + 0xA, 0xBEAD);
    return result;
}
static s32 first(ScreenWork *p) { return callback(p, 0); }
static s32 second(ScreenWork *p) { return callback(p, 1); }
static const Ps1FnEntry entries[] = {
    {PS1_KSEG0_BASE | 0x26700u, (void (*)(void))first},
    {PS1_KSEG0_BASE | 0x26704u, (void (*)(void))second},
};
static const char *const names[] = {"card_first", "card_second"};
static const Ps1FnTable table = {entries, names, 2, NULL, 0};
void functest_Card_screen_step(void) {
    static const s32 modes[] = {0, 1, -1, 0x12348000};
    unsigned b, m, controls = 0;
    int state;
    fm_save(&saved);
    fm_pattern();
    pc_r4_install(&table);
    for (m = 0; m < 4; m++) for (b = 0; b < 256; b++) {
        u16 edge = (u16)(0x8123u + b * 113u), pad = edge ^ 0xFFFFu;
        state = (s8)b;
        selected = (b + m) & 1;
        result = (s32)(((b & 1) ? 0x81234567u : 0x1234567u) + b * 70001u + m);
        ps1ram[WORK + 4] = (u8)b;
        put16(ps1ram, EDGE, edge);
        put16(ps1ram, PAD, pad);
        put32(ps1ram, TABLE + state * 4, entries[selected].addr);
        fm_save(&before_call);
        put16(before_call.ram, WORK + 2, (u16)modes[m]);
        put16(before_call.ram, WORK + 0xA, edge);
        put16(before_call.ram, WORK + 8, pad);
        fm_copy(&expected, &before_call);
        expected.ram[WORK + 4] ^= 0xA5;
        put16(expected.ram, WORK + 0xA, 0xBEAD);
        calls = 0;
        FT_CHECK(Card_screen_step(modes[m]) == result);
        FT_CHECK(calls == 1);
        fm_save(&actual);
        FT_CHECK(fm_cmp("Card_screen_step", "C", &expected, &actual) == 0);
        actual.ram[FM_FAR_RAM] ^= 1;
        FT_CHECK(!fm_equal(&actual, &expected));
        controls++;
    }
    FT_CHECK(controls == 1024);
    fm_copy(&before_call, &actual);
    before_call.ram[FM_FAR_RAM] ^= 1;
    actual.ram[FM_FAR_RAM] ^= 1;
    controls = 0;
    FT_CHECK(fm_far_controls(&expected, &actual, &before_call, &controls) == 2 && controls == 2);
    pc_r4_install(NULL);
    fm_load(&saved);
    fm_save(&actual);
    FT_CHECK(fm_equal(&saved, &actual));
}
