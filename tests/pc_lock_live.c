/* Appended to tests/pc_options_live.c by tools/pc/lock_aim.py: what the lock-on button does to the shots of the real game. LIVE_LOG gets one line per
 * event, in the order the game makes them; nothing in it is asked of aim.c except the two last numbers of a P line, which are only compared:
 *     G pad held    a gamepad is plugged in and the game is about to read the pad for him: the triggers down on it (0x100 left, 0x200 right; this file asks
 *                   SDL), and those two buttons in the game's own word, from whatever device
 *     H look        the game read the pad for him; the look the input layer had for this pass
 *     Y look B A    right after it: the look to the side the input layer had, his heading (the record's halfword) before and after the 2.0 hook
 *     A lock pitch  the aim stance's step: 1 it followed a target, 0 its manual path; the game's own pitch +0x108 as the step left it for the camera
 *     S pitch       a weapon asked the game for the pitch of its shot, and what it was told
 *     Z             he was placed at a spawn point
 *     T ...         each live shot of his at the end of the pass: slot, type, phase, place, velocity
 *     K ...         the target the game picked in this pass: its id, word +4, place +0x14, and the middle and radius of the sphere it was picked by
 *     P ...         the pass that just closed (FIELDS in lock_aim.py)
 * Staged, and said so by the script: *foe:F,R,D a target F units ahead, R to his right, D below him (its place in the world stays); *foe:none no target;
 * *foe:real the game's own choice again; *talk:F,E the game's own request for the stage's text E, as a
 * chest (F 2: he keeps the pad) or a trigger (F 0) posts it; *hands:B the bits of his byte +0xBD by which a scene (0x40) or a door's walk (0x20) takes
 * the pad, 0: back; *weapon:N the special weapon; *life:N (0: all of it); *skates; *unarmed he has no buster, as in a town; *calm the enemies of the area are taken out on every pass, he keeps
 * his life; *pin holds him at the place where he is (not in height), *pin:0 lets him go; *now: from here on the game reads each press in the pass it is made
 * in, a virtual gamepad's too; *tough no enemy dies; *still every enemy stays at the place where it is, *still:0 they move again; *lockon:N the game's own Lock-On setting, 0 off.
 * Without *now the buffer follows at the next vblank, and a pass that drew longer reads the press one pass sooner or later. */
#include "hooks.h"
#include "memmap.h"
#include "nearobj.h"
#include "psyq/libgte.h"
#include "../features/skip/skip.h"

extern s32 Nearobj_target[], Nearobj_count[];
extern u32 Hud_drawn_gauges[];
extern s32 D_800A396C[];
extern s8 Camera_shot_pitch_enabled[];
extern u8 Pool_child_effect_records[], D_8009F108[], Pool_class40_records[];

void Player_post_request(s32 value, s32 flags, s32 arg_a, s32 arg_b);

static FILE *live_log;
static int foe_mode, calm, weapon_next, weapon_wait, foe_slot = -1; /* foe_mode: 0 the game's, 1 staged, 2 none */
static s16 foe_at[3];
static int pinned;
static s16 pin_at[2];
static int press_now;
static int tough, still;
static u8 still_at[16][0x1A];   /* PS1-layout: the places +0x14..0x1B and +0x1C..0x2B of an enemy's record, and whose they are */
static PcHookFn pads_next;

static void pads_now(void) {
    SDL_UpdateGamepads();       /* a virtual button is the gamepad's only from SDL's next look at it, which may be one pass later */
    pc_pad_refresh_now();
    if (pads_next != NULL) pads_next();
}

static FILE *log_file(void) {
    if (live_log == NULL && (live_log = fopen(getenv("LIVE_LOG"), "w")) == NULL) exit(9);
    return live_log;
}

static void watch(const PcOverlay *o) {
    (void)o;
}

