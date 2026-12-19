/* DATA-OK: test cases and table fixtures derived from the original instruction sequence. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include <string.h>
void st19__St19_choose_direction(StgRec *);
#define REC 0x1e0000u
#define TABLE 0x117b04u
static StgRec *obj;
static PL_WORK *player;
static s32 bearing, probe_result;
static int bearings, probes, new_direction = -1;
static s32 bear(SVECTOR *a, SVECTOR *b) {
    FT_CHECK(a == (SVECTOR *)&obj->pos && b == (SVECTOR *)&player->pos);
    bearings++; return bearing;
}
static s32 probe(u8 *a, u8 *b, SVECTOR *c, VECTOR *d, s32 e) {
    FT_CHECK(a == (u8 *)obj && b == (u8 *)player);
    FT_CHECK(c == (SVECTOR *)((u8 *)obj + 0x30c /* PS1-layout */) && d == (VECTOR *)((u8 *)obj + 0x2f4 /* PS1-layout */));
    FT_CHECK(c->vx == 2 && c->vy == 9 && c->vz == 2 && e == 0x800);
    FT_CHECK(memcmp((u8 *)obj + 0xc4 /* PS1-layout */, &obj->pos, 8) == 0);
    FT_CHECK(memcmp(&player->fC4, &player->pos, 8) == 0);
    probes++;
    if (new_direction >= 0) ((u8 *)obj)[0x367] = new_direction; /* PS1-layout */
    return probe_result;
}
void functest_st19_St19_choose_direction(void) {
    static const s32 angles[] = {-32768, -1, 0, 0x1ff, 0x200, 0x5ff, 0x600, 0x9ff, 0xa00, 0xdff, 0xe00, 32767};
    u8 saved_obj[sizeof(StgRec)], saved_pl[sizeof(PL_WORK)], saved_table[16], expected[sizeof(StgRec)], want_player[sizeof(PL_WORK)];
    FtBearing *old_bear = ft_hook_Bearing_between_svec; FtObjProbe *old_probe = ft_hook_Actor_probe_player_direction;
    unsigned ai, pattern, hit, enabled, i;
    obj = (StgRec *)(ps1ram + REC); player = (PL_WORK *)Player_work;
    memcpy(saved_obj, obj, sizeof saved_obj); memcpy(saved_pl, player, sizeof saved_pl); memcpy(saved_table, ps1ram + TABLE, 16);
    ft_hook_Bearing_between_svec = bear; ft_hook_Actor_probe_player_direction = probe;
    for (ai = 0; ai < sizeof angles / sizeof angles[0]; ai++) for (pattern = 0; pattern < 16; pattern++) for (hit = 0; hit < 4; hit++) for (enabled = 0; enabled < 2; enabled++) {
        int y = (s16)angles[ai], dir, value, fallback = 0;
        memset(obj, 0x35, sizeof *obj); memset(player, 0x42, sizeof(PL_WORK));
        ((u8 *)obj)[0x363] = enabled ? 5 : 1; ((u8 *)obj)[0x367] = 2; /* PS1-layout */
        for (i = 0; i < 4; i++) ps1ram[TABLE + 8 + i] = (pattern & (1u << i)) ? (u8)(20 + i) : 0xff;
        memcpy(expected, obj, sizeof expected); memcpy(want_player, player, sizeof want_player);
        bearing = angles[ai]; probe_result = (hit & 1) | ((hit & 2) << 3); bearings = probes = 0;
        if (enabled) {
            if (((y - 0x600) & 0xfff) < 0x400) dir = 2;
            else if (((y - 0x200) & 0xfff) < 0x400) dir = 1;
            else if (((y + 0x200) & 0xfff) < 0x400) dir = 3;
            else dir = 0;
            value = ps1ram[TABLE + 8 + dir];
            if (value == 0xff) {
                fallback = 1;
                expected[0x30c] = 2; expected[0x30d] = 0; expected[0x30e] = 9; expected[0x30f] = 0; expected[0x310] = 2; expected[0x311] = 0;
                memcpy(expected + 0xc4, expected + 0x14, 8); memcpy(want_player + 0xc4, want_player + 0x14, 8);
                if (ps1ram[TABLE + 8 + (probe_result & 1)] == 0xff) value = ps1ram[TABLE + 10 + ((probe_result & 0x10) >> 4)];
            }
            if (value == 0xff) for (i = 0; i < 4; i++) { value = ps1ram[TABLE + 8 + i]; if (value != 0xff) break; }
            expected[0x44] = 0x7c; expected[0x45] = 0; expected[0x368] = 12; expected[0x369] = 8;
            expected[0x367] = value; expected[9] = 5; expected[0x363] &= 0xfe;
        }
        st19__St19_choose_direction(obj);
        FT_CHECK(memcmp(obj, expected, sizeof expected) == 0);
        FT_CHECK(memcmp(player, want_player, sizeof want_player) == 0);
        FT_CHECK(bearings == (int)enabled && probes == fallback);
    }
    /* The probe can change the direction byte; the next table lookup reloads it. */
    memset(obj, 0, sizeof *obj); memset(player, 0, sizeof(PL_WORK));
    memset(ps1ram + TABLE + 8, 0xff, 8);
    ps1ram[TABLE + 14] = 0x31;
    ((u8 *)obj)[0x363] = 4; ((u8 *)obj)[0x367] = 2; /* PS1-layout */
    bearing = 0; probe_result = 0; new_direction = 3; bearings = probes = 0;
    st19__St19_choose_direction(obj);
    FT_CHECK(bearings == 1 && probes == 1 && ((u8 *)obj)[0x367] == 0x31); /* PS1-layout */
    new_direction = -1;
    ft_hook_Bearing_between_svec = old_bear; ft_hook_Actor_probe_player_direction = old_probe;
    memcpy(obj, saved_obj, sizeof saved_obj); memcpy(player, saved_pl, sizeof saved_pl); memcpy(ps1ram + TABLE, saved_table, 16);
}
