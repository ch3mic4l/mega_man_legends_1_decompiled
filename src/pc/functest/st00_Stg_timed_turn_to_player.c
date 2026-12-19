/* DATA-OK: synthetic records and expected values derived from the two asm paths. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st00__Stg_timed_turn_to_player(StgRec *rec);
_Static_assert(FT_SAME_TYPE(st00__Stg_timed_turn_to_player, StgFn), "stage handler signature");
static u8 *record;
static s32 results[2];
static int calls, sounds;
static s16 bases[2];
static s32 limits[2];
static s32 turn_hook(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    int n = calls++;
    FT_CHECK(n < 2);
    if (n >= 2) return 0;
    FT_CHECK((u8 *)a == record + 0x14);
    FT_CHECK((u8 *)b == ps1ram + 0xB51C4);
    bases[n] = base; limits[n] = lim;
    { u16 changed = (u16)(0xABCD + n); memcpy(record + 0x56, &changed, 2); }
    return results[n];
}
static void sound_hook(s16 id, void *pos) {
    sounds++;
    FT_CHECK(id == 0xC8 && (u8 *)pos == record + 0x14);
}
static u16 get16(const u8 *p) { u16 n; memcpy(&n, p, 2); return n; }
static void put16(u8 *p, u16 n) { memcpy(p, &n, 2); }

void functest_st00_Stg_timed_turn_to_player(void) {
    static const u16 counts[] = {0, 1, 2, 0x7FFF, 0x8000, 0xFFFF};
    static const s32 turns[] = {-393216, -25, 0, 25, 393204};
    u8 saved[0x500], expected[0x500];
    unsigned state, c, t, sound;
    record = ps1ram + 0x150000;
    memcpy(saved, record, sizeof(saved));
    ft_hook_Bearing_step_yaw = turn_hook;
    ft_hook_Sound_queue_command_at = sound_hook;
    for (state = 0; state < 3; state++) for (c = 0; c < 6; c++)
    for (t = 0; t < 5; t++) for (sound = 0; sound < 2; sound++) {
        s16 magnitude = 0;
        u16 count;
        memset(record, 0x52, sizeof(saved));
        record[0x0A] = state; record[0xA4] = sound;
        put16(record + 0x56, 0x1234); put16(record + 0x66, 0x2222);
        put16(record + 0x4E0, 0xAA50); put16(record + 0x4E4, counts[c]);
        memcpy(expected, record, sizeof(expected));
        results[0] = turns[t]; results[1] = -37;
        calls = sounds = 0;
        if (state == 0) {
            expected[0x0A] = 1; expected[0xAC] = 3;
            put16(expected + 0x56, 0xABCD); /* first callee scribble */
            magnitude = (s16)(turns[t] / 12);
            if (magnitude < 0) magnitude = (s16)-magnitude;
            put16(expected + 0x66, magnitude);
            put16(expected + 0x4E4, 12); put16(expected + 0x4E8, 0);
        }
        if (state < 2) {
            count = (u16)(get16(expected + 0x4E4) - 1);
            put16(expected + 0x4E4, count);
            if ((s16)count <= 0) put16(expected + 0x4E0, get16(expected + 0x4E0) | 1);
            put16(expected + 0x56, (u16)((0xABCD + (state == 0) + (u32)results[state == 0]) & 0xFFF));
        }
        st00__Stg_timed_turn_to_player((StgRec *)record);
        FT_CHECK(memcmp(record, expected, sizeof(expected)) == 0);
        FT_CHECK(calls == (state == 0 ? 2 : state == 1 ? 1 : 0));
        FT_CHECK(sounds == (state < 2 && sound));
        if (state == 0) { FT_CHECK(bases[0] == 0x1234 && limits[0] == 0x800); FT_CHECK(bases[1] == (s16)0xABCD && limits[1] == magnitude); }
        if (state == 1) FT_CHECK(bases[0] == 0x1234 && limits[0] == 0x2222);
    }
    ft_hook_Bearing_step_yaw = NULL; ft_hook_Sound_queue_command_at = NULL;
    memcpy(record, saved, sizeof(saved));
}
