/* The recorder of tools/pc/optionpairs.py, linked into the unchanged game program (docs/pc-port/options-together.md, "Options together"). At every top of the
 * frame loop it writes one line with the hashes of the game's memory and the state line; it reads and never writes (the names of keys in a message are judged apart, below). Three things differ from
 * a player's run, the same in every run of the tool: the window does not wait for real time, the play timer counts the game's own clock, and the
 * window is not 4:3 (a player can pull it so), or Scaling would show nothing. OPTIONPAIRS_HANDS is a route's file of what the player does at the
 * keyboard, the mouse and the right stick, which no press file can say (config/pc_options_routes.yaml, `hands`). */
#include "clock.h"
#include "hooks.h"
#include "jev_foe.h"
#include "jev_link.h"
#include "kernel.h"
#include "psyq/libgpu.h"
#include "runtime.h"
#include "video.h"

#include "../../src/pc/features/aim/aim.h"
#include "../../src/pc/features/options/option_table.h"
#include "../../src/pc/features/render_scale.h"
#include "../../src/pc/gpu/gpu_select.h"
#include "../../src/pc/features/skip/skip.h"

#include <SDL3/SDL.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PICTURE_EVERY 31 /* a picture read back in so many (an odd number: both display buffers come up) */

extern u8 Sce_flag[], Stage_choice_words[]; /* what a save keeps of the story: the flags and the stages' piece states */
extern u8 Player_work[], Game_work[]; /* the player's record; the game's (items, money, what a save keeps of it) */
extern u32 Start_menu_step[]; /* its first byte: the page of the START screen */
extern u8 D_8009F108[], Pool_class40_records[]; /* the enemies and other actors of the stage, and the big ones: as jev_link.c reads them */
extern u32 Pool_class20_in_use, Pool_class40_in_use;
#define SCE_FLAG_BYTES 0x100
#define PLAYER_BYTES 0x5F4
#define GAME_BYTES 0x210
#define PLAYER_YAW 0x56 /* s16, 4096 a turn */
#define PLAYER_POS 0x14 /* three s16: x, y, z (include/playerpos.h) */
#define GAME_FRAMES 0xC /* Game_play_frames, a u32: the play timer runs on in a wait */
#define STAGE_CHOICE_BYTES 0xE00

void optionpairs_mutant(const PcPassEvent *ev) __attribute__((weak)); /* tests/data/optionpairs_mutant.c */
void optionpairs_mutant_window(PcVideo *v) __attribute__((weak));     /* the same file: the window is open, no picture was shown yet */

static FILE *out;
static uint64_t pictures_hash = 1;
static unsigned presents, pictures, passes;
static int shown_w, shown_h;
static bool filtered; /* nobody_there is in force */
static unsigned left_out; /* and what it left out */
static unsigned between; /* pictures of the window between two passes of the game (60 FPS), as the presenter says of each it showed */
static unsigned watch_from = 1, watch_to, raw_from = 1, raw_to; /* OPTIONPAIRS_WATCH (watch_picture) */
static PcVideo *window;         /* the player's window, for what it says of a picture it showed */
static unsigned told[7], held[7], held_at; /* the last S line; the picture now in the window, whose line waits for what the program calls it */
static int told_any, held_any, grows_now;
static uint64_t place_hash[2] = {1, 1}; /* the pictures hashed, apart: [1] those whose place in the window was larger in both directions */
static unsigned place_pictures[2];
#define WINDOW_W 960            /* the test's window: not 4:3 (above) */
#define WINDOW_H 500

static uint64_t hash(const void *p, size_t size, uint64_t h) {
    const u8 *b = p;

    for (; size >= 8; size -= 8, b += 8) {
        uint64_t w;

        memcpy(&w, b, 8);
        h = (h ^ w) * 0x9E3779B97F4A7C15u;
        h ^= h >> 32;
    }
    for (; size > 0; size--) h = (h ^ *b++) * 0x100000001B3u;
    return h;
}

/* The names of keys in a message (src/pc/features/key_names.c; with a keyboard, in every row) are written into the game's own sprites, in its memory:
 * another place, piece of the font page and width. For each word of those sprites: what the game wrote, and what the names made of it. Only
 * these four fields may be theirs; the memory is judged with them as the game wrote them (as tests/pc_options_live.c does). */
