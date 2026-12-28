#ifndef PC_UPSCALE_GAME_VIEW_H
#define PC_UPSCALE_GAME_VIEW_H

#include "jitter.h"
#include "../interp/between.h"
#include "gamedb.h"
#include "runtime.h"
#include "taskrec.h"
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
    extern s32 Card_screen_state[];
    unsigned screen = Game_work[0], page = screen == 4 ? Start_menu_step[0] & 255u : 0;
    /* Title_continue_step and Support_data_talk_step both open the card
     * pages. Only read the support overlay during its live steps (4,5).
     * Support_state_block is the first byte of the screen handler record
     * in config/symbols.us.ovl.support.txt. */
    unsigned title = (u8)Title_task_rec.b.state;
    if (screen == 5 && (Game_work[1] == 4 || Game_work[1] == 5)) {
        const u8 *support = &ps1ram[0x1dc208];
        /* PS1-layout: support[0] handler, support[1] step within the handler. */
        page = 512u + support[0];
        if (support[0] == 4 && support[1] == 4)
            page = 768u + (Card_screen_state[0] & 255u);
    }
    if (title == 5 && (Title_task_rec.b.sub == 2 || Title_task_rec.b.sub == 3))
        page = 1024u + (Card_screen_state[0] & 255u);
    page |= title << 16;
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
