/* The recorder of tools/pc/optionpairs.py, linked into the unchanged game program (docs/pc-port.md, "Options together"). At every top of the
 * frame loop it writes one line with the hashes of the game's memory and the state line; it reads and never writes. Two things differ from
 * a player's run, the same in every run of the tool: the window does not wait for real time, and the play timer counts the game's own clock. */
#include "clock.h"
#include "hooks.h"
#include "jev_foe.h"
#include "jev_link.h"
#include "kernel.h"
#include "runtime.h"
#include "video.h"

#include "../../src/pc/features/options/option_table.h"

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
#define GAME_FRAMES 0xC /* Game_play_frames, a u32: the play timer runs on in a wait */
#define STAGE_CHOICE_BYTES 0xE00

void optionpairs_mutant(const PcPassEvent *ev) __attribute__((weak)); /* tests/data/optionpairs_mutant.c */

static FILE *out;
static uint64_t pictures_hash = 1;
static unsigned presents, pictures, passes;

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

/* Is this one of the moments of OPTIONPAIRS_MARKS ("cd:N+K cd:N+K ...")? */
static int marked(const PcPassEvent *ev) {
    const char *marks = getenv("OPTIONPAIRS_MARKS"), *at;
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

/* A run that ends any other way than through exit() has no E line, and the tool refuses it. */
static void finish(void) {
    fprintf(out, "E %u %u %u %016" PRIx64 "\n", passes, presents, pictures, pictures_hash);
    if (ferror(out) || fclose(out) != 0) {
        fprintf(stderr, "optionpairs: the record cannot be written\n");
        _Exit(3);
    }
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
    atexit(finish);
}

void __real_pc_jev_top(const PcPassEvent *ev);
void __wrap_pc_jev_top(const PcPassEvent *ev) {
    char text[1024], foes[4096] = "foes=";

    if (out == NULL) start();
    if (optionpairs_mutant) optionpairs_mutant(ev);
    pc_jev_state_text(text, sizeof(text));
    jev_recs_text(foes, sizeof(foes), 'f', D_8009F108, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, Pool_class20_in_use);
    jev_recs_text(foes, sizeof(foes), 'b', Pool_class40_records, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, Pool_class40_in_use);
    fprintf(out, "P pass=%u vblank=%u cd=%u since=%u ram=%016" PRIx64 " pad=%016" PRIx64 " flags=%016" PRIx64 " pieces=%016" PRIx64
            " player=%016" PRIx64 " game=%016" PRIx64 " pictures=%016" PRIx64 " start=%u %s %s\n", ev->pass, pc_clock_vblanks(), ev->cd, ev->since, hash(ps1ram, PS1_RAM_SIZE, 1),
            hash(PS1_P(const u8, PS1_SCRATCH_BASE), PS1_SCRATCH_SIZE, 1), hash(Sce_flag, SCE_FLAG_BYTES, 1),
            hash(Stage_choice_words, STAGE_CHOICE_BYTES, 1), hash(Player_work, PLAYER_BYTES, 1),
            hash(Game_work + GAME_FRAMES + 4, GAME_BYTES - GAME_FRAMES - 4, hash(Game_work, GAME_FRAMES, 1)), pictures_hash,
            (unsigned)(Start_menu_step[0] & 0xFF), foes, text);
    if (marked(ev)) { /* the two records themselves, so that a difference has an offset */
        bytes("player", Player_work, PLAYER_BYTES);
        bytes("game", Game_work, GAME_BYTES);
    }
    passes++;
    __real_pc_jev_top(ev);
}

PcVideo *__real_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t err_size);
PcVideo *__wrap_pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t err_size) {
    (void)pace;
    return __real_pc_video_open_player(scale, 0, config, fullscreen, err, err_size);
}

uint64_t __wrap_pc_video_ticks_ms(void) {
    return pc_clock_now() / 9; /* 9000 ticks a second, as pc_main.c's virtual_ms */
}

bool __real_SDL_RenderPresent(SDL_Renderer *renderer);
bool __wrap_SDL_RenderPresent(SDL_Renderer *renderer) {
    if (presents++ % PICTURE_EVERY == 0) {
        SDL_Surface *s = SDL_RenderReadPixels(renderer, NULL);

        if (s == NULL) {
            fprintf(stderr, "optionpairs: no picture: %s\n", SDL_GetError());
            exit(3);
        }
        for (int y = 0; y < s->h; y++) {
            pictures_hash = hash((const u8 *)s->pixels + (size_t)y * (size_t)s->pitch,
                                 (size_t)s->w * SDL_BYTESPERPIXEL(s->format), pictures_hash);
        }
        pictures_hash = hash(&s->w, sizeof(s->w), pictures_hash);
        pictures++;
        SDL_DestroySurface(s);
    }
    return __real_SDL_RenderPresent(renderer);
}