enum { RAM_WORDS = PS1_RAM_SIZE / 4 };
static u32 games[RAM_WORDS], named_word[RAM_WORDS], unnamed_ram[RAM_WORDS];
static u8 sprite_word[RAM_WORDS];
static unsigned long long put_back;

void optionpairs_mutant_sprite(void *sprite) __attribute__((weak)); /* tests/data/optionpairs_mutant.c */

void __real_pc_hook_key_name(void *slot, void *sprite);
void __wrap_pc_hook_key_name(void *slot, void *sprite) {
    static struct { SPRT *at, game; } message[4096];
    static size_t count;

    if (sprite != NULL) {
        if (count == SDL_arraysize(message)) {
            fprintf(stderr, "optionpairs: a message of more than %zu sprites\n", count);
            _Exit(3);
        }
        message[count].at = sprite;
        message[count++].game = *(SPRT *)sprite;
    }
    __real_pc_hook_key_name(slot, sprite);
    if (sprite != NULL) {
        if (optionpairs_mutant_sprite) optionpairs_mutant_sprite(sprite);
        return;
    }
    for (size_t i = 0; i < count; i++) { /* the message is whole: the names are in its last line too */
        SPRT now = message[i].game;
        size_t at = (size_t)((u8 *)message[i].at - ps1ram), word = at / 4;

        if (at % 4 != 0 || word > RAM_WORDS - sizeof(now) / 4) {
            fprintf(stderr, "optionpairs: a sprite of a message outside the game's memory\n");
            _Exit(3);
        }
        now.x0 = message[i].at->x0;
        now.u0 = message[i].at->u0;
        now.v0 = message[i].at->v0;
        now.w = message[i].at->w;
        memcpy(&games[word], &message[i].game, sizeof(now));
        memcpy(&named_word[word], &now, sizeof(now));
        memset(&sprite_word[word], 1, sizeof(now) / 4);
    }
    count = 0;
}

/* The game's memory with those sprites as the game wrote them. A word that something has written since is judged as it is. */
static const u8 *unnamed(void) {
    memcpy(unnamed_ram, ps1ram, sizeof(unnamed_ram));
    for (size_t i = 0; i < RAM_WORDS; i++) {
        if (sprite_word[i] && unnamed_ram[i] == named_word[i] && games[i] != named_word[i]) {
            unnamed_ram[i] = games[i];
            put_back++;
        }
    }
    return (const u8 *)unnamed_ram;
}

/* Is this one of the moments of `marks` ("cd:N+K cd:N+K ...")? */
static int marked(const PcPassEvent *ev, const char *marks) {
    const char *at;
    char mark[40];
    size_t n = (size_t)snprintf(mark, sizeof(mark), "cd:%u+%u", ev->cd, ev->since);

    for (at = marks; at != NULL && (at = strstr(at, mark)) != NULL; at += n) {
        if ((at == marks || at[-1] == ' ') && (at[n] == ' ' || at[n] == '\0')) return 1;
    }
    return 0;
}

static void bytes(const char *name, const u8 *b, unsigned size) {
    fprintf(out, "B %s ", name);
    for (unsigned i = 0; i < size; i++) fprintf(out, "%02x", b[i]);
    fputc('\n', out);
}

/* OPTIONPAIRS_BYTES="cd:N+K" (optionpairs.py --bytes): the memory the `ram` hash is made from, at that moment's first pass, in OPTIONPAIRS_LOG.ram. */
static void keep_memory(void) {
    static bool kept;
    char path[1024];
    FILE *f;

    if (kept) return;
    kept = true;
    snprintf(path, sizeof(path), "%s.ram", getenv("OPTIONPAIRS_LOG"));
    if ((f = fopen(path, "wx")) == NULL || fwrite(unnamed(), 1, PS1_RAM_SIZE, f) != PS1_RAM_SIZE || fclose(f) != 0) {
        fprintf(stderr, "optionpairs: the memory cannot be written: %s\n", path);
        _Exit(3);
    }
}

/* --- the player's hands: SDL's own events, at the same moments in every run --- */
#define HANDS 64
static struct Hand {
    unsigned cd, since, passes; /* the first pass of that moment; how long a key, button or stick is held */
    char what[8], name[16];
    int x, y, began;            /* x,y: of look and stick; tap: down for x passes of every y. began: the pass it went down, 0 not yet, -1 let go */
    unsigned at;                /* that pass, kept */
    int after;                  /* 1: `since` counts from the pass at which the hand above it began, wherever the disc is by then */
} hands[HANDS];
static int hand_count;
static SDL_Joystick *stick;

