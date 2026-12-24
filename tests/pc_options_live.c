/* Linked into the real game by tests/test_options_live.py: a player at the keyboard of `pc_game --play` with a window (SDL's dummy one). It waits for
 * what the game shows, not for pass numbers, so the same script works whatever the options do to the game's timing.
 *
 * LIVE is the script, words with blanks between them; a key is SDL's name for it, with _ for a blank, and A+B are two keys at once:
 *     KEY         down for 4 passes, then 12 without a key          KEY:N       down for N passes, then 2 without
 *     .N          N passes without a key                            ?STATE      until the game is there
 *     STATE~KEY   KEY every 16 passes until the game is there; KEY,KEY takes turns
 *                                                                   @N~KEY:P    KEY in 4 passes of 8, for P passes
 *     =NAME       prints a `mark` line                              !NAME       LIVE_SHOTS/NAME.png: the next picture in the window
 *     +KEY        down until the word -                             -           lets go of every key
 *     *support    asks for the support car's menu as the stage objects do (as --support-at)
 *     *pad        plugs a gamepad in; from here on the keys' buttons are pressed on it
 *     *down *up   the left mouse button, whatever the keys do meanwhile
 *     *look:X,Y   moves the mouse                               *stick:X,Y  puts the gamepad's right stick there
 *     *size:W,H   gives the window that size                    *room:N     the graphics device has memory for scale N at most from now on
 *     *lose       the graphics device fails                    *lost       the window's part of it fails, and cannot be started again
 *     *blur *focus  the window loses the keyboard, and has it again
 * With LIVE_CRASH set the graphics driver takes the program down when it is started; with LIVE_NO_WINDOW the window cannot be shown through it.
 * Each press that changes a row of the Graphics page prints a `took` line; with LIVE_QUIET set the menu plays no sound for it.
 * A state that does not come in LIMIT passes ends the run with exit code 7. The states are in there(). */
#include "../features/options/option_table.h"
#include "../features/options/options_menu.h"
#include "../features/renderer_opt.h"
#include "../features/steady_models.h"
#include "../gpu/vk/vk_backend.h"
#include "../gpu/vk/present.h"
#include "../features/aim/aim.h"
#include "../features/input/input.h"
#include "clock.h"
#include "gpu_select.h"
#include "gpu_soft.h"
#include "hooks.h"
#include "mojislot.h"
#include "pad.h"
#include "plwork.h"
#include "png.h"
#include "taskrec.h"
#include "video.h"
#include <SDL3/SDL.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIMIT 9000

extern u8 ps1ram[], Game_work[], D_800C4C48[];
extern s8 Game_stage;
extern MojiSlot Moji_work[];
extern u32 Pad_layout_message[], Start_menu_step[];
extern s32 D_80098AB4[]; /* the title task's record at +0xC: the menu's cursor */

static char *words[6000];
static int count, at, left, pause_left, began = -1, at_title = 1, text_moves;
static SDL_Scancode down[4];
static SDL_Joystick *pad;
static char shot[64], overlay[2048];
static PcInputScreen owner;
static u32 room = 8;

static int window_up(void) {
    int i;

    for (i = 0; i < 5; i++) {
        if (Moji_work[i].flags >> 31) return 1;
    }
    return 0;
}

static int options_up(void) {
    return (Moji_work[0].flags >> 31) != 0 && Moji_work[0].w48 == (s32)Pad_layout_message[0];
}

static int there(const char *state) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int free = Game_work[0] == 3 && !at_title && D_800C4C48[0] == 0 && (pl->f00 & pl->f06 & 1);

    if (strcmp(state, "title") == 0) return at_title && Title_task_rec.b.state == 4 && !options_up();
    if (strcmp(state, "options") == 0) return options_up();
    if (strcmp(state, "closed") == 0) return !options_up();
    if (strcmp(state, "game") == 0) return !at_title;
    if (strcmp(state, "scene") == 0) return !at_title && Game_work[0] == 3 && D_800C4C48[0] != 0;
    if (strcmp(state, "text") == 0) return !at_title && Game_work[0] == 3 && window_up();
    if (strcmp(state, "free") == 0) return free;
    if (strcmp(state, "play") == 0) return free && !window_up();
    if (strcmp(state, "menu") == 0) return Game_work[0] == 4 && window_up() && !options_up();
    if (strcmp(state, "reset") == 0) return at_title;
    if (strncmp(state, "stage", 5) == 0) return free && Game_stage == atoi(state + 5);
    if (strncmp(state, "main", 4) == 0) return !at_title && Game_work[0] == atoi(state + 4);
    fprintf(stderr, "live: no state %s\n", state);
    exit(8);
}

