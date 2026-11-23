/* DATA-OK: synthetic RAM. The assembly calls six routines in order, then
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

void Title_update_scene_frame(void);
/* Shared frame callees dispatch only while the game-frame fixture is active. */
int ft_game_frame_call(unsigned number);
void __real_Stack_switch_scratchpad(void);
void __real_Title_step_scene_objects(u8 *arg);
void __real_Actor_step_pool_20(void);
void __real_Camera_aim_at_target(s32 *eye, s32 *target);
void __real_Stack_restore_scratchpad(void);
void __real_Model_draw_jointed_pools(void);

static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_sp[PS1_SCRATCH_SIZE];
static u32 seed = 0x137D4, next_db;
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
    if (number == 5) {
        memcpy(ps1ram + 0x98934, &next_db, 4); /* PS1-layout */
        write_word(0x98934, next_db);
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) = next_buffer;
    }
}
void Stack_switch_scratchpad(void) {
    if (ft_game_frame_call(0)) return;
    if (!active) { __real_Stack_switch_scratchpad(); return; }
    call(0);
}
void __wrap_Title_step_scene_objects(u8 *arg) {
    if (!active) { __real_Title_step_scene_objects(arg); return; }
    FT_CHECK(PS1_A(arg) == (PS1_KSEG0_BASE | 0x098AA8u)); call(1);
}
void Actor_step_pool_20(void) {
    if (ft_game_frame_call(7)) return;
    if (!active) { __real_Actor_step_pool_20(); return; }
    call(2);
}
void __wrap_Camera_aim_at_target(s32 *eye, s32 *target) {
    if (!active) { __real_Camera_aim_at_target(eye, target); return; }
    FT_CHECK(PS1_A(eye) == (PS1_KSEG0_BASE | 0x0979DCu));
    FT_CHECK(PS1_A(target) == (PS1_KSEG0_BASE | 0x0979ECu)); call(3);
}
void Stack_restore_scratchpad(void) {
    if (ft_game_frame_call(22)) return;
    if (!active) { __real_Stack_restore_scratchpad(); return; }
    call(4);
}
void __wrap_Model_draw_jointed_pools(void) {
    if (ft_game_frame_call(23)) return;
    if (!active) { __real_Model_draw_jointed_pools(); return; }
    call(5);
}

static void run(u32 db, u8 buffer) {
    u32 table = 0xA4D40u + 0x4000u * buffer;
    u32 slot = (db & 0x1FFFFFu) + 0x80u;
    u32 head, link;
    next_db = db; next_buffer = buffer; next_call = 0;
    memcpy(expected, ps1ram, PS1_RAM_SIZE);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = (u8)(1 - buffer);
    active = 1;
    Title_update_scene_frame();
    active = 0;
    FT_CHECK(next_call == 6);
    /* The assembly's first store can alias the word loaded by its second. */
    head = read_word(table); link = read_word(slot);
    write_word(table, (head & (~(u32)PSX_TAG_ADDR_MASK)) | (link & PSX_TAG_ADDR_MASK));
    link = read_word(slot);
    write_word(slot, (link & (~(u32)PSX_TAG_ADDR_MASK)) | ((PS1_KSEG0_BASE + table + 0x3FFCu) & PSX_TAG_ADDR_MASK));
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    FT_CHECK(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == buffer);
}

void functest_Title_update_scene_frame(void) {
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
