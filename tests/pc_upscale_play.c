/* Linked into the real game by tools/pc/upscale_play.py (after tests/velocity_weapons_probe.c, in one file): what FSR 2.3 and 3.1 put into
 * the window while the game is played, and what the player and the machine do to them on the way. Nothing here writes game memory.
 *
 * PLAY_PLAN: `PASS WORD` pairs with blanks between them, passes not falling, done at the top of the pass before anything looks at the rows:
 *     KEY=VALUE     a row of the Options pages, by the function the pages call
 *     size:WxH      the window gets this size
 *     focus         the window loses the focus and has to be drawn again; 300 ms later it has it back (from another thread: the game stands in its
 *                   wait until then, as a player's does: a plan with this word takes back that scripted runs never wait)
 *     fail:open | fail:run | fail:submit      the next one of these the presenter makes fails (present.h, VKPRESENT_FAULT_LIVE_*)
 * PLAY_FAULT: a fault for the whole run, which the judge must find:
 *     keep          the library is never told of a cut
 *     oldsize       after the first one, every context is opened for the first one's sizes
 *     oldversion    after the first one, every context is opened for the first one's version
 *     stale         from pass 200 on every fourth picture is not made, and the presenter is told it was
 * PLAY_LOG: one record for every picture the window showed (struct Row). PLAY_KEEP `A-B,C-D`: passes whose pictures go to PLAY_PICTURES whole
 * (the record says where). Printed, where the trace of the passes goes (stderr would cut its lines in two): `play: ...` lines for what the plan did, `upscale-run` for every call of the library. */
#include "../features/options/option_table.h"
#include "../features/upscale/picture.h"
#include "../gpu/vk/present.h"
#include "../game/frontend.h"
#include "../sdl/video.h"
#include "clock.h"
#include "runtime.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WORDS = 128, COLUMNS = 32, LINES = 24, KEPT = 16 };
typedef unsigned long long u64;
typedef long long s64;
typedef struct {
    u32 vblank, pass, w, h;
    s32 wanted;             /* the version in force, or -1 */
    u32 serial;             /* the picture shown came out of the library: which one; 0: shown as drawn */
    u32 made_in;            /* the pass at whose top that picture was begun */
    u32 reset;              /* the library was told to start over with it */
    u64 hash;
    s64 at;                 /* in PLAY_PICTURES, or -1 */
    u8 grid[LINES][COLUMNS][3];     /* the mean colour of each part of the window */
} Row;
_Static_assert(sizeof(Row) == 48 + LINES * COLUMNS * 3, "upscale_play.py reads this record");

static struct {
    unsigned pass;
    char word[64];
} todo[WORDS];
static unsigned todos, did, pass_now;
static struct {
    unsigned first, last;
} keep[KEPT];
static unsigned keeps;
static FILE *rows_out, *pictures_out;
static const char *play_fault = "";
static u32 begun_pass[4096], begun_serial[4096], reset_serial[4096], run_reset;

void capture_pass(u32 pass);
void capture_pass(u32 pass) {
    (void)pass;
}

static void play_stop(const char *why, const char *what) {
    fprintf(stderr, "play: %s %s\n", why, what);
    exit(9);
}

static void play_load(void) {
    const char *text = getenv("PLAY_PLAN"), *path;
    int used;

    while (text != NULL && todos < WORDS && sscanf(text, " %u %63s%n", &todo[todos].pass, todo[todos].word, &used) == 2) {
        if (todos != 0 && todo[todos].pass < todo[todos - 1].pass) play_stop("passes out of order at", text);
        todos++;
        text += used;
    }
    if (text != NULL && strspn(text, " \n") != strlen(text)) play_stop("cannot read the plan at", text);
    text = getenv("PLAY_KEEP");
    while (text != NULL && *text != '\0') {
        if (keeps == KEPT || sscanf(text, "%u-%u%n", &keep[keeps].first, &keep[keeps].last, &used) != 2) play_stop("cannot read the passes to keep at", text);
        keeps++;
        text += used;
        text += *text == ',';
    }
    if (getenv("PLAY_FAULT") != NULL) play_fault = getenv("PLAY_FAULT");
    if (*play_fault != '\0' && strcmp(play_fault, "keep") && strcmp(play_fault, "oldsize") && strcmp(play_fault, "oldversion") && strcmp(play_fault, "stale"))
        play_stop("no fault", play_fault);
    path = getenv("PLAY_LOG");
    if (path == NULL) return;       /* the card's own replay */
    rows_out = fopen(path, "wb");
    if (rows_out == NULL) play_stop("cannot write", path);
    path = getenv("PLAY_PICTURES");
    if (keeps != 0 && (path == NULL || (pictures_out = fopen(path, "wb")) == NULL)) play_stop("cannot write the pictures", "");
}