#define HAND_ID 0x4D4D4Cu /* `which` of an event that a hand of the route sent (nobody_there) */

static void push(SDL_Event *e) {
    if (e->type == SDL_EVENT_KEY_DOWN || e->type == SDL_EVENT_KEY_UP) e->key.which = HAND_ID;
    else if (e->type == SDL_EVENT_MOUSE_MOTION) e->motion.which = HAND_ID;
    else if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN || e->type == SDL_EVENT_MOUSE_BUTTON_UP) e->button.which = HAND_ID;
    if (!SDL_PushEvent(e)) {
        fprintf(stderr, "optionpairs: no event: %s\n", SDL_GetError());
        _Exit(3);
    }
}

void Stage_pickup_spray(void *pos, u32 spec); /* src/main/stage_fx.c */

static void hand(const struct Hand *h, int down) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    if (strcmp(h->what, "spray") == 0) {
        /* `spray SPEC,DX`: not a hand of the player, but what a fight leaves: the game's own spray of drops, DX units beside the player, at the
         * top of the moment's first pass, as pc_game --drop-spray makes one at a pass (src/pc/features/long_drops.c). It draws rand() as any
         * spray does, the same in every run of the route. */
        const s16 *pos = (const s16 *)(Player_work + PLAYER_POS);
        s16 at[4] = {(s16)(pos[0] + h->y), pos[1], pos[2], 0};

        if (down) Stage_pickup_spray(at, (u32)h->x);
        return;
    }
    if (strcmp(h->what, "key") == 0 || strcmp(h->what, "tap") == 0) {
        e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.scancode = SDL_GetScancodeFromName(h->name);
        e.key.down = down;
        push(&e);
    } else if (strcmp(h->what, "click") == 0) {
        e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.down = down;
        push(&e);
    } else if (strcmp(h->what, "look") == 0 && down) {
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.xrel = (float)h->x;
        e.motion.yrel = (float)h->y;
        push(&e);
    } else if (strcmp(h->what, "stick") == 0) {
        SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_RIGHTX, (Sint16)(down ? h->x : 0));
        SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_RIGHTY, (Sint16)(down ? h->y : 0));
    }
}

static void read_hands(void) {
    const char *path = getenv("OPTIONPAIRS_HANDS");
    char line[256], *at;
    FILE *f;
    int sticks = 0;
    SDL_Event e;

    if (path == NULL) return;
    if ((f = fopen(path, "r")) == NULL) goto bad;
    while (fgets(line, sizeof(line), f) != NULL) {
        struct Hand *h = &hands[hand_count];

        if (line[0] == '#' || line[0] == '\n') continue;
        if (hand_count == HANDS) goto bad;
        h->after = line[0] == '+' && hand_count > 0;
        if (h->after ? sscanf(line, "+%u %7s %15s %u", &h->since, h->what, h->name, &h->passes) != 4
                     : sscanf(line, "cd:%u+%u %7s %15s %u", &h->cd, &h->since, h->what, h->name, &h->passes) != 5) goto bad;
        if (h->passes == 0) goto bad;
        if (strcmp(h->what, "turn") == 0) {
            if (sscanf(h->name, "%d", &h->x) != 1 || h->x < 0 || h->x > 4095) goto bad;
        } else if (strcmp(h->what, "look") == 0 || strcmp(h->what, "stick") == 0) {
            if (sscanf(h->name, "%d,%d", &h->x, &h->y) != 2) goto bad;
            sticks += h->what[0] == 's';
        } else if (strcmp(h->what, "spray") == 0) { /* SPEC (hex),DX */
            if (sscanf(h->name, "%x,%d", (unsigned *)&h->x, &h->y) != 2 || h->y < -4096 || h->y > 4096) goto bad;
        } else if (strcmp(h->what, "tap") == 0) { /* KEY,DOWN/EVERY */
            if ((at = strchr(h->name, ',')) == NULL || sscanf(at, ",%d/%d", &h->x, &h->y) != 2 || h->x < 1 || h->x >= h->y) goto bad;
            *at = '\0';
            if (SDL_GetScancodeFromName(h->name) == SDL_SCANCODE_UNKNOWN) goto bad;
        } else if (strcmp(h->what, "key") == 0 ? SDL_GetScancodeFromName(h->name) == SDL_SCANCODE_UNKNOWN : strcmp(h->what, "click") != 0) {
            goto bad;
        }
        hand_count++;
    }
    fclose(f);
    if (sticks) {
        SDL_VirtualJoystickDesc desc;

        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        desc.name = "test pad";
        if ((stick = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&desc))) == NULL) goto bad;
        SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
        SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    }
    memset(&e, 0, sizeof(e));
    e.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    push(&e);
    return;
