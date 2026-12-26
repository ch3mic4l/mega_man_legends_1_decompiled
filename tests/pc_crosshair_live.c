/* Appended to tests/pc_options_live.c by tools/pc/crosshair_join.py: what the crosshair, the mouse's and the right stick's, is judged by. LIVE_LOG gets one line per pass of the
 * game, per PutDrawEnv and per picture. Nothing in it is asked of crosshair.c or of the layer's own test of when to draw:
 *     P  the pass that just closed: a hash of the game's memory, his mode, action and animation, whether the game read the pad for him in it (the
 *        hook in the game's own Player_step_input was called), what looked last, heading, the pitch of its shots (shot_pitch), muzzle, camera
 *        how far a buster shot of that pass flies (reach), the nearest place a unit beside its way is blocked in that step (graze) and the last place of that step a way a unit beside it still gets to (slip), whether he has a
 *        weapon in this area (armed: the two slots Stage_enter_selected_area fills or clears), whether the right stick looked in it (stick: the
 *        test pad's own axes as SDL has them, past the dead zone of 8000, by the rule below), whether a gamepad is plugged in (pads: the script's
 *        *pad and *unplug), the option as that pass had it (scheme), and last whether the game leaves out the PutDrawEnv that follows (Frame_skip_put_env, up to the title)
 *     F  after the P row of a pass: 1 when the trace of its crosshair met a target, an enemy or an object a shot stops at or steers to
 *        (pc_targets_stop or pc_targets_steer of src/pc/features/aim/targets.c answered yes). The judge knows the map only: on such a picture it
 *        judges that the mark is there, not where (tools/pc/crosshair.py does that, against real shots)
 *     D  the frame buffer page the list of that pass is sent to
 *     V  a picture: the page shown, the bars in the list handed to the presenter and their common centre, what is open, a hash of the picture
 * MARK_OFF=1 leaves the crosshair out of the program: the twin run. */
#include <math.h>
#include "../features/aim/crosshair.h"
#include "../features/skip/skip.h"
#include "display.h"
#include "gte_state.h"
#include "memmap.h"
#include "movecheck.h"
#include "psyq/libgte.h"

extern s32 Nearobj_target[];
extern u32 Hud_drawn_gauges[];
extern u8 Frame_skip_put_env;
extern u8 Projectile_homing_contact_bounds[];

static FILE *live_log;
static int pad_read, mouse_now, moved, stick_x, stick_y, focus = 1;
static int scheme_now;                  /* the scheme the pass that just closed ran in: taken at the top of the pass, and from a *scheme word, which comes after that and before the pass runs */
static int stopped, stop_at[3];       /* the trace of the pass's crosshair ended at a target, and where (the game's units) */
static int foe, row_pass = -1;         /* a target was in the way of the crosshair's trace since the last F row; the pass of the P row that waits for its F */
static int stick_now, stick_waits;      /* the stick looked in this pass; held as the scheme changed, it looks again once it was let go */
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

/* The pitch a shot of the pass that just closed takes. In the aim stance (action 0x0E) it is the game's own aim pitch (+0x108 of his record), which
 * the game's lock-on moves towards the target while it follows one; in every other action the player's own. */
static int shot_pitch(const PL_WORK *pl) {
    return pl->f09 == 0x0E ? *(const s16 *)&PLW_U8(0x108) : pc_aim_pitch();
}

/* How far a buster shot launched at the top of this pass flies before the map stops it, in units along its way: the launch of Projectile_init_homing
 * (speed 100, 1/256 units), 18 steps, each tested as Contact_probe_actor tests a shot (class 0x10) from the last free place. In the stopped step the
 * first of its 100 units that is blocked. The game's points are whole units and it tests none inside a step, so a wall the way only brushes may stop a
 * point one unit beside it and not the point itself: graze is the first of the 100 units where any point up to one unit off on each axis is blocked, and slip the other side of the same doubt: the last unit, counted on from the stop, up to which at every unit some point up to one unit off on each axis is still free (a way that rounds its points otherwise gets that far; at a wall it meets squarely that is the stop itself or a unit or two behind it). Written from the game's own shot; the twin run leaves it out, so what it might disturb would show there. */
