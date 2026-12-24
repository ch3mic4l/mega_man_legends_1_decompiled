/* Appended to tests/pc_options_live.c by tools/pc/lock_aim.py: what the lock-on button does to the shots of the real game. LIVE_LOG gets one line per
 * event, in the order the game makes them; nothing in it is asked of aim.c except the two last numbers of a P line, which are only compared:
 *     H look        the game read the pad for him; the look the input layer had for this pass
 *     A lock pitch  the aim stance's step: 1 it followed a target, 0 its manual path; the game's own pitch +0x108 as the step left it for the camera
 *     S pitch       a weapon asked the game for the pitch of its shot, and what it was told
 *     Z             he was placed at a spawn point
 *     T ...         each live shot of his at the end of the pass: slot, type, phase, place, velocity
 *     P ...         the pass that just closed (FIELDS in lock_aim.py)
 * Staged, and said so by the script: *foe:F,R,D a target F units ahead, R to his right, D below him (its place in the world stays); *foe:none no target;
 * *foe:real the game's own choice again; *weapon:N the special weapon; *life:N (0: all of it); *skates; *calm the enemies of the area are taken out on every pass, he keeps his life. */
#include "hooks.h"
#include "memmap.h"
#include "psyq/libgte.h"

extern s32 Nearobj_target[];
extern u32 Hud_drawn_gauges[];
extern s32 D_800A396C[];
extern s8 Camera_shot_pitch_enabled[];
extern u8 Pool_child_effect_records[], D_8009F108[], Pool_class40_records[];

static FILE *live_log;
static int foe_mode, calm, weapon_next, foe_slot = -1; /* foe_mode: 0 the game's, 1 staged, 2 none */
static s16 foe_at[3];

static FILE *log_file(void) {
    if (live_log == NULL && (live_log = fopen(getenv("LIVE_LOG"), "w")) == NULL) exit(9);
    return live_log;
}

static void watch(const PcOverlay *o) {
    (void)o;
}

void __real_pc_hook_player_input(void *rec);
void __wrap_pc_hook_player_input(void *rec) {
    fprintf(log_file(), "H %d\n", pc_input_look_y());
    __real_pc_hook_player_input(rec);
}

void __real_pc_hook_aim_pitch(void *rec, int lock_on);
void __wrap_pc_hook_aim_pitch(void *rec, int lock_on) {
    s16 pitch;

    __real_pc_hook_aim_pitch(rec, lock_on);
    memcpy(&pitch, (u8 *)rec + 0x108, 2);
    fprintf(log_file(), "A %d %d\n", lock_on, pitch);
}

void __real_pc_hook_player_placed(void *rec);
void __wrap_pc_hook_player_placed(void *rec) {
    fprintf(log_file(), "Z\n");
    __real_pc_hook_player_placed(rec);
}

s32 __real_Camera_get_shot_pitch(void);
s32 __wrap_Camera_get_shot_pitch(void) {
    s32 pitch = __real_Camera_get_shot_pitch();

    fprintf(log_file(), "S %d\n", pitch);
    return pitch;
}

/* The text command a list of answers waits in, 0: none is up. Moji_cmd_97_choice_select (three opcodes) serves the shops, Moji_cmd_D9_choice_answer and
 * Moji_cmd_DC_list_choice_answer the talks of the scenes (pc_skip_waits lists them too). */
static int choice_op(void) {
    for (int i = 0; i < 5; i++) {
        int op = Moji_work[i].flags >> 31 && Moji_work[i].w6C != 0 ? *PS1_P(u8, Moji_work[i].w6C) : 0;

        if (op == 0x97 || op == 0xE8 || op == 0xEA || op == 0xD9 || op == 0xDC) return op;
    }
    return 0;
}

/* The place of a staged target is written into a record of the enemies' pool that nothing uses: the aim step reads +0x14 of it and no more. */
u32 __real_Nearobj_pick_nearest(u8 *actor);
u32 __wrap_Nearobj_pick_nearest(u8 *actor) {
    u32 real = __real_Nearobj_pick_nearest(actor);

    if (foe_mode == 0) return real;
    if (foe_mode == 2) return 0;
    if (D_8009F108[0x3C0 * foe_slot] & 3) {
        fprintf(stderr, "live: the staged target's record was taken\n");
        exit(9);
    }
    memcpy(D_8009F108 + 0x3C0 * foe_slot + 0x14, foe_at, sizeof(foe_at));
    return PS1_A(D_8009F108 + 0x3C0 * foe_slot);
}

