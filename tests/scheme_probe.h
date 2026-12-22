/* Included in pc_main.c in an isolated replay build only. Sample fresh
 * clicks without changing the route, then take over for the boss trials. */
#include "cornerrec.h"
#include "../src/pc/sdl/pad_sdl.h"

static void probe_click(int button, int down) {
    SDL_Event e = {0};
    e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.button = button;
    e.button.down = down;
    pc_pad_sdl_handle_event(&e);
}

static void probe_pass(int pass) {
    const char *start = getenv("SCHEME_START");
    if (!start) return;
    int first = atoi(start), msg = 0, ask = 0, wait = 0, name = 0, list = 0;
    PL_WORK *pl = (PL_WORK *)Player_work;
    if (pass == 1) {
        SDL_Event focus = {0};
        focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
        pc_pad_sdl_handle_event(&focus);
    }
    for (int i = 0; i < 5; i++) {
        MojiSlot *slot = &Moji_work[i];
        if (!(slot->flags & (1u << 31))) continue;
        msg++;
        ask |= !!(slot->flags & 0x800);
        if (!slot->w6C) continue;
        int op = MOJI_SCRIPT_CMD(slot)->op;
        wait |= op == 0x9F;
        name |= op == 0xCE;
        list |= op == 0xE8 || op == 0xDD || op == 0xB7;
    }
    if (!first) {
        int layout = Game_work[0x54], clicks[3];
        for (int mode = 0; mode < 3; mode++) {
            Game_work[0x54] = mode == 2;
            change_scheme(0, mode != 0);
            probe_click(SDL_BUTTON_LEFT, 1);
            clicks[mode] = pc_pad_sdl_mask();
            probe_click(SDL_BUTTON_LEFT, 0);
        }
        Game_work[0x54] = layout;
        change_scheme(1, 0);
        printf("CLICK %d %d %d %d %d %d %d %d %d %d %d %d %d\n", pass, Game_stage,
               Game_work[0], Game_work[1], msg, ask, wait, name, list, pl->fBD,
               clicks[0], clicks[1], clicks[2]);
    } else if (pass >= first) {
        if (pass == first) {
            int layout = atoi(getenv("SCHEME_LAYOUT"));
            Game_work[0x54] = layout;
            Actor_pad_masks_load((CornerRec *)pl, layout);
            change_scheme(0, 1);
            probe_click(SDL_BUTTON_LEFT, 1);
            probe_click(SDL_BUTTON_RIGHT, 1);
            SDL_Event key = {0};
            key.type = SDL_EVENT_KEY_DOWN;
            key.key.scancode = SDL_SCANCODE_A;
            key.key.down = true;
            pc_pad_sdl_handle_event(&key);
        }
        SDL_Event motion = {0};
        motion.type = SDL_EVENT_MOUSE_MOTION;
        motion.motion.xrel = pass % 2 ? 2 : -2;
        motion.motion.yrel = 1;
        pc_pad_sdl_handle_event(&motion);
        u16 pad = pc_pad_sdl_mask();
        pc_pad_set_mask(pad);
        printf("HOLD %d %d %d %d %d %d %d %d %d %d %d %d\n", pass, Game_stage, msg, ask,
               pl->fBD, pad, pc_input_look_x(), pl->f174 & 128, pl->f174 & 2,
               pl->btn_side_left, pl->pos.x, pl->pos.z);
    }
}