bad:
    fprintf(stderr, "optionpairs: OPTIONPAIRS_HANDS: not a file of hands: %s\n", path);
    _Exit(3);
}

/* `turn YAW`: a player who looks where he is going. Every fourth pass (a look is felt two passes later) the mouse is moved by what is still
 * missing, in counts that the last move measured: so it gets there with any sensitivity. Where the mouse turns nobody this does nothing, and the
 * route's own turn button has to do it. */
static void turn(const struct Hand *h, unsigned pass) {
    static int from, sent;
    static float gain; /* units a count */
    int yaw = *(const s16 *)(Player_work + PLAYER_YAW), left = ((h->x - yaw + 2048) & 4095) - 2048;
    int moved = ((yaw - from + 2048) & 4095) - 2048;
    SDL_Event e;

    if (pass == h->at) {
        sent = 0;
        gain = 0.0f;
    }
    if ((pass - h->at) % 4 != 0) return;
    if (sent != 0 && moved != 0) gain = (float)moved / (float)sent;
    sent = left == 0 ? 0 : gain != 0.0f ? (int)SDL_lroundf((float)left / gain) : left > 0 ? 40 : -40;
    from = yaw;
    if (sent == 0) return;
    memset(&e, 0, sizeof(e));
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.xrel = (float)sent;
    push(&e);
}

/* Each moment is taken once, at its first pass; `look` moves the mouse on each of its passes. The tool
 * counts the lines: a hand whose moment never came is a finding. */
static void move_hands(const PcPassEvent *ev) {
    for (int i = 0; i < hand_count; i++) {
        struct Hand *h = &hands[i];

        int turns = strcmp(h->what, "turn") == 0;
        int now = h->after ? h[-1].began != 0 && ev->pass == h[-1].at + h->since : ev->cd == h->cd && ev->since == h->since;

        if (h->began == 0 && now) {
            h->at = ev->pass;
            h->began = (int)ev->pass;
            hand(h, 1);
            if (turns) turn(h, ev->pass);
            printf("optionpairs: hand %d %s %s at pass=%u\n", i + 1, h->what, h->name, ev->pass);
        } else if (h->began > 0 && ev->pass >= (unsigned)h->began + h->passes) {
            h->began = -1;
            hand(h, 0);
            if (turns && (*(const s16 *)(Player_work + PLAYER_YAW) & 4095) != h->x) printf("optionpairs: hand %d never got there\n", i + 1);
        } else if (h->began > 0 && turns) {
            turn(h, ev->pass);
        } else if (h->began > 0 && h->what[0] == 'l') {
            hand(h, 1);
        } else if (h->began > 0 && h->what[0] == 't') {
            int turn = (int)(ev->pass - h->at) % h->y;

            if (turn == 0 || turn == h->x) hand(h, turn == 0);
        }
    }
}

/* How a picture came to the window, one line whenever one of the seven numbers is another one than at the picture before (so also a change in
 * the middle of a run): the scale it was shown at straight from the High resolution renderer (0: from memory, at the original size), how
 * many times larger "Smooth edges" had it drawn, the picture's size before the window's filters, the size of its place in the window, and
 * 1 if the frame loop then called it a picture of the game (pc_render_scale_shown; 0: the start-up text, a black picture, a film's frame,
 * a picture a menu showed in between). The line of a picture is written when the next one comes, or the end: only then is the last known.
 * The tool holds the row against these (the Resolution really shown; whether FSR 1 had anything to enlarge), not against what was asked. */
PcVideo *optionpairs_window(void); /* for tests/data/optionpairs_mutant.c */
PcVideo *optionpairs_window(void) {
    return window;
}