/* The pad's button for a key of the default bindings; the two triggers are axes. */
static void pad_key(SDL_Scancode code, bool pressed) {
    static const struct {
        SDL_Scancode key;
        int button;
    } buttons[] = {{SDL_SCANCODE_RETURN, SDL_GAMEPAD_BUTTON_START}, {SDL_SCANCODE_RSHIFT, SDL_GAMEPAD_BUTTON_BACK},
                   {SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH},      {SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST},
                   {SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH},      {SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST},
                   {SDL_SCANCODE_Q, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}, {SDL_SCANCODE_W, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
                   {SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},   {SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                   {SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT}, {SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT}};
    size_t i;

    if (code == SDL_SCANCODE_1 || code == SDL_SCANCODE_2) {
        SDL_SetJoystickVirtualAxis(pad, code == SDL_SCANCODE_1 ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, pressed ? 32767 : -32768);
        return;
    }
    for (i = 0; i < SDL_arraysize(buttons); i++) {
        if (buttons[i].key == code) {
            SDL_SetJoystickVirtualButton(pad, buttons[i].button, pressed);
            return;
        }
    }
    fprintf(stderr, "live: no button for %s\n", SDL_GetScancodeName(code));
    exit(8);
}

static void plug(void) {
    SDL_VirtualJoystickDesc desc;

    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.name = "test pad";
    pad = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&desc));
    if (pad == NULL) {
        fprintf(stderr, "live: no gamepad: %s\n", SDL_GetError());
        exit(9);
    }
    pad_key(SDL_SCANCODE_1, false);
    pad_key(SDL_SCANCODE_2, false);
}

static void key(SDL_Scancode code, bool pressed) {
    SDL_Event e;

    if (pad != NULL) {
        pad_key(code, pressed);
        return;
    }
    memset(&e, 0, sizeof(e));
    e.type = pressed ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode = code;
    e.key.down = pressed;
    if (!SDL_PushEvent(&e)) exit(9);
}

static void release(void) {
    int i;

    for (i = 0; i < 4 && down[i] != SDL_SCANCODE_UNKNOWN; i++) key(down[i], false);
    memset(down, 0, sizeof(down));
}

static void press(const char *keys) {
    char text[64], *name;
    int n = 0;

    snprintf(text, sizeof(text), "%s", keys);
    for (name = strtok(text, "+"); name != NULL && n < 4; name = strtok(NULL, "+")) {
        for (char *c = name; *c != '\0'; c++) if (*c == '_') *c = ' ';
        down[n] = SDL_GetScancodeFromName(name);
        if (down[n] == SDL_SCANCODE_UNKNOWN) {
            fprintf(stderr, "live: no key %s\n", name);
            exit(8);
        }
        key(down[n++], true);
    }
}

/* Sums the font page's cells of the four face buttons and the four shoulder buttons, or everything else on that texture page. */
static u32 font(int buttons) {
    u32 h = 2166136261u;
    int x, y;

    for (y = 256; y < 512; y++) {
        for (x = 960; x < 1024; x++) {
            if ((y >= 304 && y < 316 && x < 984) == buttons) h = (h ^ gpu_soft_vram()[y * 1024 + x]) * 16777619u;
        }
    }
    return h;
}