void __real_pc_hook_player_input(void *rec);
void __wrap_pc_hook_player_input(void *rec) {
    int before = ((PL_WORK *)rec)->rot.y;
    u16 held;

    memcpy(&held, (u8 *)rec + 0x11C, 2);
    if (pad != NULL) {
        SDL_Gamepad *g = SDL_GetGamepadFromID(SDL_GetJoystickID(pad));

        if (g == NULL) exit(8);
        fprintf(log_file(), "G %d %d\n", (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16383) << 8 | (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16383) << 9,
                held & 0x300);
    }

    fprintf(log_file(), "H %d\n", pc_input_look_y());
    __real_pc_hook_player_input(rec);
    fprintf(live_log, "Y %d %d %d\n", pc_input_look_x(), before, ((PL_WORK *)rec)->rot.y);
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

/* The text command that waits for the player's answer, 0: none does. pc_skip_waits is the game's list of them (checked against the game by
 * tests/test_pc_skip.py). The load screen puts such lists up too: only a pass after he was in play says anything of a talk or a shop. */
static int choice_op(void) {
    for (int i = 0; i < 5; i++) {
        int op = Moji_work[i].flags >> 31 && Moji_work[i].w6C != 0 ? *PS1_P(u8, Moji_work[i].w6C) : 0;

        for (int k = 0; k < pc_skip_wait_count; k++) {
            if (op != 0 && pc_skip_waits[k].press && pc_skip_waits[k].op == op) return op;
        }
    }
    return 0;
}

/* Nearobj_table is still whole here (Nearobj_collide_pairs empties the count after this call). Of several spheres of one object the one nearest to him
 * is the one it was picked by. */
static void log_target(u32 target) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    const u8 *t = PS1_P(u8, target);
    s16 at[3];
    u32 word, n = (u32)Nearobj_count[0];
    int best[4] = {0}, near = 0x7FFFFFFF;

    memcpy(at, t + 0x14, 6);
    memcpy(&word, t + 4, 4);
    for (u32 i = 0; i < n; i++) {
        const NearRec *r = &Nearobj_table[i];
        int x = r->x, y = r->y, z = r->z, d;

        if (r->link >> 24 != (u32)Nearobj_selected_id) continue;
        if (r->flags & 0x600) {
            x = (x + r[1].x) >> 1, y = (y + r[1].y) >> 1, z = (z + r[1].z) >> 1;
            i++;
        }
        d = (x - pl->pos.x) * (x - pl->pos.x) + (y - pl->pos.y) * (y - pl->pos.y) + (z - pl->pos.z) * (z - pl->pos.z);
        if (d >= near) continue;
        near = d;
        best[0] = x, best[1] = y, best[2] = z, best[3] = (r->flags & 0x1FF) * 4;
    }
    fprintf(log_file(), "K %d %u %d %d %d %d %d %d %d\n", (int)Nearobj_selected_id, word, at[0], at[1], at[2], best[0], best[1], best[2], best[3]);
}

/* The place of a staged target is written into a record of the enemies' pool that nothing uses: the aim step reads +0x14 of it and no more. */
u32 __real_Nearobj_pick_nearest(u8 *actor);
u32 __wrap_Nearobj_pick_nearest(u8 *actor) {
    u32 real = __real_Nearobj_pick_nearest(actor);

    if (foe_mode == 0) {
        if (real != 0) log_target(real);
        return real;
    }
    if (foe_mode == 2) return 0;
    if (D_8009F108[0x3C0 * foe_slot] & 3) {
        fprintf(stderr, "live: the staged target's record was taken\n");
        exit(9);
    }
    memcpy(D_8009F108 + 0x3C0 * foe_slot + 0x14, foe_at, sizeof(foe_at));
    return PS1_A(D_8009F108 + 0x3C0 * foe_slot);
}