static void tell(unsigned game) {
    if (!held_any) return;
    held_any = 0;
    held[6] = game;
    if (told_any && memcmp(held, told, sizeof(held)) == 0) return;
    memcpy(told, held, sizeof(held));
    told_any = 1;
    fprintf(out, "S %u %u %u %u %u %u %u %u\n", held_at, held[0], held[1], held[2], held[3], held[4], held[5], held[6]);
}

static void shown_as(unsigned direct, unsigned in_w, unsigned in_h, unsigned out_w, unsigned out_h) {
    unsigned now[7] = {direct, gpu_select_shrink(), in_w, in_h, out_w, out_h, 0};

    grows_now = out_w > in_w && out_h > in_h;
    if (out == NULL) return; /* before the first pass there is no record yet */
    tell(0);                 /* the picture before this one was not called the game's */
    memcpy(held, now, sizeof(now));
    held_at = presents;
    held_any = 1;
}

/* The frame loop's own word for the picture it has just shown (frontend.c, after pc_video_present): a picture of the game, with what the
 * window says it was shown at. A call without a picture of the window before it (the window left the picture out) says nothing. */
void __real_pc_render_scale_shown(u32 direct);
void __wrap_pc_render_scale_shown(u32 direct) {
    if (out != NULL && held_any) {
        if (held[0] != direct) {
            fprintf(stderr, "optionpairs: the game's picture is called one at scale %u, and the window showed it at %u\n", (unsigned)direct, held[0]);
            exit(3);
        }
        tell(1);
    }
    __real_pc_render_scale_shown(direct);
}

/* Without the focus the game lets go of every key and reads no mouse (pad_sdl.c, input.c): a run that loses it is not the route's any more. The
 * tool refuses one that does so between its first pass and its last. */
static bool SDLCALL focus_watch(void *data, SDL_Event *event) {
    (void)data;
    if (event->type == SDL_EVENT_WINDOW_FOCUS_LOST) printf("optionpairs: focus lost at pass=%u\n", passes);
    return true;
}

/* The window of a card run is on a real (hidden) screen, whose pointer stands somewhere in it: a window that opens, is resized or placed gives it a
 * mouse motion that no hand made, at another moment in every run. The game then takes the mouse for the device in use and names keys and mouse
 * buttons in place of the controller's (src/pc/features/input/glyph_input.c), as it should: the Options screen was one of two pictures by chance
 * (m7-fin20c1a: "upscaler_quality=quality has to show nothing ... and does"). Nobody is at that screen, so only what a hand of the route sent
 * comes through; the rest is counted, and the tool refuses a run that does not say how many. */
static bool SDLCALL nobody_there(void *data, SDL_Event *event) {
    Uint32 from;

    (void)data;
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: from = event->key.which; break;
    case SDL_EVENT_MOUSE_MOTION: from = event->motion.which; break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: from = event->button.which; break;
    case SDL_EVENT_MOUSE_WHEEL: from = event->wheel.which; break;
    default: return true;
    }
    if (from == HAND_ID) return true;
    left_out++;
    return false;
}

/* A run that ends any other way than through exit() has no E line, and the tool refuses it. */
static void finish(void) {
    tell(0);
    for (int i = 0; i < PC_OPT_COUNT; i++) { /* the options again, as they are in force at the end: one that follows the window is not at pass 1 */
        char stored[32] = "-", used[32] = "-";

        pc_option_name((PcOptionId)i, pc_option_stored((PcOptionId)i), stored, sizeof(stored));
        pc_option_name((PcOptionId)i, pc_option((PcOptionId)i), used, sizeof(used));
        fprintf(out, "Q %s %s %s\n", pc_option_row((PcOptionId)i)->key, stored, used);
    }
    fprintf(out, "H %016" PRIx64 " %u %016" PRIx64 " %u\n", place_hash[1], place_pictures[1], place_hash[0], place_pictures[0]);
    fprintf(out, "E %u %u %u %016" PRIx64 " %llu\n", passes, presents, pictures, pictures_hash, put_back); /* the last: words of sprites put back, all passes */
    printf("optionpairs: %u pictures in between\n", between);
    if (filtered) printf("optionpairs: %u events of a mouse or keyboard that no hand of the route moved left out\n", left_out);
    if (ferror(out) || fclose(out) != 0) {
        fprintf(stderr, "optionpairs: the record cannot be written\n");
        _Exit(3);
    }
}

