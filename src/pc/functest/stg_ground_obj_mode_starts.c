/* DATA-OK: synthetic records, no game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Focused test of three MATCHING step handlers of the ground object family whose C forms m7-stgpair4fix changed (formlint PLAIN forms, the
 * casts on the stores removed), in both copies that changed: st09 (src/ovl/st09/ground_objects.c) and st1a (src/ovl/st1a/text_8010C530.c).
 * Expectations are written by construction from the asm, independent of the C:
 *   - Stg_ground_obj_mode2_after_shot: when lb 0xA7 < 0: byte 0xAC = 2, byte 9 = lbu 9 + 1 (a byte store: 0xFF wraps to 0); else nothing.
 *   - Stg_ground_obj_mode3_start: byte 0xAC = 5; halfword 0x348 = lhu 0x348 | 2; halfword 0x34C = (lhu 0x34A & 0x1F) + 0x1E (the seed mask and
 *     the timer store); byte 9 = lbu 9 + 1 (wraps).
 *   - Stg_ground_obj_mode6_start: when lbu 3 != 0: v = Bearing_step_yaw(rec + 0x14, rec + 0x398, lh 0x56, 0x100) (a full word), halfword 0x56 =
 *     (lh 0x56 + v) & 0xFFF (the signed turn step and the angle mask: only the low 12 bits of the sum are kept, so the step's bits above
 *     bit 15 and its sign change nothing but those bits); then byte 0xAC = 6, halfword 0x348 |= 2, byte 9 = lbu 9 + 1 (wraps).
 * Every other byte of the record's 0x400-byte window must be unchanged; the turn is called exactly when byte 3 is nonzero, once, with the
 * arguments above. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st09__Stg_ground_obj_mode2_after_shot(StgRec *);
void st09__Stg_ground_obj_mode3_start(StgRec *);
void st09__Stg_ground_obj_mode6_start(StgRec *);
void st1a__Stg_ground_obj_mode2_after_shot(StgRec *);
void st1a__Stg_ground_obj_mode3_start(StgRec *);
void st1a__Stg_ground_obj_mode6_start(StgRec *);

#define REC 0x150000u
#define WIN 0x400u

typedef void Handler(StgRec *);
static u8 *rec;
static s32 turn_result;
static unsigned turn_calls;
static s16 turn_base;

static void put8(u32 off, u8 v) { rec[off] = v; }
static void put16(u8 *p, u32 off, u16 v) { memcpy(p + off, &v, 2); }
static u16 get16(const u8 *p, u32 off) { u16 v; memcpy(&v, p + off, 2); return v; }

static s32 turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    FT_CHECK((u8 *)a == rec + 0x14 && (u8 *)b == rec + 0x398 && lim == 0x100);
    turn_calls++;
    turn_base = base;
    return turn_result;
}

static void fill(u8 *p, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) p[i] = (u8)(seed * 37 + i * 11 + (i >> 4));
}

void functest_stg_ground_obj_mode_starts(void) {
    static const u8 steps[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    static const s8 ends[] = {-128, -1, 0, 1, 127};
    static const u16 flags[] = {0, 2, 0x8000, 0xFFFD, 0xFFFF};
    static const u16 seeds[] = {0, 0x1F, 0x20, 0x3E, 0x8000, 0xFFE0, 0xFFFF};
    static const s16 angles[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0x1000, 0x7FFF, -1, -0x800, -0x8000};
    static const s32 turns[] = {0, 1, -1, 0x100, -0x100, 0x7FFF, -0x8000, 0x8000, 0x12345, -0x10001, 0x7FFF0000, -0x7FFF0000};
    static Handler *const after_shot[2] = {st09__Stg_ground_obj_mode2_after_shot, st1a__Stg_ground_obj_mode2_after_shot};
    static Handler *const mode3[2] = {st09__Stg_ground_obj_mode3_start, st1a__Stg_ground_obj_mode3_start};
    static Handler *const mode6[2] = {st09__Stg_ground_obj_mode6_start, st1a__Stg_ground_obj_mode6_start};
    u8 saved[WIN], expected[WIN];
    unsigned u, s, e, f, k, a, t, tether, seed = 0;

    rec = ps1ram + REC;
    memcpy(saved, rec, WIN);
    ft_hook_Bearing_step_yaw = turn;
    for (u = 0; u < 2; u++) {
        /* mode 2 step 4: the end test and the byte counter wrap */
        for (s = 0; s < sizeof(steps); s++) for (e = 0; e < sizeof(ends); e++) {
            fill(rec, seed++);
            put8(9, steps[s]); put8(0xA7, (u8)ends[e]);
            memcpy(expected, rec, WIN);
            if (ends[e] < 0) { expected[0xAC] = 2; expected[9] = (u8)(steps[s] + 1); }
            after_shot[u]((StgRec *)rec);
            FT_CHECK(memcmp(expected, rec, WIN) == 0);
        }
        /* mode 3 step 0: the flag, the seed mask, the timer store and the counter wrap */
        for (s = 0; s < sizeof(steps); s++) for (f = 0; f < 5; f++) for (k = 0; k < 7; k++) {
            fill(rec, seed++);
            put8(9, steps[s]); put16(rec, 0x348, flags[f]); put16(rec, 0x34A, seeds[k]);
            memcpy(expected, rec, WIN);
            expected[0xAC] = 5;
            put16(expected, 0x348, (u16)(flags[f] | 2));
            put16(expected, 0x34C, (u16)((seeds[k] & 0x1F) + 0x1E));
            expected[9] = (u8)(steps[s] + 1);
            mode3[u]((StgRec *)rec);
            FT_CHECK(memcmp(expected, rec, WIN) == 0);
            FT_CHECK(get16(rec, 0x34C) >= 0x1E && get16(rec, 0x34C) <= 0x3D);
        }
        /* mode 6 step 0: the tether test, the signed turn step and the angle mask */
        for (tether = 0; tether < 3; tether++) for (a = 0; a < 10; a++) for (t = 0; t < 12; t++) for (s = 0; s < 3; s++) {
            u8 st = steps[s * 2 + 1];
            fill(rec, seed++);
            put8(3, (u8)(tether == 0 ? 0 : tether == 1 ? 1 : 0x80)); put8(9, st);
            put16(rec, 0x56, (u16)angles[a]); put16(rec, 0x348, flags[(a + t) % 5]);
            memcpy(expected, rec, WIN);
            if (tether != 0)
                put16(expected, 0x56, (u16)(((u32)(s32)angles[a] + (u32)turns[t]) & 0xFFF));
            expected[0xAC] = 6;
            put16(expected, 0x348, (u16)(flags[(a + t) % 5] | 2));
            expected[9] = (u8)(st + 1);
            turn_result = turns[t]; turn_calls = 0; turn_base = 0x5A5A;
            mode6[u]((StgRec *)rec);
            FT_CHECK(memcmp(expected, rec, WIN) == 0);
            FT_CHECK(turn_calls == (tether != 0 ? 1u : 0u));
            FT_CHECK(tether == 0 || turn_base == angles[a]);
        }
    }
    ft_hook_Bearing_step_yaw = NULL;
    memcpy(rec, saved, WIN);
}