static Uint32 SDLCALL focus_back(void *user, SDL_TimerID timer, Uint32 interval) {
    SDL_Event e = {.window = {.type = SDL_EVENT_WINDOW_FOCUS_GAINED, .windowID = *(SDL_WindowID *)user}};

    (void)timer;
    (void)interval;
    SDL_PushEvent(&e);
    return 0;
}

static void play_word(const char *word) {
    static SDL_WindowID id;
    char err[200];
    int w, h, n = 0;
    SDL_Window **windows = SDL_GetWindows(&n);

    if (windows == NULL || n != 1) play_stop("not one window at", word);
    if (sscanf(word, "size:%dx%d", &w, &h) == 2) {
        if (!SDL_SetWindowSize(windows[0], w, h)) play_stop("no new size:", SDL_GetError());
    } else if (strcmp(word, "focus") == 0) {
        /* a hidden screen may never have given it the focus */
        static const SDL_EventType all[] = {SDL_EVENT_WINDOW_FOCUS_GAINED, SDL_EVENT_WINDOW_FOCUS_LOST, SDL_EVENT_WINDOW_EXPOSED};

        id = SDL_GetWindowID(windows[0]);
        for (unsigned i = 0; i < 3; i++) {
            SDL_Event e = {.window = {.type = all[i], .windowID = id}};

            if (!SDL_PushEvent(&e)) play_stop("no event:", SDL_GetError());
        }
        if (SDL_AddTimer(300, focus_back, &id) == 0) play_stop("no timer:", SDL_GetError());
    } else if (strcmp(word, "fail:open") == 0) {
        vkpresent_test_faults(VKPRESENT_FAULT_LIVE_OPEN);
    } else if (strcmp(word, "fail:run") == 0) {
        vkpresent_test_faults(VKPRESENT_FAULT_LIVE_RUN);
    } else if (strcmp(word, "fail:submit") == 0) {
        vkpresent_test_faults(VKPRESENT_FAULT_LIVE_SUBMIT);
    } else if (strchr(word, '=') == NULL || pc_option_command(word, err, sizeof(err)) < 0) {
        play_stop("no word", word);
    }
    SDL_free(windows);
    printf("play: pass=%u %s\n", pass_now, word);
}

PcFrontend *__real_pc_frontend_start(const PcFrontendOptions *o, const char *root, const PcOutName *avoid, int navoid, char *err, size_t err_size);
PcFrontend *__wrap_pc_frontend_start(const PcFrontendOptions *o, const char *root, const PcOutName *avoid, int navoid, char *err, size_t err_size);
PcFrontend *__wrap_pc_frontend_start(const PcFrontendOptions *o, const char *root, const PcOutName *avoid, int navoid, char *err, size_t err_size) {
    static PcFrontendOptions mine;
    const char *plan = getenv("PLAY_PLAN");

    mine = *o;
    if (plan != NULL && strstr(plan, " focus") != NULL) mine.automated = 0;
    return __real_pc_frontend_start(&mine, root, avoid, navoid, err, err_size);
}

void __real_pc_frame_rate_plan(unsigned pass);
void __wrap_pc_frame_rate_plan(unsigned pass);
void __wrap_pc_frame_rate_plan(unsigned pass) {
    static int started;

    if (!started) play_load();
    started = 1;
    pass_now = pass;
    while (did < todos && todo[did].pass <= pass) play_word(todo[did++].word);
    __real_pc_frame_rate_plan(pass);
}

void __real_pc_upscale_begun(int page, const PcUpscalePicture *picture, u32 clears);
void __wrap_pc_upscale_begun(int page, const PcUpscalePicture *picture, u32 clears);
void __wrap_pc_upscale_begun(int page, const PcUpscalePicture *picture, u32 clears) {
    if (picture != NULL) {
        begun_serial[picture->serial % 4096] = picture->serial;
        begun_pass[picture->serial % 4096] = pass_now;
        reset_serial[picture->serial % 4096] = 0;
        printf("upscale-begun pass=%u page=%d picture=%u version=%d jitter=%.4f,%.4f clears=%u through=%d\n", pass_now, page, picture->serial, picture->version,
               (double)picture->frame.jitter_x, (double)picture->frame.jitter_y, clears, pc_upscale_through());
    }
    __real_pc_upscale_begun(page, picture, clears);
}

const char *__real_upscale_open(struct VkDev *dev, UpscaleVersion version, UpscaleSize size);
const char *__wrap_upscale_open(struct VkDev *dev, UpscaleVersion version, UpscaleSize size);
const char *__wrap_upscale_open(struct VkDev *dev, UpscaleVersion version, UpscaleSize size) {
    static UpscaleVersion first_version;
    static UpscaleSize first;
    const char *why;

    if (first.width == 0) {
        first = size;
        first_version = version;
    }
    why = __real_upscale_open(dev, strcmp(play_fault, "oldversion") == 0 ? first_version : version, strcmp(play_fault, "oldsize") == 0 ? first : size);
    printf("upscale-open pass=%u version=%d drawn=%ux%u output=%ux%u: %s\n", pass_now, (int)version, size.width, size.height, size.output_width,
            size.output_height, why == NULL ? "yes" : why);
    return why;
}