static int graze, slip;
static int reach(void) {
    SVECTOR angles = {(s16)shot_pitch((const PL_WORK *)Player_work), (s16)(((const PL_WORK *)Player_work)->rot.y & 0xFFF), 0, 0};
    s32 *box = (s32 *)Projectile_homing_contact_bounds, at[3], speed[3];
    s16 from[4] = {0}, to[4] = {0};
    u8 saved[1024];
    MATRIX turn;
    int far = 1800;

    graze = slip = -1;
    if (*(const u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) == 0) return -1; /* no map */
    memcpy(saved, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(saved));
    RotMatrixYXZ(&angles, &turn);
    memcpy(from, &PLW_U8(0x3E0), 6);
    for (int i = 0; i < 3; i++) {
        at[i] = from[i] * 256;
        speed[i] = (-turn.m[i][2] * 100) >> 4;
    }
    if (Map_probe_move_blocked((u8 *)from, (u8 *)from, box, 0x10)) far = graze = 0;
    for (int step = 0; step < 18 && far == 1800; step++) {
        for (int i = 0; i < 3; i++) to[i] = (s16)((at[i] + speed[i]) >> 8);
        if (Map_probe_move_blocked((u8 *)to, (u8 *)from, box, 0x10)) {
            for (int unit = 1; unit <= 100 && far == 1800; unit++) {
                for (int i = 0; i < 3; i++) to[i] = (s16)((at[i] + speed[i] * unit / 100) >> 8);
                if (unit == 100 || Map_probe_move_blocked((u8 *)to, (u8 *)from, box, 0x10)) far = step * 100 + unit;
            }
            for (int unit = step * 100 + 1; unit <= far && graze < 0; unit++) {
                for (int side = 0; side < 27 && graze < 0; side++) {
                    int off[3] = {side % 3 - 1, side / 3 % 3 - 1, side / 9 - 1};
                    for (int i = 0; i < 3; i++) to[i] = (s16)(((at[i] + speed[i] * (unit - step * 100) / 100) >> 8) + off[i]);
                    if (unit == far || Map_probe_move_blocked((u8 *)to, (u8 *)from, box, 0x10)) graze = unit;
                }
            }
            slip = far;
            for (int unit = far - step * 100 + 1, open = 1; unit <= 100 && open; unit++) {
                open = 0;
                for (int side = 0; side < 27 && !open; side++) {
                    int off[3] = {side % 3 - 1, side / 3 % 3 - 1, side / 9 - 1};
                    for (int i = 0; i < 3; i++) to[i] = (s16)(((at[i] + speed[i] * unit / 100) >> 8) + off[i]);
                    open = !Map_probe_move_blocked((u8 *)to, (u8 *)from, box, 0x10);
                }
                if (open) slip = step * 100 + unit;
            }
            for (int i = 0; i < 3; i++) to[i] = (s16)((at[i] + speed[i]) >> 8);
        }
        for (int i = 0; i < 3; i++) at[i] += speed[i];
        memcpy(from, to, sizeof(from));
    }
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)), saved, sizeof(saved));
    if (far == 1800 && graze < 0) graze = far;
    if (slip < 0) slip = far; /* nothing stopped it, or the launch itself is blocked */
    return far;
}

static int twin(void) {
    return getenv("MARK_OFF") != NULL;
}

static int armed(void) {
    return PLW_U8(0x170) != 0 || PLW_U8(0x171) != 0;
}

static int arm_next = -1;