static void say(const char *kind, const char *name) {
    static const PcOptionId ids[] = {PC_OPT_BUTTON_PICTURES, PC_OPT_RUN_AND_SHOOT, PC_OPT_FAST_LOADING, PC_OPT_SAVE_ANYWHERE,
                                     PC_OPT_PLAY_TIMER,      PC_OPT_SKIP_CUTSCENES, PC_OPT_MASH_TEXT,
                                     PC_OPT_SCHEME,          PC_OPT_MOUSE_SENSITIVITY, PC_OPT_STICK_SENSITIVITY, PC_OPT_INVERT_STICK};
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    char options[SDL_arraysize(ids) + 1];
    size_t i;
    SDL_Window **windows = SDL_GetWindows(NULL);
    int w = 0, h = 0;

    if (windows != NULL && windows[0] != NULL) SDL_GetWindowSizeInPixels(windows[0], &w, &h);
    SDL_free(windows);

    for (i = 0; i < SDL_arraysize(ids); i++) options[i] = (char)('0' + pc_option(ids[i]));
    options[i] = '\0';

    printf("%s %s pass=%u vblank=%u main=%d stage=%d scene=%d/%02x title=%d step=%08x text=%d moves=%d x=%d z=%d options=%s "
           "yaw=%d pitch=%d act=%d fire=%02x pad=%04x owner=%d cells=%08x font=%08x renderer=%d/%d resolution=%d/%d scale=%d smooth=%d/%u steady=%d/%d/%d flicker=%d fsr=%d window=%dx%d overlay=[%s]\n", kind, name,
           pc_hooks_frames_completed() + 1, pc_clock_vblanks(), Game_work[0], Game_stage, D_800C4C48[0], D_800C4C48[1], Title_task_rec.b.state,
           Start_menu_step[0], window_up(), text_moves, pl->pos.x, pl->pos.z, options, pl->rot.y, pc_aim_pitch(), pl->f09, pl->f174, pc_pad_mask(), owner, font(1), font(0),
           pc_option(PC_OPT_RENDERER), pc_option_stored(PC_OPT_RENDERER), pc_option(PC_OPT_RESOLUTION), pc_option_stored(PC_OPT_RESOLUTION),
           pc_render_scale_now(), pc_option(PC_OPT_SMOOTH_EDGES), (unsigned)gpu_select_shrink(),
           pc_option(PC_OPT_STEADY_MODELS), pc_option_stored(PC_OPT_STEADY_MODELS), pc_steady_models_active(), pc_option(PC_OPT_FIX_FLICKER), pc_option(PC_OPT_UPSCALER), w, h, overlay);
    fflush(stdout);
}

static void mouse(const char *word) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    if (sscanf(word, "*look:%f,%f", &e.motion.xrel, &e.motion.yrel) == 2) {
        e.type = SDL_EVENT_MOUSE_MOTION;
    } else {
        e.type = word[1] == 'd' ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.down = word[1] == 'd';
    }
    if (!SDL_PushEvent(&e)) exit(9);
}

