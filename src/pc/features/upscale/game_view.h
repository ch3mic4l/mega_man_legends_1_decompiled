#ifndef PC_UPSCALE_GAME_VIEW_H
#define PC_UPSCALE_GAME_VIEW_H

#include "jitter.h"
#include "../interp/between.h"
#include "gamedb.h"
#include "runtime.h"
#include "../options/options_menu.h"
#include "../options/options_screen.h"

/* Same frame-top camera and map as between_game.c. Read only in the
 * temporal path. START's dispatch byte selects a page, its substep does
 * not. The fade-in and load screen use opposite signs (Fade_start_task). */
static inline UpscaleView upscale_game_view(UpscaleSize size, unsigned settings) {
    extern GameDB Display_buffers[];
    extern u8 Game_work[], D_800C4C48[];
    extern s32 Camera_position_block[];
    extern s16 Camera_view_angles[], Fade_timer[];
    extern u32 Start_menu_step[];
    unsigned screen = Game_work[0], page = screen == 4 ? Start_menu_step[0] & 255u : 0;
    if (pc_options_screen_up())
        page = 256u + 2u * (unsigned)pc_options_menu_page() + (unsigned)pc_options_menu_sub();
    return (UpscaleView){
        .size=size, .settings=settings, .stage=Game_work[0x50], .area=Game_work[0x51],
        .scene=D_800C4C48[0] ? 1u + D_800C4C48[1] : 0,
        .screen=screen, .page=page, .movie=Display_buffers[g_scratch[0] & 1].disp.isrgb24,
        .loading=Fade_timer[0] < 0, .fading=Fade_timer[0] > 0, .placement=pc_between_camera_reset(),
        .eye={Camera_position_block[0], Camera_position_block[1], Camera_position_block[2]},
        .yaw=Camera_view_angles[1], .pitch=Camera_view_angles[0]
    };
}
#endif
