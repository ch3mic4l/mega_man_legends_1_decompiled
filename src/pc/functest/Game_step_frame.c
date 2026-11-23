/* DATA-OK: synthetic RAM. Equivalence test of Game_step_frame (MATCHING since
 * m7-cgen2a). The assembly calls 24 routines in order, then
 * links word zero of a 4096-word ordering table behind display-buffer +0x80.
 * Its two stores preserve each destination's high byte. The last callee
 * changes both selectors: the production code must load them after the call.
 * All doubles forward to their real function outside this fixture. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "runtime.h"
#include <string.h>

void __real_Game_format_play_time(void);
void __real_Actor_step_pool_C0(void);
void __real_Player_step_input(void);
void __real_Actor_pools_update_distances(void);
void __real_Hud_step(void);
void __real_Actor_step_pool_40(void);
void __real_Actor_step_pool_60(void);
void __real_Effect_step_stage_pool(void);
void __real_Actor_step_pool_E0(void);
void __real_Contact_run_queue(void);
void __real_Player_records_update(void);
void __real_Actor_step_pool_10(void);
void __real_Effect_step_main_pool(void);
void __real_Camera_scene_step(void);
void __real_Nearobj_collide_pairs(void);
void __real_Stage_idx_drain_break_cells(void);
void __real_Map_step_stage_marker(void);
void __real_Scene_draw_step(void);
void __real_Backdrop_draw_layers(void);
void __real_Actor_draw_all(void);
void Game_step_frame(void);
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_sp[PS1_SCRATCH_SIZE];
static u32 seed = 0x15DB4, next_db;
static u8 next_buffer;
static int active, next_call;

static u32 random_word(void) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed;
}
static u32 read_word(u32 address) {
    u32 value;
    memcpy(&value, expected + address, 4);
    return value;
}
static void write_word(u32 address, u32 value) {
    memcpy(expected + address, &value, 4);
}
static void call(int number) {
    FT_CHECK(next_call++ == number);
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    if (number == 23) {
        memcpy(ps1ram + 0x98934, &next_db, 4); /* PS1-layout */
        write_word(0x98934, next_db);
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) = next_buffer;
    }
}
int ft_game_frame_call(unsigned number) {
    if (!active) return 0;
    call(number);
    return 1;
}
void __wrap_Game_format_play_time(void) {
    if (!ft_game_frame_call(1)) __real_Game_format_play_time();
}
void Actor_step_pool_C0(void) {
    if (!ft_game_frame_call(2)) __real_Actor_step_pool_C0();
}
void __wrap_Player_step_input(void) {
    if (!ft_game_frame_call(3)) __real_Player_step_input();
}
void __wrap_Actor_pools_update_distances(void) {
    if (!ft_game_frame_call(4)) __real_Actor_pools_update_distances();
}
void __wrap_Hud_step(void) {
    if (!ft_game_frame_call(5)) __real_Hud_step();
}
void Actor_step_pool_40(void) {
    if (!ft_game_frame_call(6)) __real_Actor_step_pool_40();
}
void Actor_step_pool_60(void) {
    if (!ft_game_frame_call(8)) __real_Actor_step_pool_60();
}
void Effect_step_stage_pool(void) {
    if (!ft_game_frame_call(9)) __real_Effect_step_stage_pool();
}
void Actor_step_pool_E0(void) {
    if (!ft_game_frame_call(10)) __real_Actor_step_pool_E0();
}
void __wrap_Contact_run_queue(void) {
    if (!ft_game_frame_call(11)) __real_Contact_run_queue();
}
void __wrap_Player_records_update(void) {
    if (!ft_game_frame_call(12)) __real_Player_records_update();
}
void Actor_step_pool_10(void) {
    if (!ft_game_frame_call(13)) __real_Actor_step_pool_10();
}
void Effect_step_main_pool(void) {
    if (!ft_game_frame_call(14)) __real_Effect_step_main_pool();
}
void __wrap_Camera_scene_step(void) {
    if (!ft_game_frame_call(15)) __real_Camera_scene_step();
}
void __wrap_Nearobj_collide_pairs(void) {
    if (!ft_game_frame_call(16)) __real_Nearobj_collide_pairs();
}
void __wrap_Stage_idx_drain_break_cells(void) {
    if (!ft_game_frame_call(17)) __real_Stage_idx_drain_break_cells();
}
void __wrap_Map_step_stage_marker(void) {
    if (!ft_game_frame_call(18)) __real_Map_step_stage_marker();
}
void __wrap_Scene_draw_step(void) {
    if (!ft_game_frame_call(19)) __real_Scene_draw_step();
}
void __wrap_Backdrop_draw_layers(void) {
    if (!ft_game_frame_call(20)) __real_Backdrop_draw_layers();
}
void __wrap_Actor_draw_all(void) {
    if (!ft_game_frame_call(21)) __real_Actor_draw_all();
}
static void run(u32 db, u8 buffer) {
    u32 table = 0xA4D40u + 0x4000u * buffer;
    u32 slot = (db & 0x1FFFFFu) + 0x80u;
    u32 head, link;
    next_db = db; next_buffer = buffer; next_call = 0;
    memcpy(expected, ps1ram, PS1_RAM_SIZE);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = (u8)(1 - buffer);
    active = 1;
    Game_step_frame();
    active = 0;
    FT_CHECK(next_call == 24);
    /* The assembly's first store can alias the word loaded by its second. */
    head = read_word(table); link = read_word(slot);
    write_word(table, (head & (~(u32)PSX_TAG_ADDR_MASK)) | (link & PSX_TAG_ADDR_MASK));
    link = read_word(slot);
    write_word(slot, (link & (~(u32)PSX_TAG_ADDR_MASK)) | ((PS1_KSEG0_BASE + table + 0x3FFCu) & PSX_TAG_ADDR_MASK));
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    FT_CHECK(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == buffer);
}

void functest_Game_step_frame(void) {
    unsigned i, b, alias;
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_sp, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(saved_sp));
    for (i = 0; i < PS1_RAM_SIZE; i++) ps1ram[i] = (u8)random_word();
    for (i = 0; i < 96; i++) {
        for (b = 0; b < 2; b++) {
            u32 table = 0xA4D40u + b * 0x4000u;
            u32 fresh = random_word(), second = random_word();
            memcpy(ps1ram + table, &fresh, 4);
            memcpy(ps1ram + 0x150080, &second, 4);
            for (alias = 0; alias < 2; alias++) {
                u32 prefix = alias == 0 ? PS1_KSEG0_BASE : PS1_KSEG1_BASE;
                run(prefix + 0x150000u, (u8)b);
                run(prefix + table - 0x80u, (u8)b);
            }
        }
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)), saved_sp, sizeof(saved_sp));
}