/* OPTIONPAIRS_OFF=1 (the tool sets it beside --list-options, which prints a player's defaults): one line per option with the value that is
 * 1.0's behaviour, the one a row of the test starts from, before the program's own output. */
__attribute__((constructor)) static void say_off(void) {
    if (getenv("OPTIONPAIRS_OFF") == NULL) return;
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        char off[32] = "-";

        pc_option_name((PcOptionId)i, pc_option_row((PcOptionId)i)->off, off, sizeof(off));
        printf("optionpairs: off %s %s\n", pc_option_row((PcOptionId)i)->key, off);
    }
    fflush(stdout);
}

static void start(void) {
    const char *path = getenv("OPTIONPAIRS_LOG");

    if (path == NULL || (out = fopen(path, "wx")) == NULL) {
        fprintf(stderr, "optionpairs: no new OPTIONPAIRS_LOG file\n");
        _Exit(3);
    }
    for (int i = 0; i < PC_OPT_COUNT; i++) { /* what the program made of the settings file */
        char stored[32] = "-", used[32] = "-";

        pc_option_name((PcOptionId)i, pc_option_stored((PcOptionId)i), stored, sizeof(stored));
        pc_option_name((PcOptionId)i, pc_option((PcOptionId)i), used, sizeof(used));
        fprintf(out, "O %s %s %s\n", pc_option_row((PcOptionId)i)->key, stored, used);
    }
    if (getenv("OPTIONPAIRS_WATCH") != NULL &&
        sscanf(getenv("OPTIONPAIRS_WATCH"), "%u-%u:%u-%u", &watch_from, &watch_to, &raw_from, &raw_to) != 4) {
        fprintf(stderr, "optionpairs: OPTIONPAIRS_WATCH: want FROM-TO:FROM-TO\n");
        _Exit(3);
    }
    read_hands();
    atexit(finish);
}

void __real_pc_jev_top(const PcPassEvent *ev);
void __wrap_pc_jev_top(const PcPassEvent *ev) {
    char text[1024], foes[4096] = "foes=";

    if (out == NULL) start();
    move_hands(ev);
    if (optionpairs_mutant) optionpairs_mutant(ev);
    pc_jev_state_text(text, sizeof(text));
    jev_recs_text(foes, sizeof(foes), 'f', D_8009F108, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, Pool_class20_in_use);
    jev_recs_text(foes, sizeof(foes), 'b', Pool_class40_records, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, Pool_class40_in_use);
    fprintf(out, "P pass=%u vblank=%u cd=%u since=%u ram=%016" PRIx64 " pad=%016" PRIx64 " flags=%016" PRIx64 " pieces=%016" PRIx64
            " player=%016" PRIx64 " game=%016" PRIx64 " pictures=%016" PRIx64 " start=%u pitch=%d %s %s\n", ev->pass, pc_clock_vblanks(), ev->cd, ev->since, hash(unnamed(), PS1_RAM_SIZE, 1),
            hash(PS1_P(const u8, PS1_SCRATCH_BASE), PS1_SCRATCH_SIZE, 1), hash(Sce_flag, SCE_FLAG_BYTES, 1),
            hash(Stage_choice_words, STAGE_CHOICE_BYTES, 1), hash(Player_work, PLAYER_BYTES, 1),
            hash(Game_work + GAME_FRAMES + 4, GAME_BYTES - GAME_FRAMES - 4, hash(Game_work, GAME_FRAMES, 1)), pictures_hash,
            (unsigned)(Start_menu_step[0] & 0xFF), (int)pc_aim_pitch(), foes, text);
    if (marked(ev, getenv("OPTIONPAIRS_BYTES"))) keep_memory();
    if (marked(ev, getenv("OPTIONPAIRS_MARKS"))) { /* the two records themselves, so that a difference has an offset */
        bytes("player", Player_work, PLAYER_BYTES);
        bytes("game", Game_work, GAME_BYTES);
    }
    passes++;
    __real_pc_jev_top(ev);
}