static void before_pass(void) {
    if (arm_next >= 0) PLW_U8(0x171) = (u8)arm_next;
    arm_next = -1;
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    const s16 *view = MEMMAP_PTR(SCRATCHPAD(8)), *muzzle = (const s16 *)&PLW_U8(0x3E0);
    const s32 *move = MEMMAP_PTR(SCRATCHPAD(0x30));
    static int begun;

    if (!begun) {       /* the first top of a pass: none has closed yet */
        begun = 1;
        return;
    }
    fprintf(log_file(), "P %u %llx %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", pc_hooks_frames_completed(), hash_words(ps1ram, 0x200000), Game_work[0],
            Game_stage, D_800C4C48[0], pl->kind, pl->f09, PLW_U8(0xAC), pad_read, mouse_now, pl->f174 & 0xC0, pl->rot.y & 0xFFF, shot_pitch(pl),
            pl->life, Nearobj_target[0] != 0 && (Hud_drawn_gauges[0] & 2) != 0, pl->pos.x, pl->pos.z);
    int far = Game_work[0] == 3 && pad_read && !twin() ? reach() : -1;
    fprintf(live_log, " %d %d %d %d %d %d %d", far, far < 0 ? -1 : graze, far < 0 ? -1 : slip, armed(), stick_now, pad != NULL, scheme_now);
    fprintf(live_log, " %d %d %d", muzzle[0], muzzle[1], muzzle[2]);
    for (int i = 0; i < 9; i++) fprintf(live_log, " %d", view[i]);
    fprintf(live_log, " %d %d %d %u %d %d %d\n", move[0], move[1], move[2], pc_gte.ctrl[26] & 0xFFFFu, (s32)pc_gte.ctrl[24], (s32)pc_gte.ctrl[25],
            Frame_skip_put_env != 0);
    row_pass = (int)pc_hooks_frames_completed();
    foe = stopped = 0;
    pad_read = 0;
}

int __real_pc_targets_stop(s32 pos[3], s16 point[4], const s16 previous[4]);
int __wrap_pc_targets_stop(s32 pos[3], s16 point[4], const s16 previous[4]) {
    int hit = __real_pc_targets_stop(pos, point, previous);

    if (hit) {
        foe = stopped = 1;
        for (int i = 0; i < 3; i++) stop_at[i] = point[i];
    }
    return hit;
}
int __real_pc_targets_steer(int step, const s16 point[4], SVECTOR *way);
int __wrap_pc_targets_steer(int step, const s16 point[4], SVECTOR *way) {
    int steers = __real_pc_targets_steer(step, point, way);

    if (steers) foe = 1;
    return steers;
}

/* 1: the test pad's right stick is past the dead zone of 8000 now, by the device itself (SDL's joystick, not the program's gamepad). */
static int stick_out(void) {
    double x, y;

    if (pad == NULL) return 0;
    x = SDL_GetJoystickAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX);
    y = SDL_GetJoystickAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY);
    return x * x + y * y > 8000.0 * 8000.0;
}

/* What looked last, by the rule of docs/pc-port.md: the mouse when it moved since the last pass, else the right stick when it is held past the dead
 * zone of 8000. In a menu, without the focus and in scheme 1.0 neither looks. Whether the stick looked in this very pass (stick_now), by the same
 * rule: a stick held as the scheme changed looks only once it was let go. */
