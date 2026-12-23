/* Appended to tests/pc_options_live.c by tools/pc/crosshair_join.py: what the mouse crosshair is judged by. LIVE_LOG gets one line per pass of the
 * game, per PutDrawEnv and per picture. Nothing in it is asked of crosshair.c or of the layer's own test of when to draw:
 *     P  the pass that just closed: a hash of the game's memory, his mode, action and animation, whether the game read the pad for him in it (the
 *        hook in the game's own Player_step_input was called), what looked last, heading, pitch, muzzle, camera
 *        and last whether the game leaves out the PutDrawEnv that follows (Frame_skip_put_env, up to the title)
 *     D  the frame buffer page the list of that pass is sent to
 *     V  a picture: the page shown, the bars in the list handed to the presenter and their common centre, what is open, a hash of the picture
 * MARK_OFF=1 leaves the crosshair out of the program: the twin run. */
#include <math.h>
#include "../features/aim/crosshair.h"
#include "../features/skip/skip.h"
#include "display.h"
#include "gte_state.h"
#include "memmap.h"

extern s32 Nearobj_target[];
extern u32 Hud_drawn_gauges[];
extern u8 Frame_skip_put_env;

static FILE *live_log;
static int pad_read, mouse_now, mouse_next, focus = 1;
static struct {
    int bars, cx, cy, spread;
} seen;

static FILE *log_file(void) {
    if (live_log == NULL && (live_log = fopen(getenv("LIVE_LOG"), "w")) == NULL) exit(9);
    return live_log;
}

static unsigned long long hash_words(const void *from, size_t n) {
    unsigned long long h = 14695981039346656037ULL, word;

    for (size_t i = 0; i + 8 <= n; i += 8) {
        memcpy(&word, (const u8 *)from + i, 8);
        h = (h ^ word) * 1099511628211ULL;
        h ^= h >> 29;
    }
    return h;
}

void __real_pc_hook_player_input(void *rec);
void __wrap_pc_hook_player_input(void *rec) {
    pad_read = 1;
    __real_pc_hook_player_input(rec);
}

static void before_pass(void) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    const s16 *view = MEMMAP_PTR(SCRATCHPAD(8)), *muzzle = (const s16 *)&PLW_U8(0x3E0);
    const s32 *move = MEMMAP_PTR(SCRATCHPAD(0x30));
    static int begun;

    if (!begun) {       /* the first top of a pass: none has closed yet */
        begun = 1;
        return;
    }
    fprintf(log_file(), "P %u %llx %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", pc_hooks_frames_completed(), hash_words(ps1ram, 0x200000), Game_work[0],
            Game_stage, D_800C4C48[0], pl->kind, pl->f09, PLW_U8(0xAC), pad_read, mouse_now, pl->f174 & 0xC0, pl->rot.y & 0xFFF, pc_aim_pitch(),
            pl->life, Nearobj_target[0] != 0 && (Hud_drawn_gauges[0] & 2) != 0, pl->pos.x, pl->pos.z);
    fprintf(live_log, " %d %d %d", muzzle[0], muzzle[1], muzzle[2]);
    for (int i = 0; i < 9; i++) fprintf(live_log, " %d", view[i]);
    fprintf(live_log, " %d %d %d %u %d %d %d\n", move[0], move[1], move[2], pc_gte.ctrl[26] & 0xFFFFu, (s32)pc_gte.ctrl[24], (s32)pc_gte.ctrl[25],
            Frame_skip_put_env != 0);
    pad_read = 0;
}

static void after_pass(void) {
    mouse_now = mouse_next;
}

void *__real_PutDrawEnv(void *env);
void *__wrap_PutDrawEnv(void *env) {
    fprintf(log_file(), "D %u %d\n", pc_hooks_frames_completed(), ((const s16 *)env)[1]); /* DRAWENV: clip.y */
    return __real_PutDrawEnv(env);
}

/* The final list, as the presenter gets it. */
static void watch(const PcOverlay *o) {
    memset(&seen, 0, sizeof(seen));
    for (int j = 0; o != NULL && j < o->count; j++) {
        const PcOverlayItem *p = &o->item[j];
        int x = (int)(p->place.x * 24000), y = (int)(p->place.y * 24000); /* hundredths of a game pixel from the picture's centre */

        if (p->place.anchor != PC_OVERLAY_CENTRE || p->look.kind != PC_OVERLAY_BOX || (p->look.h >= 3.5f / 240 && p->look.w >= 3.5f / 240) ||
            (p->look.h <= 8.5f / 240 && p->look.w <= 8.5f / 240)) continue;
        if (seen.bars++ == 0) {
            seen.cx = x;
            seen.cy = y;
        } else if (x != seen.cx || y != seen.cy) {
            seen.spread = 1;
        }
    }
    if (seen.bars && (options_up() || !pc_option(PC_OPT_SCHEME))) {
        fprintf(stderr, "unexpected sight at pass %u: options=%d scheme=%d\n", pc_hooks_frames_completed(), options_up(), pc_option(PC_OPT_SCHEME));
        fflush(log_file());
        exit(10);
    }
}