PcVideo *__real_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t err_size);
PcVideo *__wrap_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t err_size) {
    PcVideo *v;
    int count = 0;
    SDL_Window **all;

    pc_video_keep_shown(1); /* before the window: a presenter of the High resolution renderer keeps what it shows (__wrap_pc_video_vk_show) */
    v = __real_pc_video_open_player(scale, 0, config, 0, err, err_size);
    all = SDL_GetWindows(&count);

    (void)pace;
    if (v == NULL) return v;
    window = v;
    if (!SDL_AddEventWatch(focus_watch, NULL)) {
        fprintf(stderr, "optionpairs: the focus cannot be watched: %s\n", SDL_GetError());
        _Exit(3);
    }
    printf("optionpairs: the focus is watched\n");
    SDL_SetEventFilter(nobody_there, NULL); /* what waits already goes through it too */
    filtered = true;
    if (count != 1 || !SDL_SetWindowSize(all[0], WINDOW_W, WINDOW_H)) {
        fprintf(stderr, "optionpairs: the window has no size of its own: %s\n", SDL_GetError());
        _Exit(3);
    }
    SDL_free(all);
    if (fullscreen && pc_video_set_fullscreen(v, 1, err, err_size) != 0) {
        fprintf(stderr, "optionpairs: no full screen: %s\n", err);
        _Exit(3);
    }
    if (optionpairs_mutant_window) optionpairs_mutant_window(v);
    return v;
}

/* OPTIONPAIRS_ASKED=1 (the tool, when it asks what the program greys: no disc, so no window and no frame): "Resolution = display" follows the
 * window, which the frame loop tells the scale at its first vblank (frontend.c, on_vblank); a program that ends before that would answer for a
 * window of no size. It is told the size of the test's window here, in the same call's place. Every real run is held to what it then shows
 * (the S lines), so an answer that the game does not keep fails the row. */
void __real_pc_render_scale_start(void);
void __wrap_pc_render_scale_start(void) {
    if (getenv("OPTIONPAIRS_ASKED") != NULL) pc_render_scale_window(WINDOW_W, WINDOW_H);
    __real_pc_render_scale_start();
}

uint64_t __wrap_pc_video_ticks_ms(void) {
    return pc_clock_now() / 9; /* 9000 ticks a second, as pc_main.c's virtual_ms */
}

/* OPTIONPAIRS_WATCH="FROM-TO:FROM-TO" (optionpairs.py --watch): a line for every picture of the window whose number is in the first range, with
 * its hash, in the file OPTIONPAIRS_LOG.watch; and its pixels in OPTIONPAIRS_LOG.NUMBER.rgba when it is in the second. */
static bool watched(unsigned number) {
    return (number >= watch_from && number <= watch_to) || (number >= raw_from && number <= raw_to);
}

static void watch_picture(const u8 *pixels, unsigned w, unsigned h, unsigned number) {
    static FILE *list;
    const char *log = getenv("OPTIONPAIRS_LOG");
    const size_t size = (size_t)w * h * 4;
    char path[1024];

    snprintf(path, sizeof(path), "%s.watch", log);
    if (list == NULL && (list = fopen(path, "wx")) == NULL) goto bad;
    if (fprintf(list, "%u %u %u %u %016" PRIx64 "\n", number, passes, w, h, hash(pixels, size, 1)) < 0 || fflush(list) != 0) goto bad;
    if (number >= raw_from && number <= raw_to) {
        FILE *f;

        snprintf(path, sizeof(path), "%s.%u.rgba", log, number);
        if ((f = fopen(path, "wx")) == NULL) goto bad;
        if (fwrite(pixels, 1, size, f) != size || fclose(f) != 0) goto bad;
    }
    return;
bad:
    fprintf(stderr, "optionpairs: a watched picture cannot be written: %s\n", path);
    _Exit(3);
}

/* One picture of the window, as the player's screen got it, into the hash of all pictures. */
static void picture(const u8 *pixels, int w, int h, size_t pitch, size_t pixel) {
    for (int y = 0; y < h; y++) {
        pictures_hash = hash(pixels + (size_t)y * pitch, (size_t)w * pixel, pictures_hash);
        place_hash[grows_now] = hash(pixels + (size_t)y * pitch, (size_t)w * pixel, place_hash[grows_now]);
    }
    place_pictures[grows_now]++;
    if (w != shown_w || h != shown_h) {
        shown_w = w;
        shown_h = h;
        printf("optionpairs: pictures of %dx%d\n", w, h);
    }
    pictures_hash = hash(&w, sizeof(w), pictures_hash);
    pictures++;
}

