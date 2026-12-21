/* DATA-OK: synthetic records and constants from the assembly. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <string.h>

void st0b__St0b_step_turret_sweep_fire(StgRec *);
extern u8 St0b_turret_turn_steps[8];
extern s16 St0b_turret_shot_offset[3];
static u8 *rec, *shot;
static int turns, allocs, moves, sounds, randoms, alloc_ok;
static s32 aim_result, heading, dx, dy, dz;
static u32 vertex_addr;
static long long random_hook(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (kind == FTG_RAND) { randoms++; return 0x1F; }
    return 0;
}
static s32 turn_hook(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    turns++; vertex_addr = (u32)((u8 *)a - ps1ram); heading = base;
    FT_CHECK((u8 *)b == (u8 *)&((PL_WORK *)Player_work)->pos); FT_CHECK(lim == 0x800);
    return aim_result;
}
static u8 *alloc_hook(void) { allocs++; return alloc_ok ? shot : NULL; }
static void move_hook(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    moves++; FT_CHECK((u8 *)pos == shot + 0x14); FT_CHECK((u8 *)fix == shot + 0x1C);
    FT_CHECK(ang == heading); dx = a; dy = b; dz = c;
}
static void sound_hook(s16 id, void *pos) { sounds++; FT_CHECK(id == 0x145); FT_CHECK((u8 *)pos == shot + 0x14); }
static void wr16(u8 *p, s16 v) { memcpy(p, &v, 2); }
static s16 rd16(u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static s32 rd32(u8 *p) { s32 v; memcpy(&v, p, 4); return v; }
void functest_st0b_St0b_step_turret_sweep_fire(void) {
    u8 save_rec[0x1800], save_shot[0x200], save_player[8], save_tab[8];
    s16 save_a = St0b_turret_shot_offset[0], save_b = St0b_turret_shot_offset[1], save_c = St0b_turret_shot_offset[2];
    u8 *entry; int i, mode;
    rec = ps1ram + 0x150000; shot = ps1ram + 0x151000;
    memcpy(save_rec, rec - 0x800, sizeof save_rec); memcpy(save_shot, shot, sizeof save_shot);
    memcpy(save_player, (u8 *)&((PL_WORK *)Player_work)->pos, 8); memcpy(save_tab, St0b_turret_turn_steps, 8);
    St0b_turret_shot_offset[0] = -2; St0b_turret_shot_offset[1] = 3; St0b_turret_shot_offset[2] = -4;
    ft_gen_hook = random_hook; ft_hook_Bearing_step_yaw = turn_hook; ft_hook_Pool_take_class60_actor = alloc_hook;
    ft_hook_Position_add_rotated_offset = move_hook; ft_hook_Sound_queue_command_at = sound_hook;
    for (i = 0; i < 256; i++) for (mode = 0; mode < 11; mode++) {
        u8 *vertex = rec + 0x180 + (8 - i) * 8;
        s32 want_heading;
        memset(rec - 0x800, 0, 0x1800); memset(shot, 0xA5, 0x200);
        memset((u8 *)&((PL_WORK *)Player_work)->pos, 0, 8);
        rec[0x38E] = (u8)i; wr16(rec + 0x382, 3); wr16(rec + 0x56, 0x100);
        entry = rec + 0x424 + 8 * i; entry[1] = mode == 0 ? 0 : mode == 6 ? 2 : 1; /* PS1-layout: turret entry and vertex fields */
        entry[2] = mode == 1 ? 2 : 0; entry[3] = mode == 2 ? 1 : 0; /* PS1-layout: turret entry and vertex fields */
        wr16(entry + 4 /* PS1-layout */, mode == 3 ? 0x200 : 0); wr16(entry + 6 /* PS1-layout */, 1); /* PS1-layout: turret entry and vertex fields */
        St0b_turret_turn_steps[3] = 0xFE;
        wr16(vertex, -12); wr16(vertex + 2 /* PS1-layout */, -40); wr16(vertex + 4 /* PS1-layout */, 7); wr16(vertex + 6 /* PS1-layout */, 0x321); /* PS1-layout: turret entry and vertex fields */
        wr16(rec + 0x16, 100); wr16((u8 *)&((PL_WORK *)Player_work)->pos.y, -100);
        want_heading = (rd16(rec + 0x56) + 1 + 0x800) & 0xFFF;
        turns = allocs = moves = sounds = randoms = 0;
        aim_result = mode == 4 ? 0 : mode == 7 ? 0x7F : mode == 8 ? 0x80 :
                     mode == 9 ? -0x20 : mode == 10 ? -0x21 : -0x9F;
        alloc_ok = mode != 5 && mode != 10;
        st0b__St0b_step_turret_sweep_fire((StgRec *)rec);
        if (mode == 0) { FT_CHECK(randoms == 1); FT_CHECK(entry[1] == 1); FT_CHECK(entry[2] == 0); FT_CHECK(entry[3] == 0x2E); FT_CHECK(rd16(entry + 6 /* PS1-layout */) == -2); } /* PS1-layout: turret entry and vertex fields */
        if (mode == 1) FT_CHECK(entry[2] == 1); /* PS1-layout: turret entry and vertex fields */
        if (mode == 2) FT_CHECK(entry[3] == 0); /* PS1-layout: turret entry and vertex fields */
        if (mode == 3) FT_CHECK(entry[1] == 0); /* PS1-layout: turret entry and vertex fields */
        FT_CHECK(turns == (mode == 1 || mode == 4 || mode == 5 || mode >= 7));
        FT_CHECK(allocs == (mode == 5 || mode == 10));
        FT_CHECK(moves == 0 && sounds == 0);
        if (mode == 1 || mode == 4 || mode == 5 || mode >= 7) { FT_CHECK(vertex_addr == (u32)(vertex - ps1ram)); FT_CHECK(heading == want_heading); FT_CHECK(rd16(entry + 4 /* PS1-layout */) == 1); } /* PS1-layout: turret entry and vertex fields */
    }
    /* A successful allocation: copy all eight position bytes, fixed-point values and pitch parameters. */
    memset(rec, 0, 0x1000); memset(shot, 0xA5, 0x200); memset((u8 *)&((PL_WORK *)Player_work)->pos, 0, 8);
    entry = rec + 0x424; entry[1] = 1; wr16(entry + 6 /* PS1-layout */, 1); wr16(rec + 0x56, 0x100); /* PS1-layout: turret entry and vertex fields */
    wr16(rec + 0x1C0, -12); wr16(rec + 0x1C2, -40); wr16(rec + 0x1C4, 7); wr16(rec + 0x1C6, 0x321);
    wr16(rec + 0x16, 100); wr16((u8 *)&((PL_WORK *)Player_work)->pos.y, -100);
    turns = allocs = moves = sounds = 0; aim_result = -0x9F; alloc_ok = 1;
    st0b__St0b_step_turret_sweep_fire((StgRec *)rec);
    FT_CHECK(turns == 1 && allocs == 1 && moves == 1 && sounds == 1);
    FT_CHECK(entry[2] == 20 && shot[0] == 3 && shot[2] == 6 && shot[3] == 0x80); /* PS1-layout: turret entry and vertex fields */
    FT_CHECK(memcmp(shot + 0x14, rec + 0x1C0, 8) == 0);
    FT_CHECK(rd32(shot + 0x1C) == -12 * 65536 && rd32(shot + 0x20) == -40 * 65536 && rd32(shot + 0x24) == 7 * 65536);
    FT_CHECK(rd16(shot + 0x64) == 0x901 && rd32(shot + 0x9C) == 0 && rd32(shot + 0xA0) == 10);
    FT_CHECK(dx == -32 && dy == 48 && dz == -64);
    ft_gen_hook = NULL; ft_hook_Bearing_step_yaw = NULL; ft_hook_Pool_take_class60_actor = NULL; ft_hook_Position_add_rotated_offset = NULL; ft_hook_Sound_queue_command_at = NULL;
    memcpy(rec - 0x800, save_rec, sizeof save_rec); memcpy(shot, save_shot, sizeof save_shot);
    memcpy((u8 *)&((PL_WORK *)Player_work)->pos, save_player, 8); memcpy(St0b_turret_turn_steps, save_tab, 8);
    St0b_turret_shot_offset[0] = save_a; St0b_turret_shot_offset[1] = save_b; St0b_turret_shot_offset[2] = save_c;
}
