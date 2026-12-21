/* DATA-OK: synthetic records and scripted callee results, derived from the 260-byte asm.
 * Checks lookup, both complete position copies, offset and turn arguments, signed halfword
 * truncation, and the post-turn state/heading reads. Whole-record snapshots preserve adjacent
 * bytes around the two high-byte stores; callbacks mutate fields to expose premature reads. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <string.h>

void st19__St19_track_target_and_turn(u8 *);
static u8 *owner, *target;
static u8 initial[sizeof(StgRec)], moved[sizeof(StgRec)], turned[sizeof(StgRec)], final[sizeof(StgRec)];
static u8 target_initial[sizeof(StgRec)], target_final[sizeof(StgRec)];
static s32 turn_result;
static s16 lookup_heading, turn_heading;
static u8 next_state;
static unsigned phase;
static s16 get16(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u8 *lookup(s32 id) {
    FT_CHECK(phase == 0 && id == (s8)initial[0xC]);
    FT_CHECK(memcmp(owner, initial, sizeof initial) == 0);
    FT_CHECK(memcmp(target, target_initial, sizeof target_initial) == 0);
    put16(owner + 0x56, lookup_heading);
    phase = 1;
    return target;
}
static void offset(s16 *pos, s32 *fix, s32 ang, s32 x, s32 y, s32 z) {
    unsigned i;
    FT_CHECK(phase == 1 && (u8 *)pos == owner + 0x324 && (u8 *)fix == owner + 0x314);
    FT_CHECK(ang == get16(target_initial + 0x56) && x == 0xC00 && y == 0 && z == 0);
    FT_CHECK(memcmp(owner, moved, sizeof moved) == 0);
    for (i = 0; i < 4; i++) {
        /* PS1-layout: the position at +0x324 and fixed-point words at +0x314. */
        put16((u8 *)pos + 2 * i, (u16)(0x81F3 + i * 1001));
        put32((u8 *)fix + 4 * i, 0xF1234567u + i * 0x12345u);
    }
    phase = 2;
}
static s32 turn(SVECTOR *from, SVECTOR *to, s16 base, s32 limit) {
    FT_CHECK(phase == 2 && (u8 *)from == owner + 0x14 && (u8 *)to == owner + 0x324);
    FT_CHECK(base == lookup_heading && limit == 0x20);
    FT_CHECK(memcmp(owner, turned, sizeof turned) == 0);
    put16(owner + 0x56, turn_heading);
    target[9] = next_state;
    phase = 3;
    return turn_result;
}
void functest_st19_St19_track_target_and_turn(void) {
    static const s32 turns[] = {-32768, -33, -1, 0, 1, 32, 32767, 65536, 65537};
    static const s16 headings[] = {-32768, -1, 0, 0xFFE, 0xFFF, 0x1000, 32767};
    static const s8 ids[] = {-128, -1, 0, 1, 127};
    u8 saved_owner[sizeof(StgRec)], saved_target[sizeof(StgRec)];
    FtObjectLookup *oldlookup = ft_hook_Nearobj_lookup_id;
    FtPosMove *oldoffset = ft_hook_Position_add_rotated_offset;
    FtTurn *oldturn = ft_hook_Bearing_step_yaw;
    unsigned mask, t, state, i;
    owner = ps1ram + 0x180000;
    target = ps1ram + 0x184000;
    memcpy(saved_owner, owner, sizeof saved_owner);
    memcpy(saved_target, target, sizeof saved_target);
    ft_hook_Nearobj_lookup_id = lookup;
    ft_hook_Position_add_rotated_offset = offset;
    ft_hook_Bearing_step_yaw = turn;
    for (mask = 0; mask < 256; mask++) for (t = 0; t < 9; t++) for (state = 4; state <= 6; state++) {
        for (i = 0; i < sizeof initial; i++) {
            initial[i] = (u8)(i * 13 + mask);
            target_initial[i] = (u8)(i * 23 + t * 7);
        }
        initial[0xC] = ids[mask % 5];
        initial[0x34D] = mask;
        target_initial[9] = state == 5 ? 4 : 5; /* opposite branch until the turn callback */
        next_state = state;
        lookup_heading = headings[mask % 7];
        turn_heading = headings[(mask + t) % 7];
        turn_result = turns[t];
        put16(target_initial + 0x56, headings[(mask + state) % 7]);
        memcpy(moved, initial, sizeof moved);
        put16(moved + 0x56, lookup_heading);
        memcpy(moved + 0x324, target_initial + 0x14, 8);
        memcpy(moved + 0x314, target_initial + 0x1C, 16);
        memcpy(turned, moved, sizeof turned);
        for (i = 0; i < 4; i++) {
            put16(turned + 0x324 + i * 2, (u16)(0x81F3 + i * 1001));
            put32(turned + 0x314 + i * 4, 0xF1234567u + i * 0x12345u);
        }
        memcpy(final, turned, sizeof final);
        put16(final + 0x56, turn_heading);
        if ((s16)turn_result == 0 && state != 5) {
            final[0x349] = 0;
            final[0xD] = 0;
            final[0xA] = 0;
            final[0x34D] &= 0xF7;
        } else {
            put16(final + 0x56, ((u16)turn_heading + turn_result) & 0xFFF);
        }
        memcpy(target_final, target_initial, sizeof target_final);
        target_final[9] = state;
        memcpy(owner, initial, sizeof initial);
        memcpy(target, target_initial, sizeof target_initial);
        phase = 0;
        st19__St19_track_target_and_turn(owner);
        FT_CHECK(phase == 3 && memcmp(owner, final, sizeof final) == 0);
        FT_CHECK(memcmp(target, target_final, sizeof target_final) == 0);
    }
    ft_hook_Nearobj_lookup_id = oldlookup;
    ft_hook_Position_add_rotated_offset = oldoffset;
    ft_hook_Bearing_step_yaw = oldturn;
    memcpy(owner, saved_owner, sizeof saved_owner);
    memcpy(target, saved_target, sizeof saved_target);
}