int __real_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n);
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    PcDisplayArea a;
    int black = 1;

    pc_display_area(&a);
    for (u32 i = 0; i < w * h * 3 && black; i++) black = rgb[i] == 0;
    fprintf(log_file(), "V %u %u %u %u %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %llx\n", pc_clock_vblanks(), pc_hooks_frames_completed(), a.y,
            a.w, a.h, a.depth24, black, seen.bars, seen.cx, seen.cy, seen.spread, Game_work[0], pl->kind, pl->f09, PLW_U8(0xAC), options_up(),
            pc_skip_state().show != PC_SKIP_HIDDEN, owner, focus, pc_option(PC_OPT_SCHEME), window_up(), D_800C4C48[0], hash_words(rgb, w * h * 3));
    return __real_pc_video_present(v, rgb, w, h, err, n);
}

static int twin(void) {
    return getenv("MARK_OFF") != NULL;
}
void __real_pc_crosshair_capture(void);
void __wrap_pc_crosshair_capture(void) {
    if (!twin()) __real_pc_crosshair_capture();
}
void __real_pc_crosshair_clear(void);
void __wrap_pc_crosshair_clear(void) {
    if (!twin()) __real_pc_crosshair_clear();
}
void __real_pc_crosshair_draw(PcOverlay *o, unsigned page);
void __wrap_pc_crosshair_draw(PcOverlay *o, unsigned page) {
    if (!twin()) __real_pc_crosshair_draw(o, page);
}

/* *scheme:N the option, between two passes; *focus:N the window's focus; *skates gives him the Jet Skates (staged);
 * *walk:X,Z,N runs him to a place, turned by the mouse in 2.0 and by Left and Right in 1.0, for N passes at most.
 * 1: `word` was one of them and is done. */
static int extra(const char *word, int first) {
    static int passes, side;
    int n, x, y;
    SDL_Event e;

    if (sscanf(word, "*walk:%d,%d,%d", &x, &y, &n) == 3) {
        const PL_WORK *pl = (const PL_WORK *)Player_work;
        double dx = x - pl->pos.x, dz = y - pl->pos.z;
        int turn = (int)lround(atan2(-dx, -dz) * 4096 / (2 * 3.14159265358979)) - pl->rot.y;
        char look[32];

        if (first) {
            passes = n;
            side = 9;
        }
        if (passes-- == 0 || dx * dx + dz * dz < 200.0 * 200.0) {
            release();
            return 1;
        }
        turn = ((turn + 2048) & 4095) - 2048;
        n = pc_option(PC_OPT_SCHEME) || abs(turn) < 100 ? 0 : turn > 0 ? 1 : -1;
        if (n != side) {
            release();
            press(n == 0 ? "Up" : n > 0 ? "Up+Right" : "Up+Left");
            side = n;
        }
        if (turn > 160) turn = 160;
        if (turn < -160) turn = -160;
        snprintf(look, sizeof(look), "*look:%d,0", turn / 2);
        if (turn / 2 != 0 && pc_option(PC_OPT_SCHEME)) {
            mouse(look);
            mouse_next = 1;
        }
        return 0;
    }
    if (!first) return 0;
    if (sscanf(word, "*scheme:%d", &n) == 1) {
        if (pc_option_set(PC_OPT_SCHEME, n) != 0) exit(8);
        pc_option_moment(PC_OPTION_ON_CLOSE); /* as the Options screen does when it closes */
        if (pc_option(PC_OPT_SCHEME) != n) exit(8);
        mouse_now = mouse_next = 0;
        return 1;
    }
    if (sscanf(word, "*focus:%d", &n) == 1) {
        memset(&e, 0, sizeof(e));
        e.type = n ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
        if (!SDL_PushEvent(&e)) exit(9);
        focus = n;
        return 1;
    }
    if (strcmp(word, "*skates") == 0) {
        PLW_U8(0x16B) |= 2;
        return 1;
    }
    /* seen, not taken: which of the two looked last */
    if (sscanf(word, "*look:%d,%d", &x, &y) == 2 && (x || y) && owner != PC_INPUT_MENU && focus && pc_option(PC_OPT_SCHEME)) mouse_next = 1;
    if (sscanf(word, "*stick:%d,%d", &x, &y) == 2 && (x || y) && focus && pc_option(PC_OPT_SCHEME)) mouse_next = 0;
    return 0;
}

/* actN: his action is N; hit: he is hit or thrown; stand: he is free and stands. 1: `state` was one of them, *is says whether the game is there. */
static int extra_state(const char *state, int *is) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;

    if (strncmp(state, "act", 3) == 0) *is = !at_title && Game_work[0] == 3 && pl->kind == 1 && pl->f09 == atoi(state + 3);
    else if (strcmp(state, "hit") == 0) *is = !at_title && Game_work[0] == 3 && pl->kind == 1 && (pl->f09 == 0xB || pl->f09 == 0xC);
    else if (strcmp(state, "stand") == 0) *is = !at_title && Game_work[0] == 3 && pl->kind == 1 && pl->f09 == 0;
    else return 0;
    return 1;
}