static void before_pass(void) {
    if (getenv("BOSS_PROBE")) {
        extern void gpu_select_set_unseen(int);
        gpu_select_set_unseen(1);
    }
    static int begun;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 tgt = (u32)Nearobj_target[0];
    const u8 *t = tgt != 0 ? PS1_P(u8, tgt) : NULL;
    const s16 *view = MEMMAP_PTR(SCRATCHPAD(8)); /* the matrix the pass drew with: its third row looks ahead */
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
        if (getenv("BOSS_PROBE")) {
            s16 life = 0;
            if (t) memcpy(&life, t + 0x6E, sizeof(life));
            fprintf(log_file(), "B %d %d\n", Game_work[0x51], life);
        }
        if (t != NULL) memcpy(at_foe, t + 0x14, 6);
        memcpy(&g108, Player_work + 0x108, 2);
        memcpy(&held, Player_work + 0x11C, 2);
        pc_aim_crosshair(&cross);
        fprintf(log_file(), "P %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", pc_hooks_frames_completed(),
                Game_work[0], Game_stage, D_800C4C48[0], window_up(), pl->kind, pl->f09, held, pl->f174 & 0xC0, pl->life, pl->pos.x, pl->pos.y, pl->pos.z,
                pl->rot.y & 0xFFF, g108, tgt, t != NULL ? t[2] : -1, at_foe[0], at_foe[1], at_foe[2], (Hud_drawn_gauges[0] & 2) != 0, D_800A396C[0],
                Camera_shot_pitch_enabled[0], *(s16 *)&PLW_U8(0x3E0), *(s16 *)&PLW_U8(0x3E2), *(s16 *)&PLW_U8(0x3E4), pc_aim_on(), cross.yaw, cross.pitch, choice_op(), (s8)Start_menu_step[0], pc_pad_mask(),
                *(u16 *)&PLW_U8(0x116) & 0xFFF, view[6], view[8]);
    }
    begun = 1;
    if (calm) {
        for (int i = 0; i < 16; i++) D_8009F108[0x3C0 * i] = 0;
        for (int i = 0; i < 4; i++) Pool_class40_records[0x5A4 * i] = 0;
        if (pl->life > 0 && pl->life < pl->life_max) pl->life = pl->life_max;
    }
    for (int i = 0; i < 16; i++) {
        u8 *foe = D_8009F108 + 0x3C0 * i;
        s16 life;

        if (!(foe[0] & 3)) {
            still_at[i][0x18] = 0;
            continue;
        }
        memcpy(&life, foe + 0x6E, 2);
        if (tough && life > 0) memcpy(foe + 0x6E, &(s16){1000}, 2);
        if (!still || still_at[i][0x18] != 1 || still_at[i][0x19] != foe[1]) {
            memcpy(still_at[i], foe + 0x14, 0x18);
            still_at[i][0x18] = 1;
            still_at[i][0x19] = foe[1];
        } else {
            /* not its height: it may jump */
            memcpy(foe + 0x14, still_at[i], 2);
            memcpy(foe + 0x18, still_at[i] + 4, 2);
            memcpy(foe + 0x1C, still_at[i] + 8, 4);
            memcpy(foe + 0x24, still_at[i] + 16, 4);
        }
    }
    if (pinned) {
        /* the walk keeps a place of its own and copies it over the other */
        pl->pos.x = pl->savedPos.x = pin_at[0];
        pl->pos.z = pl->savedPos.z = pin_at[1];
        pl->fix.x = pl->savedFix.x = pin_at[0] * 0x10000;
        pl->fix.z = pl->savedFix.z = pin_at[1] * 0x10000;
    }
    if (weapon_next != 0) {
        extern void Stage_sync_player_sounds(void);

        /* the new weapon's program is read over the one in his hand: that one is put away until it is there (START takes it off too) */
        if (PLW_U8(0x170) != 0 && PLW_U8(0x170) != weapon_next) weapon_wait = 60;
        PLW_U8(0x172) = (u8)weapon_next;
        PLW_U8(0x170) = weapon_wait ? 0 : (u8)weapon_next;
        Stage_sync_player_sounds();
        PLW_U8(0x44F) = 1;
        PLW_U8(0x4FA + weapon_next * 8) = 200;
        PLW_U8(0x4FB + weapon_next * 8) = 0;
        weapon_next = 0;
    } else if (weapon_wait != 0 && --weapon_wait == 0) {
        PLW_U8(0x170) = PLW_U8(0x172);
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
    if (sscanf(word, "*talk:%d,%d", &n, &d) == 2) {
        Player_post_request(0, n, 0, d);
        return 1;
    }
    if (sscanf(word, "*hands:%d", &n) == 1) {
        PLW_U8(0xBD) = (u8)((PLW_U8(0xBD) & 0x9F) | n);
        return 1;
    }
    if (strcmp(word, "*calm") == 0) {
        calm = 1;
        return 1;
    }
    if (strcmp(word, "*pin") == 0 || strcmp(word, "*pin:0") == 0) {
        pinned = word[4] == '\0';
        pin_at[0] = pl->pos.x;
        pin_at[1] = pl->pos.z;
        return 1;
    }
    if (strcmp(word, "*now") == 0) {
        if (!press_now) pads_next = pc_hooks_set_pads_update(pads_now);
        press_now = 1;
        return 1;
    }
    if (strcmp(word, "*tough") == 0) {
        tough = 1;
        return 1;
    }
    if (strcmp(word, "*still") == 0 || strcmp(word, "*still:0") == 0) {
        still = word[6] == '\0';
        return 1;
    }
    if (sscanf(word, "*lockon:%d", &n) == 1) {
        extern s8 Game_manual_aim_forced[];

        Game_manual_aim_forced[0] = n == 0;
        return 1;
    }
    if (strcmp(word, "*unarmed") == 0) {
        ((PL_WORK *)Player_work)->f171 = 0;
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
    if (sscanf(word, "*fight:%d", &n) == 1) {
        static const PcOptionId ids[] = {PC_OPT_SCHEME, PC_OPT_RUN_AND_SHOOT, PC_OPT_FAST_LOADING, PC_OPT_SAVE_ANYWHERE,
                                         PC_OPT_PLAY_TIMER, PC_OPT_SKIP_CUTSCENES, PC_OPT_MASH_TEXT, PC_OPT_LONG_DROPS};
        if (pc_option_set(PC_OPT_SCHEME, n)) exit(8);
        if (n) {
            for (size_t i = 1; i < SDL_arraysize(ids); i++) if (pc_option_set(ids[i], 1)) exit(8);

            pc_option_moment(PC_OPTION_NEXT_LOAD); /* apply fast loading after the recorded approach */
        }
        pc_option_moment(PC_OPTION_ON_CLOSE);
        fprintf(log_file(), "O %u", pc_hooks_frames_completed());
        for (size_t i = 0; i < SDL_arraysize(ids); i++) fprintf(live_log, " %d", pc_option(ids[i]));
        fprintf(live_log, "\n");
        return 1;
    }
    if (sscanf(word, "*scheme:%d", &n) == 1) {
        if (pc_option_set(PC_OPT_SCHEME, n) != 0) exit(8);
        pc_option_moment(PC_OPTION_ON_CLOSE); /* as the Options screen does when it closes */
        return 1;
    }
    return 0;
}

/* lock: the game has a target; nolock: it has none; choice: a list of answers waits; actN: his action is N. */
static int extra_state(const char *state, int *is) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int here = !at_title && Game_work[0] == 3 && pl->kind == 1;

    if (strcmp(state, "lock") == 0) *is = here && Nearobj_target[0] != 0;
    else if (strcmp(state, "nolock") == 0) *is = here && Nearobj_target[0] == 0;
    else if (strcmp(state, "choice") == 0) *is = Game_work[0] == 3 && choice_op() != 0;
    else if (strncmp(state, "act", 3) == 0) *is = here && pl->f09 == atoi(state + 3);
    else return 0;
    return 1;
}
