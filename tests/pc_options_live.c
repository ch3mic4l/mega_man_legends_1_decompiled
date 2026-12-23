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
 * A state that does not come in LIMIT passes ends the run with exit code 7. The states are in there(). */
#include "../features/options/option_table.h"
#include "clock.h"
#include "gpu_soft.h"
#include "hooks.h"
#include "mojislot.h"
#include "plwork.h"
#include "png.h"
#include "taskrec.h"
#include "video.h"
#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIMIT 9000

extern u8 ps1ram[], Game_work[], D_800C4C48[];
extern s8 Game_stage;
extern MojiSlot Moji_work[];
extern u32 Pad_layout_message[], Start_menu_step[];
extern s32 D_80098AB4[]; /* the title task's record at +0xC: the menu's cursor */

static char *words[400];
static int count, at, left, pause_left, began = -1, at_title = 1, text_moves;
static SDL_Scancode down[4];
static char shot[64], overlay[512];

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

static void key(SDL_Scancode code, bool pressed) {
    SDL_Event e;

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

/* Sums the font page's cells of the four face buttons, L and R: the game's own shapes or the option's pictures. */
static u32 cells(void) {
    u32 h = 2166136261u;
    int x, y;

    for (y = 304; y < 316; y++) {
        for (x = 960; x < 984; x++) h = (h ^ gpu_soft_vram()[y * 1024 + x]) * 16777619u;
    }
    return h;
}

static void say(const char *kind, const char *name) {
    static const PcOptionId ids[] = {PC_OPT_BUTTON_PICTURES, PC_OPT_RUN_AND_SHOOT, PC_OPT_FAST_LOADING, PC_OPT_SAVE_ANYWHERE,
                                     PC_OPT_PLAY_TIMER,      PC_OPT_SKIP_CUTSCENES, PC_OPT_MASH_TEXT};
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    char options[8];
    size_t i;

    for (i = 0; i < 7; i++) options[i] = (char)('0' + pc_option(ids[i]));
    options[i] = '\0';

    printf("%s %s pass=%u vblank=%u main=%d stage=%d scene=%d/%02x title=%d step=%08x text=%d moves=%d x=%d z=%d options=%s "
           "cells=%08x overlay=[%s]\n", kind, name,
           pc_hooks_frames_completed() + 1, pc_clock_vblanks(), Game_work[0], Game_stage, D_800C4C48[0], D_800C4C48[1], Title_task_rec.b.state,
           Start_menu_step[0], window_up(), text_moves, pl->pos.x, pl->pos.z, options, cells(), overlay);
    fflush(stdout);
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
        press(word + 1);
        return 1;
    }
    if (strcmp(word, "*support") == 0) {
        if (Game_work[0] != 3) exit(8);
        Game_work[0x81] = 1; /* PS1-layout: the game record's request byte (support_at.c) */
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
    if (Title_task_rec.b.state != 4) at_title = 1;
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

/* As fast as the machine can. */
PcVideo *__real_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n);
PcVideo *__wrap_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t n) {
    (void)pace;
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

bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (shot[0] != '\0') {
        const char *folder = getenv("LIVE_SHOTS");
        SDL_RendererLogicalPresentation mode;
        SDL_Surface *s, *rgb;
        char path[512];
        FILE *f;
        int w, h;

        SDL_GetRenderLogicalPresentation(r, &w, &h, &mode);
        SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        s = SDL_RenderReadPixels(r, NULL);
        SDL_SetRenderLogicalPresentation(r, w, h, mode);
        rgb = s != NULL ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGB24) : NULL;
        if (rgb == NULL) exit(9);
        if (folder != NULL) {
            snprintf(path, sizeof(path), "%s/%s.png", folder, shot);
            if ((f = fopen(path, "wb")) == NULL) exit(9);
            if (rgb->pitch != rgb->w * 3 || pc_png_write_rgb(f, rgb->pixels, (u32)rgb->w, (u32)rgb->h) != 0) exit(9);
            fclose(f);
        }
        SDL_DestroySurface(rgb);
        SDL_DestroySurface(s);
        shot[0] = '\0';
    }
    return __real_SDL_RenderPresent(r);
}