/* One word a pass at most; 1: it is done. */
static int step(char *word) {
    char *tail;
    int first = began < 0;

    if (first) began = 0;
    began++;
    if (word[0] == '=') {
        say("mark", word + 1);
        return 1;
    }
    if (word[0] == '!') {
        if (first) snprintf(shot, sizeof(shot), "%s", word + 1);
        return shot[0] == '\0';
    }
    if (word[0] == '.') return began > atoi(word + 1);
    if (word[0] == '+') {
        release();
        press(word + 1);
        return 1;
    }
    if (strcmp(word, "*support") == 0) {
        if (Game_work[0] != 3) exit(8);
        Game_work[0x81] = 1; /* PS1-layout: the game record's request byte (support_at.c) */
        return 1;
    }
    if (strncmp(word, "*size:", 6) == 0) {
        SDL_Window **windows = SDL_GetWindows(NULL);
        int w, h;

        if (sscanf(word, "*size:%d,%d", &w, &h) != 2 || windows == NULL || windows[0] == NULL || !SDL_SetWindowSize(windows[0], w, h)) exit(8);
        SDL_free(windows);
        return 1;
    }
    if (strncmp(word, "*room:", 6) == 0) {
        room = (u32)atoi(word + 6);
        return 1;
    }
    if (strcmp(word, "*lose") == 0) {
        vkback_inject_failure("the device was lost (test)");
        return 1;
    }
    if (strcmp(word, "*lost") == 0) {
        vkpresent_test_faults(VKPRESENT_FAULT_DEVICE_LOST | VKPRESENT_FAULT_OPEN);
        return 1;
    }
    if (strcmp(word, "*blur") == 0 || strcmp(word, "*focus") == 0) {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = word[1] == 'b' ? SDL_EVENT_WINDOW_FOCUS_LOST : SDL_EVENT_WINDOW_FOCUS_GAINED;
        if (!SDL_PushEvent(&e)) exit(9);
        return 1;
    }
    if (strcmp(word, "*pad") == 0) {
        plug();
        return 1;
    }
    if (strcmp(word, "*down") == 0 || strcmp(word, "*up") == 0 || strncmp(word, "*look:", 6) == 0) {
        mouse(word);
        return 1;
    }
    if (strncmp(word, "*stick:", 7) == 0) {
        int x, y;

        if (pad == NULL || sscanf(word, "*stick:%d,%d", &x, &y) != 2) exit(8);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, (Sint16)x);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, (Sint16)y);
        return 1;
    }
    if (word[0] == '-') {
        release();
        return 1;
    }
    if (word[0] == '@') {
        char text[64];
        int passes;

        if (sscanf(word, "@8~%63[^:]:%d", text, &passes) != 2) exit(8);
        if (began % 8 == 1) press(text);
        if (began % 8 == 5) release();
        return began >= passes;
    }
    if ((tail = strchr(word, '~')) != NULL || word[0] == '?') {
        char state[32];

        snprintf(state, sizeof(state), "%.*s", tail != NULL ? (int)(tail - word) : 31, word[0] == '?' ? word + 1 : word);
        if (there(state)) {
            release();
            return 1;
        }
        if (began > LIMIT) {
            say("stuck", word);
            exit(7);
        }
        if (tail != NULL && began % 16 == 1) {
            char keys[64], *second;

            snprintf(keys, sizeof(keys), "%s", tail + 1);
            if ((second = strchr(keys, ',')) != NULL) *second++ = '\0';
            press(second != NULL && began / 16 % 2 == 1 ? second : keys);
        }
        if (tail != NULL && began % 16 == 5) release();
        return 0;
    }
    if (first) {
        char keys[64];

        tail = strchr(word, ':');
        snprintf(keys, sizeof(keys), "%.*s", tail != NULL ? (int)(tail - word) : 63, word);
        left = tail != NULL ? atoi(tail + 1) : 4;
        pause_left = tail != NULL ? 2 : 12;
        press(keys);
    }
    if (left > 0) {
        left--;
        return 0;
    }
    release();
    return pause_left-- == 0;
}

void __real_pc_hook_frame(void);
void __wrap_pc_hook_frame(void) {
    static int was_main = -1, was_scene = -1;
    static s32 was_text[5];
    int scene, i;

    if (words[0] == NULL) {
        char *text = strdup(getenv("LIVE"));
        SDL_Event e;

        for (text = strtok(text, " \n"); text != NULL; text = strtok(NULL, " \n")) {
            if (count == (int)SDL_arraysize(words)) exit(8);
            words[count++] = text;
        }
        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
        if (count == 0 || !SDL_PushEvent(&e)) exit(9);
    }
    __real_pc_hook_frame();
    if (Title_task_rec.b.state < 4) at_title = 1;       /* the title and its demos; 4 is its menu, 5 Continue, 6 Options */
    else if (Game_work[0] == 1) at_title = 0;
    for (i = 0; i < 5; i++) {
        text_moves += Moji_work[i].flags >> 31 && Moji_work[i].w6C != was_text[i];
        was_text[i] = Moji_work[i].w6C;
    }
    scene = D_800C4C48[0] != 0 ? D_800C4C48[1] : -1;
    if (Game_work[0] != was_main || scene != was_scene) say("state", at < count ? words[at] : "-");
    was_main = Game_work[0];
    was_scene = scene;
    while (at < count && step(words[at])) {
        char kind = words[at++][0];

        began = -1;
        if (kind != '=') break;
    }
    if (at == count) {
        say("mark", "end");
        exit(0);
    }
}

/* Who owns the input: PC_INPUT_PLAY, _TEXT or _MENU. */
void __real_pc_input_set_screen(PcInputScreen now);
void __wrap_pc_input_set_screen(PcInputScreen now) {
    owner = now;
    __real_pc_input_set_screen(now);
}

