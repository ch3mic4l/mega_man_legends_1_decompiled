/* Wrong options for tools/pc/optionpairs.py --mutant NAME, which has to find them. Each does its damage beside an option that is right:
 *   alone     the play timer changes a byte of the story flags
 *   together  the same, only where the button pictures are YBAX too: each of the two is right by itself
 *   play      a shot of Run and shoot on the run costs life where Save anywhere is on too. The game's own shots on the run do not: each of the two
 *             is right by itself
 *   memory    Fix flicker, which only draws, changes a byte of the game's memory
 *   names     with control scheme 2.0 a letter of a message stands one line lower: a fifth field of a sprite, which the names of keys never write
 *   room      the graphics device has memory for scale 3 at most (as tests/pc_options_live.c's *room:3): Resolution 8x stays chosen and stored, the
 *             pictures are drawn and shown at 3x
 *   plain     Filter = linear moves the picture in the window (another Scaling) while FSR 1 draws: beside FSR 1 it has to show nothing
 *   sharp     Filter = linear is never drawn (the window keeps the sharp filter): where FSR 1 has nothing to enlarge it has to be seen, and so
 *             it has alone. Without the High resolution renderer every request to the window is made sharp (__wrap_pc_video_set_picture) and
 *             so is the window when it opens (optionpairs_mutant_window): the start-up pictures before the first pass are enlarged too, and
 *             one of them drawn smooth would be a picture that differs. The hook at the opening alone was not enough: the frontend asks for
 *             the option's filter again right after it (frontend.c, start_display_options), and the row passed (MJS 261227-140512-ce09ef).
 *             With the renderer it is made sharp at the first pass, as before: the pictures before it come from memory alone and are not counted
 *   background  Pause in background, which may do nothing in a run of the test (its entry's `same`), shows the picture with another Scaling
 *             from the first pass on: the memory stays as it is, only the pictures differ
 *   halfway   60 FPS draws no picture between two passes: the finished passes still come a vertical blank earlier, so the pictures differ from
 *             those at 30 all the same
 *   focus     with the High resolution renderer the window loses the focus at the second vertical blank of pass 2445, as when another game's window
 *             opens on the same screen: on the route `arrival` Cross goes down at pass 2444 and is let go at 2446, two passes early. The moment is
 *             that of group C1's failure to the vertical blank: a blank earlier or later the memory of pass 2447 is another one (m7-fin20c1a)
 *   pointer   with Upscaler quality off its default the screen's pointer moves at pass 4000, before the title's Options screen opens: nobody's
 *             hand, so the recorder has to leave it out and the row is as ever
 *   mouse     the same, sent as a hand of the route sends it: what the pointer did before the recorder left it out. The Options screen then
 *             names the mouse and the keys, which the tool has to find (m7-fin20c1a, the four "has to show nothing" rows of group C1) */
#include "hooks.h"
#include "pc_hooks.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "user_config.h"
#include "video.h"

#include "../../src/pc/features/options/option_table.h"

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

extern u8 Sce_flag[], Player_work[];

void optionpairs_mutant_sprite(void *sprite);
void optionpairs_mutant_sprite(void *sprite) {
    const char *name = getenv("OPTIONPAIRS_MUTANT");

    if (name != NULL && strcmp(name, "names") == 0 && pc_option(PC_OPT_SCHEME) != 0) ((SPRT *)sprite)->y0++;
}

PcVideo *optionpairs_window(void); /* tools/pc/optionpairs_observer.c */

/* Only linked with --mutant (optionpairs.py, MUTANT_WRAPS). A program without the High resolution renderer never calls it. */
int __real_vkback_set_picture(u32 shown, u32 shrink, char *err, size_t err_size) __attribute__((weak));
int __wrap_vkback_set_picture(u32 shown, u32 shrink, char *err, size_t err_size);
int __wrap_vkback_set_picture(u32 shown, u32 shrink, char *err, size_t err_size) {
    const char *name = getenv("OPTIONPAIRS_MUTANT");
    u32 room = name != NULL && strcmp(name, "room") == 0 ? 3 : 8;

    return __real_vkback_set_picture(shown < room ? shown : room, shown * shrink <= room ? shrink : 1, err, err_size);
}

/* Only linked with --mutant (MUTANT_WRAPS): every caller's request for the window's fit and filter, the frontend's own included. */
void __real_pc_video_set_picture(PcVideo *v, PcUserFit fit, PcUserFilter filter);
void __wrap_pc_video_set_picture(PcVideo *v, PcUserFit fit, PcUserFilter filter);
void __wrap_pc_video_set_picture(PcVideo *v, PcUserFit fit, PcUserFilter filter) {
    const char *name = getenv("OPTIONPAIRS_MUTANT");

    if (name != NULL && strcmp(name, "sharp") == 0 && pc_option(PC_OPT_RENDERER) == 0) filter = PC_USER_FILTER_NEAREST;
    __real_pc_video_set_picture(v, fit, filter);
}