const char *__real_upscale_run(const UpscaleFrame *frame);
const char *__wrap_upscale_run(const UpscaleFrame *frame);
const char *__wrap_upscale_run(const UpscaleFrame *frame) {
    static unsigned calls;
    UpscaleFrame f = *frame;
    const char *why = NULL;

    run_reset = frame->reset != 0;
    if (strcmp(play_fault, "keep") == 0 && calls != 0) f.reset = 0;
    calls++;
    if (strcmp(play_fault, "stale") != 0 || pass_now < 200 || calls % 4 != 0) why = __real_upscale_run(&f);
    printf("upscale-run pass=%u reset=%d jitter=%.4f,%.4f ms=%.3f h=%.0f%s%s\n", pass_now, frame->reset, (double)frame->jitter_x, (double)frame->jitter_y,
            (double)frame->milliseconds, (double)frame->projection_h, why == NULL ? "" : " failed: ", why == NULL ? "" : why);
    return why;
}

int __real_pc_video_wait_focus(PcVideo *v, char *err, size_t size);
int __wrap_pc_video_wait_focus(PcVideo *v, char *err, size_t size);
int __wrap_pc_video_wait_focus(PcVideo *v, char *err, size_t size) {
    int waits = pc_video_background(v), r = __real_pc_video_wait_focus(v, err, size);

    if (waits) printf("play: pass=%u the focus was gone and is back\n", pass_now);
    return r;
}

static u64 hash_of(const u8 *p, size_t n) {
    u64 h = 1469598103934665603u, x;

    for (; n >= 8; n -= 8, p += 8) {
        memcpy(&x, p, 8);
        h = (h ^ x) * 1099511628211u;
        h ^= h >> 29;
    }
    return h;
}

void __real_pc_frame_rate_shown(unsigned step, const unsigned char *rgba, unsigned w, unsigned h);
void __wrap_pc_frame_rate_shown(unsigned step, const unsigned char *rgba, unsigned w, unsigned h);
void __wrap_pc_frame_rate_shown(unsigned step, const unsigned char *rgba, unsigned w, unsigned h) {
    __real_pc_frame_rate_shown(step, rgba, w, h);
    if (rows_out == NULL || rgba == NULL) return;
    static Row r;
    static u32 sums[LINES][COLUMNS][4];
    VkPresent *p = vkpresent_test_current();
    int whole = 0;

    r = (Row){.vblank = pc_clock_vblanks(), .pass = pass_now, .w = w, .h = h, .wanted = pc_upscale_wanted(), .serial = p != NULL ? vkpresent_test_live(p) : 0, .at = -1};
    if (r.serial != 0) {
        u32 i = r.serial % 4096;

        if (begun_serial[i] != r.serial) play_stop("a picture nobody began was shown", "");
        if (reset_serial[i] == 0) reset_serial[i] = 1 + run_reset;      /* its first time: the last call of the library was for it */
        r.made_in = begun_pass[i];
        r.reset = reset_serial[i] - 1;
    }
    r.hash = hash_of(rgba, (size_t)w * h * 4);
    memset(sums, 0, sizeof(sums));
    for (unsigned y = 0; y < h; y++) {
        for (unsigned x = 0; x < w; x++) {
            const u8 *q = rgba + ((size_t)y * w + x) * 4;
            u32 *s = sums[y * LINES / h][x * COLUMNS / w];

            s[0] += q[0];
            s[1] += q[1];
            s[2] += q[2];
            s[3]++;
        }
    }
    for (int y = 0; y < LINES; y++)
        for (int x = 0; x < COLUMNS; x++)
            for (int c = 0; c < 3; c++) r.grid[y][x][c] = (u8)((sums[y][x][c] + sums[y][x][3] / 2) / (sums[y][x][3] ? sums[y][x][3] : 1));
    for (unsigned i = 0; i < keeps; i++) whole |= pass_now >= keep[i].first && pass_now <= keep[i].last;
    if (whole) {
        r.at = ftell(pictures_out);
        for (size_t i = 0; i < (size_t)w * h; i++) fwrite(rgba + i * 4, 1, 3, pictures_out);
        if (ferror(pictures_out)) play_stop("a picture could not be written", "");
    }
    if (fwrite(&r, sizeof(r), 1, rows_out) != 1 || fflush(rows_out) != 0) play_stop("the log could not be written", "");
}