/* The menu's answer to a press: a change on the Graphics page (not a turn of the page) is told, and silent with LIVE_QUIET. */
PcOptionsCue __real_pc_options_menu_pass(u16 held, u16 pressed);
PcOptionsCue __wrap_pc_options_menu_pass(u16 held, u16 pressed) {
    int page = pc_options_menu_page(), row = pc_options_menu_row();
    PcOptionsCue cue = __real_pc_options_menu_pass(held, pressed);

    if (cue != PC_OPTIONS_CUE_CHANGE || pc_options_menu_page() != page || row < 0 || pc_option_row((PcOptionId)row)->page != PC_OPTION_GRAPHICS) return cue;
    printf("took pass=%u %s\n", pc_hooks_frames_completed() + 1, pc_option_row((PcOptionId)row)->key);
    fflush(stdout);
    return getenv("LIVE_QUIET") != NULL ? PC_OPTIONS_CUE_NONE : cue;
}

/* As fast as the machine can. */
PcVideo *__real_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n);
PcVideo *__wrap_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n) {
    (void)pace;
    if (getenv("LIVE_SHOTS") != NULL) pc_video_keep_shown(1);
    return __real_pc_video_open_player(scale, 0, config, fullscreen, err, n);
}

void __real_pc_video_set_overlay(PcVideo *v, const PcOverlay *o);
void __wrap_pc_video_set_overlay(PcVideo *v, const PcOverlay *o) {
    size_t n = 0;
    int i;

    overlay[0] = '\0';
    for (i = 0; o != NULL && i < o->count && n < sizeof(overlay) - 1; i++) {
        if (o->item[i].look.text[0] != '\0') n += (size_t)snprintf(overlay + n, sizeof(overlay) - n, "%s|", o->item[i].look.text);
    }
    __real_pc_video_set_overlay(v, o);
}

static void picture(const char *name, const u8 *rgb, u32 w, u32 h) {
    char path[512];
    FILE *f;

    snprintf(path, sizeof(path), "%s/%s.png", getenv("LIVE_SHOTS"), name);
    if ((f = fopen(path, "wb")) == NULL || pc_png_write_rgb(f, rgb, w, h) != 0) exit(9);
    fclose(f);
}

/* The Vulkan presenter's window; the other one's is below. */
int __real_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n);
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    int result = __real_pc_video_present(v, rgb, w, h, err, n);
    u32 ww, wh, i;
    const u8 *shown = shot[0] != '\0' ? pc_video_shown(v, &ww, &wh) : NULL;

    if (shown != NULL) {
        u8 *three = malloc((size_t)ww * wh * 3);

        if (three == NULL) exit(9);
        for (i = 0; i < ww * wh; i++) memcpy(three + i * 3, shown + i * 4, 3);
        picture(shot, three, ww, wh);
        free(three);
        shot[0] = '\0';
    }
    return result;
}

/* As the renderer does without room: first without the larger picture of "Smooth edges", then smaller. */
int __real_vkback_set_picture(u32 scale, u32 shrink, char *why, size_t why_size);
int __wrap_vkback_set_picture(u32 scale, u32 shrink, char *why, size_t why_size) {
    return __real_vkback_set_picture(scale < room ? scale : room, scale * shrink <= room ? shrink : 1, why, why_size);
}

/* The driver takes the program down (LIVE_CRASH), as a broken one does. */
int __real_vkback_start(u32 scale, char *why, size_t why_size);
int __wrap_vkback_start(u32 scale, char *why, size_t why_size) {
    if (getenv("LIVE_CRASH") != NULL) raise(SIGKILL);
    if (getenv("LIVE_NO_WINDOW") != NULL) vkpresent_test_faults(VKPRESENT_FAULT_OPEN);
    return __real_vkback_start(scale, why, why_size);
}

bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (shot[0] != '\0') {
        const char *folder = getenv("LIVE_SHOTS");
        SDL_RendererLogicalPresentation mode;
        SDL_Surface *s, *rgb;
        int w, h;

        SDL_GetRenderLogicalPresentation(r, &w, &h, &mode);
        SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        s = SDL_RenderReadPixels(r, NULL);
        SDL_SetRenderLogicalPresentation(r, w, h, mode);
        rgb = s != NULL ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGB24) : NULL;
        if (rgb == NULL) exit(9);
        if (rgb->pitch != rgb->w * 3) exit(9);
        if (folder != NULL) picture(shot, rgb->pixels, (u32)rgb->w, (u32)rgb->h);
        SDL_DestroySurface(rgb);
        SDL_DestroySurface(s);
        shot[0] = '\0';
    }
    return __real_SDL_RenderPresent(r);
}