static void before_pass(void) {
    static int begun;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 tgt = (u32)Nearobj_target[0];
    const u8 *t = tgt != 0 ? PS1_P(u8, tgt) : NULL;
    s16 at_foe[3] = {0}, g108;
    PcAimCrosshair cross;
    u16 held;

    if (begun) {
        for (int i = 0; i < 16; i++) {
            const u8 *q = Pool_child_effect_records + 0x10C * i;
            s16 pos[3], vel[3];

            if (!(q[0] & 1) || q[2] < 129 || q[2] > 141) continue;
            memcpy(pos, q + 0x14, 6);
            memcpy(vel, q + 0x44, 6);
            fprintf(log_file(), "T %d %d %d %d %d %d %d %d %d\n", i, q[2], q[8], pos[0], pos[1], pos[2], vel[0], vel[1], vel[2]);
        }
        if (t != NULL) memcpy(at_foe, t + 0x14, 6);
        memcpy(&g108, Player_work + 0x108, 2);
        memcpy(&held, Player_work + 0x11C, 2);
        pc_aim_crosshair(&cross);
        fprintf(log_file(), "P %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", pc_hooks_frames_completed(),
                Game_work[0], Game_stage, D_800C4C48[0], window_up(), pl->kind, pl->f09, held, pl->f174 & 0xC0, pl->life, pl->pos.x, pl->pos.y, pl->pos.z,
                pl->rot.y & 0xFFF, g108, tgt, t != NULL ? t[2] : -1, at_foe[0], at_foe[1], at_foe[2], (Hud_drawn_gauges[0] & 2) != 0, D_800A396C[0],
                Camera_shot_pitch_enabled[0], *(s16 *)&PLW_U8(0x3E0), *(s16 *)&PLW_U8(0x3E2), *(s16 *)&PLW_U8(0x3E4), pc_aim_on(), cross.yaw, cross.pitch, choice_op(), (s8)Start_menu_step[0]);
    }
    begun = 1;
    if (calm) {
        for (int i = 0; i < 16; i++) D_8009F108[0x3C0 * i] = 0;
        for (int i = 0; i < 4; i++) Pool_class40_records[0x5A4 * i] = 0;
        if (pl->life > 0 && pl->life < pl->life_max) pl->life = pl->life_max;
    }
    if (weapon_next != 0) {
        extern void Stage_sync_player_sounds(void);

        PLW_U8(0x170) = PLW_U8(0x172) = (u8)weapon_next;
        Stage_sync_player_sounds();
        PLW_U8(0x44F) = 1;
        PLW_U8(0x4FA + weapon_next * 8) = 200;
        PLW_U8(0x4FB + weapon_next * 8) = 0;
        weapon_next = 0;
    }
}

static void after_pass(void) {
}

/* 1: `word` was one of the words above, or *right:N (the right mouse button), *l2:N, *r2:N (the pad's triggers, whatever its other buttons do),
 * *focus:N, *scheme:N, and is done. */
static int extra(const char *word, int first) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int n, f, r, d;
    SDL_Event e;

    if (!first) return 0;
    if (sscanf(word, "*foe:%d,%d,%d", &f, &r, &d) == 3) {
        /* ahead is (-sin, -cos) of the heading: Projectile_init_homing turns (0, 0, -1) by it */
        s32 s = rsin(pl->rot.y), c = rcos(pl->rot.y);

        foe_slot = -1;
        for (int i = 15; i >= 0 && foe_slot < 0; i--) if (!(D_8009F108[0x3C0 * i] & 3)) foe_slot = i;
        if (foe_slot < 0) exit(9);
        foe_at[0] = (s16)(pl->pos.x + (-s * f + c * r) / 4096);
        foe_at[1] = (s16)(pl->pos.y + d);
        foe_at[2] = (s16)(pl->pos.z + (-c * f - s * r) / 4096);
        foe_mode = 1;
        return 1;
    }
    if (strcmp(word, "*foe:none") == 0 || strcmp(word, "*foe:real") == 0) {
        foe_mode = word[5] == 'n' ? 2 : 0;
        return 1;
    }
    if (strcmp(word, "*calm") == 0) {
        calm = 1;
        return 1;
    }
    if (strcmp(word, "*skates") == 0) {
        PLW_U8(0x16B) |= 2;
        return 1;
    }
    if (sscanf(word, "*weapon:%d", &n) == 1) {
        weapon_next = n;
        return 1;
    }
    if (sscanf(word, "*life:%d", &n) == 1) {
        ((PL_WORK *)Player_work)->life = n != 0 ? (s16)n : pl->life_max;
        return 1;
    }
    if (sscanf(word, "*right:%d", &n) == 1) {
        memset(&e, 0, sizeof(e));
        e.type = n ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = SDL_BUTTON_RIGHT;
        e.button.down = n != 0;
        if (!SDL_PushEvent(&e)) exit(9);
        return 1;
    }
    if (sscanf(word, "*l2:%d", &n) == 1 || sscanf(word, "*r2:%d", &n) == 1) {
        if (pad == NULL) exit(8);
        pad_key(word[1] == 'l' ? SDL_SCANCODE_1 : SDL_SCANCODE_2, n != 0);
        return 1;
    }
    if (sscanf(word, "*focus:%d", &n) == 1) {
        memset(&e, 0, sizeof(e));
        e.type = n ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
        if (!SDL_PushEvent(&e)) exit(9);
        return 1;
    }
    if (sscanf(word, "*scheme:%d", &n) == 1) {
        if (pc_option_set(PC_OPT_SCHEME, n) != 0) exit(8);
        pc_option_moment(PC_OPTION_ON_CLOSE); /* as the Options screen does when it closes */
        return 1;
    }
    return 0;
}

/* lock: the game has a target; nolock: it has none; choice: a list of answers waits; actN: his action is N; passN: the game is at pass N of a press file or
 * later (.N counts the script's own steps, which fall behind the passes on a long route; a state is waited for 9000 steps at most, so a far one needs a .N first). */
static int extra_state(const char *state, int *is) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int here = !at_title && Game_work[0] == 3 && pl->kind == 1;

    if (strcmp(state, "lock") == 0) *is = here && Nearobj_target[0] != 0;
    else if (strcmp(state, "nolock") == 0) *is = here && Nearobj_target[0] == 0;
    else if (strcmp(state, "choice") == 0) *is = Game_work[0] == 3 && choice_op() != 0;
    else if (strncmp(state, "pass", 4) == 0) *is = pc_hooks_frames_completed() + 1 >= (unsigned)atoi(state + 4);
    else if (strncmp(state, "act", 3) == 0) *is = here && pl->f09 == atoi(state + 3);
    else return 0;
    return 1;
}