static void after_pass(void) {
    if (row_pass >= 0 && stopped) fprintf(log_file(), "F %d 1 %d %d %d\n", row_pass, stop_at[0], stop_at[1], stop_at[2]);
    else if (row_pass >= 0) fprintf(log_file(), "F %d %d\n", row_pass, foe);     /* the top of the pass has traced the crosshair of the pass the row is about */
    row_pass = -1;
    stick_now = 0;
    scheme_now = pc_option(PC_OPT_SCHEME) != 0;
    if (owner != PC_INPUT_MENU && focus && pc_option(PC_OPT_SCHEME)) {
        if (moved) mouse_now = 1;
        else if (stick_x * stick_x + stick_y * stick_y > 8000 * 8000) mouse_now = 0;
        if (stick_waits) stick_waits = stick_out();
        else stick_now = stick_out();
    }
    moved = 0;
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

/* The text command that waits for the player's answer (a question's Yes and No, a shop's list), 0: none does. pc_skip_waits is the game's list of
 * them (checked against the game by tests/test_pc_skip.py), as tests/pc_lock_live.c reads it. */
static int list_op(void) {
    for (int i = 0; i < 5; i++) {
        int op = Moji_work[i].flags >> 31 && Moji_work[i].w6C != 0 ? *PS1_P(u8, Moji_work[i].w6C) : 0;

        for (int k = 0; k < pc_skip_wait_count; k++) {
            if (op != 0 && pc_skip_waits[k].press && pc_skip_waits[k].op == op) return op;
        }
    }
    return 0;
}

/* the player (pc_options_live.c) has a wrap of the same function: with LIVE_OWN_PRESENT it is live_present, called here */
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    PcDisplayArea a;
    int black = 1;

    pc_display_area(&a);
    for (u32 i = 0; i < w * h * 3 && black; i++) black = rgb[i] == 0;
    fprintf(log_file(), "V %u %u %u %u %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %llx\n", pc_clock_vblanks(), pc_hooks_frames_completed(), a.y,
            a.w, a.h, a.depth24, black, seen.bars, seen.cx, seen.cy, seen.spread, Game_work[0], pl->kind, pl->f09, PLW_U8(0xAC), options_up(),
            pc_skip_state().show != PC_SKIP_HIDDEN, owner, focus, pc_option(PC_OPT_SCHEME), window_up(), D_800C4C48[0], armed(), list_op(),
            at_title && Title_task_rec.b.state == 2 && Title_task_rec.b.stage_toggle == 0 /* the title's other stage, its demo (the player's state `demo`) */,
            hash_words(rgb, w * h * 3));
    return live_present(v, rgb, w, h, err, n);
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

/* 1: the window has the mouse (SDL's relative mode, by SDL's own word for the window, not the input layer's). The mouse looks only then: what it is
 * moved while it is free (the title, a load or a scene before he is first in hand: m7-titlemouse20a) turns nothing and shows no crosshair. */
static int mouse_taken(void) {
    SDL_Window **windows = SDL_GetWindows(NULL);
    int taken = windows != NULL && windows[0] != NULL && SDL_GetWindowRelativeMouseMode(windows[0]);

    SDL_free(windows);
    return taken;
}

/* *scheme:N the option, between two passes; *focus:N the window's focus; *skates gives him the Jet Skates, *arm:1 the buster in a town, *arm:0 takes it back (staged;
 * the weapon at the top of the next pass, before its P row: the game changes the slots inside a pass, never between the row and the crosshair's capture).
 * 1: `word` was one of them and is done. */
static int extra(const char *word, int first) {
    int n, x, y;
    SDL_Event e;

    if (!first) return 0;
    if (sscanf(word, "*scheme:%d", &n) == 1) {
        if (pc_option_set(PC_OPT_SCHEME, n) != 0) exit(8);
        pc_option_moment(PC_OPTION_ON_CLOSE); /* as the Options screen does when it closes */
        if (pc_option(PC_OPT_SCHEME) != n) exit(8);
        scheme_now = n != 0;        /* after_pass took it before this word: the pass that follows runs in the new one */
        stick_now = 0;              /* and so with the stick: after_pass took it for the old scheme; in 1.0 it does not look, and one held as 2.0 comes waits (stick_waits) */
        mouse_now = moved = 0;
        stick_waits = stick_out();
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
    if (sscanf(word, "*arm:%d", &n) == 1) {
        arm_next = n;
        return 1;
    }
    /* seen, not taken: the next pass looks with them */
    if (sscanf(word, "*look:%d,%d", &x, &y) == 2 && (x || y) && mouse_taken()) moved = 1;
    if (sscanf(word, "*stick:%d,%d", &x, &y) == 2) {
        stick_x = x;
        stick_y = y;
    }
    return 0;
}

/* actN: his action is N; hit: he is hit or thrown; stand: he is free and stands. 1: `state` was one of them, *is says whether the game is there. */
static int extra_state(const char *state, int *is) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;

    if (strncmp(state, "act", 3) == 0) *is = !at_title && Game_work[0] == 3 && pl->kind == 1 && pl->f09 == atoi(state + 3);
    else if (strcmp(state, "hit") == 0) *is = !at_title && Game_work[0] == 3 && pl->kind == 1 && (pl->f09 == 0xB || pl->f09 == 0xC);
    else if (strcmp(state, "stand") == 0) *is = !at_title && Game_work[0] == 3 && pl->kind == 1 && pl->f09 == 0;
    else if (strcmp(state, "choice") == 0) *is = !at_title && Game_work[0] == 3 && list_op() != 0;     /* a list of answers waits */
    else return 0;
    return 1;
}
