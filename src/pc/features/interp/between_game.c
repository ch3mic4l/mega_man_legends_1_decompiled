/* Sample the OT at frame top, before the bank change and key rotation. */
#include "between.h"
#include "runtime.h"
#include "gamedb.h"

extern GameDB Display_buffers[];
extern u8 Game_work[], Frame_skip_put_env;
extern s32 Frame_prim_bank[], Frame_skip_scene_draw[], Frame_skip_draw_otag[], Camera_position_block[];
extern s16 Camera_view_angles[];

void pc_between_pass(unsigned ticks) {
    static unsigned last;
    GameDB *db = &Display_buffers[g_scratch[0] & 1];
    PcInterpPass pass = {
        .stage = Game_work[0x50], .area = Game_work[0x51],
        .skip_scene_draw = *Frame_skip_scene_draw, .skip_draw_otag = *Frame_skip_draw_otag,
        .skip_put_env = Frame_skip_put_env, .prim_bank = *Frame_prim_bank, .menu = Game_work[0] != 3,
        .display_24bit = db->disp.isrgb24, .full_clear = db->draw.isbg &&
            db->draw.clip.w == 320 && db->draw.clip.h == 240,
        .eye = {Camera_position_block[0], Camera_position_block[1], Camera_position_block[2]},
        .yaw = Camera_view_angles[1], .pitch = Camera_view_angles[0], .vblanks = ticks - last
    };
    last = ticks;
    pc_between_frame(pass);
}