bool __real_SDL_RenderPresent(SDL_Renderer *renderer);
bool __wrap_SDL_RenderPresent(SDL_Renderer *renderer) {
    /* a scene run fast shows black pictures by the real clock, so their number is another one in every run */
    SDL_RendererLogicalPresentation fit;
    SDL_FRect place;
    int w = 0, h = 0;

    if (pc_skip_state().show == PC_SKIP_SKIPPING) {
        if (out != NULL) tell(0); /* this picture is left out: a word of the frame loop after it is not about the one before */
        return __real_SDL_RenderPresent(renderer);
    }
    if (!SDL_GetRenderLogicalPresentation(renderer, &w, &h, &fit) || !SDL_GetRenderLogicalPresentationRect(renderer, &place)) {
        fprintf(stderr, "optionpairs: no place of the picture in the window: %s\n", SDL_GetError());
        exit(3);
    }
    shown_as(0, (unsigned)w, (unsigned)h, (unsigned)place.w, (unsigned)place.h); /* as src/pc/sdl/fsr1_sdl.c reads the two sizes */
    if (presents++ % PICTURE_EVERY == 0) {
        SDL_Surface *s = SDL_RenderReadPixels(renderer, NULL);

        if (s == NULL) {
            fprintf(stderr, "optionpairs: no picture: %s\n", SDL_GetError());
            exit(3);
        }
        picture(s->pixels, s->w, s->h, (size_t)s->pitch, SDL_BYTESPERPIXEL(s->format));
        SDL_DestroySurface(s);
    }
    return __real_SDL_RenderPresent(renderer);
}

/* The same for a window that the High resolution renderer's presenter shows (src/pc/sdl/video_vk.h): SDL's renderer never presents there.
 * The presenter keeps the window's pixels because __wrap_pc_video_open_player asked it to (pc_video_keep_shown) before the window was opened. */
struct PcVideoVk;
const u8 *pc_video_vk_shown(struct PcVideoVk *vk, u32 *w, u32 *h);
u32 pc_video_vk_direct(const struct PcVideoVk *vk);
u32 pc_video_vk_between(const struct PcVideoVk *vk);

/* The size of the picture the frame loop hands to the window now. Inside the presenter's call the window's own answers (pc_video_direct,
 * pc_video_last) are still those of the picture before: video.c writes them after the picture is drawn. */
static u32 now_w, now_h;
int __real_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size);
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size) {
    now_w = w;
    now_h = h;
    return __real_pc_video_present(v, rgb, w, h, err, err_size);
}

int __real_pc_video_vk_show(struct PcVideoVk *vk, char *err, size_t err_size);
int __wrap_pc_video_vk_show(struct PcVideoVk *vk, char *err, size_t err_size) {
    int status = __real_pc_video_vk_show(vk, err, err_size);

    if (status != 0 || pc_skip_state().show == PC_SKIP_SKIPPING) {
        if (out != NULL) tell(0);
        return status;
    }
    {
        u32 direct = pc_video_vk_direct(vk), ow = 0, oh = 0, times = direct != 0 ? direct : 1; /* the presenter's own, of this picture */

        if (now_w == 0 || now_h == 0) {
            fprintf(stderr, "optionpairs: the window shows a picture that nobody handed to it\n");
            exit(3);
        }
        pc_video_picture_size(window, &ow, &oh); /* the place of a 320x240 picture: the tool refuses another shape where the place decides */
        shown_as(direct, now_w * times, now_h * times, ow, oh);
        between += pc_video_vk_between(vk) != 0;
    }
    if (watched(presents)) {
        u32 w = 0, h = 0;
        const u8 *rgba = pc_video_vk_shown(vk, &w, &h);

        if (rgba == NULL || w == 0 || h == 0) {
            fprintf(stderr, "optionpairs: no picture of the window that Vulkan shows\n");
            exit(3);
        }
        watch_picture(rgba, w, h, presents);
    }
    if (presents++ % PICTURE_EVERY == 0) {
        u32 w = 0, h = 0;
        const u8 *rgba = pc_video_vk_shown(vk, &w, &h);

        if (rgba == NULL || w == 0 || h == 0) {
            fprintf(stderr, "optionpairs: no picture of the window that Vulkan shows\n");
            exit(3);
        }
        picture(rgba, (int)w, (int)h, (size_t)w * 4, 4);
    }
    return status;
}
