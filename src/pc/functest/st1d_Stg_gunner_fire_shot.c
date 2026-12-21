/* DATA-OK: synthetic records, mode values, sound id and offsets read by hand from the asm. */
/* Test of st1d `Stg_gunner_fire_shot` (src/ovl/st1d/gunner_and_patrol.c, MATCHING; PC symbol st1d__Stg_gunner_fire_shot), written
 * for m7-mainname15fix r1: it drives the path of the shot's kind byte +0xF (local `v`, retyped s8 -> s32 in c6a119e433):
 *   - Pool_take_class60_actor (the double) gives no record: nothing is written, no sound;
 *   - else the record gets kind 3, +2 = 1, +4 = 0; mode mask 0x02 clear: Sound_queue_command_at(0x1BE, &rec->pos) (the gunner's own
 *     position) and +0xF = 0x10, then the position is f180[0] and the aim goes through Effect_set_velocity_toward_point (no
 *     Math_aim_at_target_with_lead call); mask 0x02 set: no sound, +0xF = 9, the position is f180[1] and
 *     Math_aim_at_target_with_lead(record, player, 0x14, 0, 0xFF).
 *   - the 16.16 position at +0x1C is the position << 16 in both arms (Position_add_rotated_offset is a no-op double here).
 * Nine sampled modes reach the three low-byte categories and both outcomes of mask 0x02, not every combination: low byte 0
 * (0, 0x100) and 1 (1) only with the mask clear, other low bytes with it clear (4) and set (2, 3, 6, 0x102, -1). Each mode runs
 * with the f03 low nibble 0..3 and with and without a record. Not every low byte is enumerated. */
#include "functest.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <string.h>

void st1d__Stg_gunner_fire_shot(StgRec *rec, s32 mode);
extern u8 Player_work[];

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define SHOT 0x001F1000u
#define SHOT_LEN 0x60u

static u8 *g_shot;
static unsigned g_sounds, g_aims;
static s16 g_sound_id;
static void *g_sound_pos;
static u8 *g_aim_rec;
static PL_WORK *g_aim_pl;
static s32 g_aim_a, g_aim_b, g_aim_c;

static u8 *fake_alloc(void) { return g_shot; }
static void fake_sound(s16 id, void *pos) { g_sounds++; g_sound_id = id; g_sound_pos = pos; }
static void fake_posmove(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) { (void)pos; (void)fix; (void)ang; (void)a; (void)b; (void)c; }
static void fake_aim(u8 *rec, PL_WORK *pl, s32 a, s32 b, s32 c) { g_aims++; g_aim_rec = rec; g_aim_pl = pl; g_aim_a = a; g_aim_b = b; g_aim_c = c; }

static s16 h16(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static s32 w32(const u8 *p) { s32 v; memcpy(&v, p, 4); return v; }

void functest_st1d_Stg_gunner_fire_shot(void) {
    static const s32 modes[] = {0, 1, 2, 3, 4, 6, 0x100, 0x102, -1};
    u8 rec_saved[REC_LEN], shot_saved[SHOT_LEN], pl_saved[sizeof(PL_WORK)];
    unsigned m, nib, none;
    memcpy(rec_saved, ps1ram + REC, REC_LEN);
    memcpy(shot_saved, ps1ram + SHOT, SHOT_LEN);
    memcpy(pl_saved, Player_work, sizeof(pl_saved));
    ft_hook_Pool_take_class60_actor = fake_alloc;
    ft_hook_Sound_queue_command_at = fake_sound;
    ft_hook_Position_add_rotated_offset = fake_posmove;
    ft_hook_Math_aim_at_target_with_lead = fake_aim;
    for (none = 0; none < 2; none++) for (m = 0; m < sizeof(modes) / sizeof(modes[0]); m++) for (nib = 0; nib < 4; nib++) {
        StgRec *rec = (StgRec *)(ps1ram + REC);
        u8 *shot = ps1ram + SHOT;
        s32 mode = modes[m];
        int alt = (mode & 2) != 0;
        unsigned n;
        for (n = 0; n < REC_LEN; n++) ps1ram[REC + n] = (u8)(n * 7 + m);
        for (n = 0; n < SHOT_LEN; n++) shot[n] = (u8)(0xA5 ^ n);
        memset(Player_work, 0, sizeof(pl_saved));
        rec->f03 = (u8)(0x30 | nib);
        rec->f56 = (s16)(0x123 * (m + 1));
        rec->f80 = 0x40000;
        rec->f180[0].vx = 0x111; rec->f180[0].vy = -0x222; rec->f180[0].vz = 0x333;
        rec->f180[1].vx = -0x444; rec->f180[1].vy = 0x555; rec->f180[1].vz = -0x666;
        ps1ram[REC + 0x1DE] = 0; /* PS1-layout: e[6], the St1d_burst_heading_offsets index of the "other mode" arm */
        g_shot = none ? NULL : shot;
        g_sounds = g_aims = 0; g_sound_pos = NULL; g_aim_rec = NULL;
        st1d__Stg_gunner_fire_shot(rec, mode);
        if (none) {
            FT_CHECK(shot[0] == 0xA5 && shot[0xF] == (u8)(0xA5 ^ 0xF)); /* PS1-layout */
            FT_CHECK(g_sounds == 0 && g_aims == 0);
            continue;
        }
        FT_CHECK(shot[0] == 3 && shot[2] == 1 && shot[4] == 0);          /* PS1-layout: kind, +2, +4 */
        FT_CHECK((s8)shot[0xF] == (alt ? 9 : 0x10));                    /* PS1-layout: +0xF, the changed local's store */
        FT_CHECK(g_sounds == (alt ? 0u : 1u));
        if (!alt) FT_CHECK(g_sound_id == 0x1BE && g_sound_pos == (void *)&rec->pos);
        FT_CHECK(h16(shot + 0x14) == (alt ? -0x444 : 0x111));           /* PS1-layout: position x */
        FT_CHECK(h16(shot + 0x16) == (alt ? 0x555 : -0x222)); /* PS1-layout */
        FT_CHECK(h16(shot + 0x18) == (alt ? -0x666 : 0x333)); /* PS1-layout */
        FT_CHECK(w32(shot + 0x1C) == (s32)((u32)(u16)h16(shot + 0x14) << 16)); /* PS1-layout: the 16.16 position */
        FT_CHECK(w32(shot + 0x20) == (s32)((u32)(u16)h16(shot + 0x16) << 16)); /* PS1-layout */
        FT_CHECK(w32(shot + 0x24) == (s32)((u32)(u16)h16(shot + 0x18) << 16)); /* PS1-layout */
        FT_CHECK(g_aims == (alt ? 1u : 0u));
        if (alt) FT_CHECK(g_aim_rec == shot && g_aim_pl == (PL_WORK *)Player_work && g_aim_a == 0x14 && g_aim_b == 0 && g_aim_c == 0xFF);
    }
    ft_hook_Pool_take_class60_actor = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Position_add_rotated_offset = NULL;
    ft_hook_Math_aim_at_target_with_lead = NULL;
    memcpy(ps1ram + REC, rec_saved, REC_LEN);
    memcpy(ps1ram + SHOT, shot_saved, SHOT_LEN);
    memcpy(Player_work, pl_saved, sizeof(pl_saved));
}
