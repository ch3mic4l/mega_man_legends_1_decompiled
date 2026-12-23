/* Included in pc_main.c in an isolated replay build only. Sample fresh
 * clicks without changing the route, then take over for the boss trials. */
#include "cornerrec.h"
#include "gamehelpers.h"
#include "../src/pc/sdl/pad_sdl.h"

static void probe_click(int button, int down) {
    SDL_Event e = {0};
    e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.button = button;
    e.button.down = down;
    pc_pad_sdl_handle_event(&e);
}

static void probe_scheme(int modern) {
    if (pc_option_set(PC_OPT_SCHEME, modern)) abort();
    pc_option_moment(PC_OPTION_ON_CLOSE);
    if (pc_option(PC_OPT_SCHEME) != modern) abort();
}

static void probe_pass(int pass) {
    const char *start = getenv("SCHEME_START");
    if (!start) return;
    int first = atoi(start), msg = 0, ask = 0, wait = 0, name = 0, list = 0;
    PL_WORK *pl = (PL_WORK *)Player_work;
    /* Stage 5's ranked trial result (St05_step_message_35, step 1).
     * Inject the real message in a scripted pause on a separate replay.
     * Keep the real window interpreter, controller and player flags. */
    if (pass == 828 && getenv("SCHEME_NAME")) {
        FILE *f = fopen("extract/us/arc/ST05_00C.BIN/chunk_0013.bin", "rb");
        if (!f || !(pl->fBD & 0x40)) abort();
        Moji_work_stop_all();
        if (fread(PS1_P(u8, STAGE_MSG_DATA), 1, 16384, f) != 16384) abort();
        fclose(f);
        Moji_set_text_param(0);
        if (!Moji_start_stage_message(0, 2)) abort();
    }
    if (pass == 1) {
        static PcUserConfig defaults;
        if (!first) strcpy(defaults.keyboard[12], "A"); /* Triangle displaces Left in 2.0 */
        pc_bindings_start(&defaults, "probe");
        SDL_Event focus = {0};
        focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
        pc_pad_sdl_handle_event(&focus);
    }
    if (getenv("SCHEME_DOOR")) {
        /* Scripted pad drives the route. Sample a single SDL down through
         * the entire transition, without feeding it back into navigation. */
        if (pass == first) {
            probe_scheme(1);
            probe_click(SDL_BUTTON_LEFT, 1);
        }
        if (pass >= first)
            printf("DOOR %d %d %d %d\n", pass, Game_stage, Game_work[0], pc_pad_sdl_mask());
        return;
    }
    for (int i = 0; i < 5; i++) {
        MojiSlot *slot = &Moji_work[i];
        if (!(slot->flags & (1u << 31))) continue;
        msg++;
        ask |= !!(slot->flags & 0x800);
        if (!slot->w6C) continue;
        int op = MOJI_SCRIPT_CMD(slot)->op;
        wait |= op == 0x9F;
        name |= op == 0xCE && (slot->flags & 0x1000000);
        if (op == 0x97 || op == 0xEA || op == 0xE8 || op == 0xEC || op == 0xE4)
            list = op;
    }
    if (!first || (pass >= 57000 && pass < first)) {
        int layout = Game_work[0x54], clicks[3];
        for (int mode = 0; mode < 3; mode++) {
            Game_work[0x54] = mode == 2;
            probe_scheme(mode != 0);
            probe_click(SDL_BUTTON_LEFT, 1);
            clicks[mode] = pc_pad_sdl_mask();
            probe_click(SDL_BUTTON_LEFT, 0);
            if (!first) {
                /* Sample without driving the scripted route. The fresh left click
                 * tells whether play or the menu owns these events. */
                SDL_Event key = {0};
                key.type = SDL_EVENT_KEY_DOWN;
                key.key.scancode = mode ? SDL_SCANCODE_E : SDL_SCANCODE_LEFT;
                key.key.down = true;
                pc_pad_sdl_handle_event(&key);
                probe_click(SDL_BUTTON_RIGHT, 1);
                unsigned got = pc_pad_sdl_mask();
                unsigned want = mode == 2 && clicks[mode] == 32768 ? 0x400 : 0x80;
                if (mode) want |= 0x300;
                if (got != want) {
                    fprintf(stderr, "pair pass %d mode %d got %04x expected %04x\n", pass, mode, got, want);
                    abort();
                }
                probe_click(SDL_BUTTON_RIGHT, 0);
                key.type = SDL_EVENT_KEY_UP;
                key.key.down = false;
                pc_pad_sdl_handle_event(&key);
            }
        }
        Game_work[0x54] = layout;
        probe_scheme(0);
        printf("CLICK %d %d %d %d %d %d %d %d %d %d %d %d %d\n", pass, Game_stage,
               Game_work[0], Game_work[1], msg, ask, wait, name, list, pl->fBD,
               clicks[0], clicks[1], clicks[2]);
    } else if (pass >= first) {
        if (pass == first) {
            int layout = atoi(getenv("SCHEME_LAYOUT"));
            Game_work[0x54] = layout;
            Actor_pad_masks_load((CornerRec *)pl, layout);
            probe_scheme(1);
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