/* Only linked with --mutant (MUTANT_WRAPS): the drawing of one picture between two passes (src/pc/features/interp/between.h). */
bool __real_pc_between_replay(double t);
bool __wrap_pc_between_replay(double t);
bool __wrap_pc_between_replay(double t) {
    const char *name = getenv("OPTIONPAIRS_MUTANT");

    return (name == NULL || strcmp(name, "halfway") != 0) && __real_pc_between_replay(t);
}

/* Called by the recorder when the player's window is open and before a picture is shown (tools/pc/optionpairs_observer.c). */
void optionpairs_mutant_window(PcVideo *v);
void optionpairs_mutant_window(PcVideo *v) {
    const char *name = getenv("OPTIONPAIRS_MUTANT");

    if (name == NULL || strcmp(name, "sharp") != 0 || pc_option(PC_OPT_RENDERER) != 0) return;
    if (pc_option(PC_OPT_FILTER) == PC_USER_FILTER_LINEAR) pc_video_set_picture(v, (PcUserFit)pc_option(PC_OPT_SCALING), PC_USER_FILTER_NEAREST);
}

/* Only linked with --mutant (MUTANT_WRAPS): called once in every vertical blank, before the window's events are read (frontend.c, on_vblank). */
static int focus_in; /* `focus`: the vertical blanks until the focus is lost; 0: none waits */
void __real_pc_render_scale_frame(u32 vblank);
void __wrap_pc_render_scale_frame(u32 vblank);
void __wrap_pc_render_scale_frame(u32 vblank) {
    if (focus_in > 0 && --focus_in == 0) {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        if (!SDL_PushEvent(&e)) abort();
    }
    __real_pc_render_scale_frame(vblank);
}

void optionpairs_mutant(const PcPassEvent *ev);
void optionpairs_mutant(const PcPassEvent *ev) {
    static s32 x, z;
    static int done, drawn, moved;
    PL_WORK *pl = (PL_WORK *)Player_work;
    const char *name = getenv("OPTIONPAIRS_MUTANT");
    int timer = pc_option(PC_OPT_PLAY_TIMER) != 0, ybax = pc_option(PC_OPT_BUTTON_PICTURES) == 1;

    if (name == NULL) return;
    if (!drawn && optionpairs_window() != NULL && pc_option(PC_OPT_FILTER) == PC_USER_FILTER_LINEAR) { /* once: the window takes both anew */
        int fit = pc_option(PC_OPT_SCALING);

        drawn = 1;
        if (strcmp(name, "plain") == 0 && pc_option(PC_OPT_UPSCALER) != 0) pc_video_set_picture(optionpairs_window(), (PcUserFit)((fit + 1) % 3), PC_USER_FILTER_LINEAR);
        if (strcmp(name, "sharp") == 0) pc_video_set_picture(optionpairs_window(), (PcUserFit)fit, PC_USER_FILTER_NEAREST);
    }
    if (!moved && optionpairs_window() != NULL && strcmp(name, "background") == 0 && pc_option(PC_OPT_PAUSE_BACKGROUND)) {
        moved = 1;
        pc_video_set_picture(optionpairs_window(), (PcUserFit)((pc_option(PC_OPT_SCALING) + 1) % 3), (PcUserFilter)pc_option(PC_OPT_FILTER));
    }
    if (ev->pass == 1200 && timer && (strcmp(name, "alone") == 0 || (strcmp(name, "together") == 0 && ybax))) Sce_flag[0xFF] ^= 1;
    if (ev->pass == 1200 && strcmp(name, "memory") == 0 && pc_option(PC_OPT_FIX_FLICKER)) Sce_flag[0xFF] ^= 1;
    if (ev->pass == 2445 && strcmp(name, "focus") == 0 && pc_option(PC_OPT_RENDERER) != 0) focus_in = 2;
    if (ev->pass == 4000 && (strcmp(name, "pointer") == 0 || strcmp(name, "mouse") == 0) && pc_option(PC_OPT_UPSCALER_QUALITY) != 0) {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.xrel = 1.0f;
        if (name[0] == 'm') e.motion.which = 0x4D4D4Cu; /* HAND_ID of tools/pc/optionpairs_observer.c */
        if (SDL_PushEvent(&e) != (name[0] == 'm')) abort(); /* left out, or not */
    }
    if (strcmp(name, "play") == 0 && !done && pc_option(PC_OPT_SAVE_ANYWHERE) && pc_run_can_interact(Player_work) && (pl->pos.x != x || pl->pos.z != z)) {
        pl->life -= 7;
        done = 1;
    }
    x = pl->pos.x;
    z = pl->pos.z;
}
