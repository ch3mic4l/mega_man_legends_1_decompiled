#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "plwork.h"
#include "memmap.h"
#include "pc_hooks.h"
#ifdef MUTANT
void swapped_turn(u8 *);
#endif
#include "seekrec.h"
#ifdef CONTROL
#define BEGIN() ((void)0)
#define END() ((void)0)
#else
#define BEGIN() pc_hook_run_begin(a)
#define END() pc_hook_run_end(a)
#endif
#include "../src/pc/features/run_shoot.h"

void Actor_action_choose_idle(u8 *);
void Actor_action_choose_by_facing(u8 *);
void Actor_action_choose_followup(u8 *);
void Actor_action_held_turn(u8 *);
void Actor_action_check_aim_exit(u8 *);
void Actor_action_aim_target(u8 *);
void Actor_action_turn_in_place(u8 *);
void Weapon_step_normal_attack(u8 *);
s32 Map_clip_wall_left_bottom(s16 *, s32);
void Map_part_slope_height(s16 *, u16);

enum { UP=1, LEFT=2, DOWN=4, RIGHT=8, FIRE=16, SPECIAL=32, JUMP=64, AIM=128, WALK=256 };
static PL_WORK player;
static u8 *const a = (u8 *)&player;
static int moves, distance, interaction;
static s16 scratch[512];
s32 Nearobj_target[1];
u32 Hud_drawn_gauges[1];
s8 Game_manual_aim_forced[1], Game_aim_pitch_button_select[1];
void Camera_reset_aim_view(void) {}
int pc_hook_manual_aim(void *rec, int *manual) { return 0; }
void pc_hook_aim_pitch(void *rec, int lock_on) {}
s32 Stage_trigger_actor_can_use(u8 *actor);
void Camera_set_aim_pitch(s32 pitch, s32 unused) {}
s32 Math_bearing_between_positions(void *from, void *to) { return 0x200; }
s32 Math_pitch_between_positions(void *from, void *to) { return 0xC40; }
#define HALF(off) (*(s16 *)(a + (off)))

/* Synthetic weapon rows, target acceptance and heading displacement.
 * No shared game RAM or disc data. */
u8 Weapon_attack_rows[144], Weapon_attack_start_frames[144], Weapon_idle_start_allowed[144];
u8 Weapon_turn_allowed[144], Weapon_attack_charge_flags[144], Weapon_attack_base_frames[144];
u8 Weapon_attack_end_frames[144], D_800C1B93[1], D_800C4C48[1];
s32 Actor_test_pool_room(void) { return 1; }
s32 Weapon_get_attack_frame_offset(u8 *p, s32 slot) { return 0; }
void Actor_anim_start(void *p, u32 key, s32 entry) { }
void Actor_anim_select(void *p, s32 mode, u32 key, s32 entry) { }
void Sound_queue_command(u16 id, s32 x, s32 y) {}
s32 Actor_seek_target(u8 *p) { ((SeekRec *)p)->target = interaction; return interaction; }
void Actor_move_by_heading(u8 *p, s32 forward, s32 up, s32 side) {
    moves++;
    distance += forward;
    HALF(0x14) += side;
    HALF(0x18) += forward;
}
void *ps1_to_host(u32 addr) {
    assert(addr - SCRATCHPAD(0) < sizeof(scratch));
    return (u8 *)scratch + (addr - SCRATCHPAD(0));
}

static void reset(void) {
    memset(a, 0, sizeof(player));
    player.btn_forward = UP;
    player.btn_side_left = LEFT;
    player.btn_back = DOWN;
    player.btn_side_right = RIGHT;
    player.btn_normal_attack = FIRE;
    player.btn_special_attack = SPECIAL;
    player.btn_jump = JUMP;
    player.btn_aim = AIM;
    player.btn_modifier = WALK;
    player.f170 = 11;
    player.f171 = 1;
    HALF(0x130) = LEFT;
    HALF(0x132) = RIGHT;
    HALF(0x552) = 24;
    Weapon_attack_rows[12] = Weapon_idle_start_allowed[12] = Weapon_turn_allowed[12] = 1;
    a[0x175] = 7;
    HALF(0x4FA) = HALF(0x502) = 9;
    distance = moves = interaction = 0;
}

static void pad(int held) {
    HALF(0x11E) = held & ~HALF(0x11C);
    HALF(0x11C) = held;
}

/* The chooser sees interaction acceptance before any fire starter.
 * Compare both interaction outcomes with the no-hook executable. */
static void controls(int enabled) {
    int inputs[] = {FIRE, UP|SPECIAL, UP|SPECIAL|FIRE, UP|JUMP|FIRE, UP|AIM|FIRE,
                    WALK|SPECIAL, UP|FIRE, UP|FIRE};
    pc_run_shoot_set(enabled);
    for (unsigned i = 0; i < sizeof(inputs)/sizeof(*inputs); ++i) {
        reset();
        if (i == 0) player.f171 = 0; /* Kick hit consumes the impulse. */
        interaction = i >= 6 ? i - 5 : 0;
        pad(inputs[i]);
        BEGIN();
        Actor_action_choose_idle(a);
        END();
        if (i == 0) {
            assert(a[9] == 0 && a[0x174] == 0x82);
            a[0x198] = 1;
            Weapon_step_normal_attack(a);
            assert(distance == -0x300 && moves == 1);
        }
        if (i == 3) assert(a[9] == 7);
        if (i == 4) assert(a[9] == 14);
        if (interaction) assert(!a[9] && !a[0x174]);
        fwrite(a, sizeof(player), 1, stdout);
    }
}

static void script(int dir, int firing, int enabled) {
    reset();
    pc_run_shoot_set(enabled);
    pad(dir | (firing == 1 ? FIRE : 0));
    BEGIN();
    Actor_action_choose_idle(a);
    if (a[9] == 2) Actor_action_turn_in_place(a);
    END();
    if (enabled || !firing) {
        assert(a[9] == 2 && HALF(0x44) == 0x200);
        assert((a[0x174] & 0x80) == (firing == 1 ? 0x80 : 0));
    }
    fwrite(a, sizeof(player), 1, stdout);
    for (int t = 0; t < 8; ++t) {
        pad(dir | (firing ? FIRE : 0));
        if (a[0x174] & 0x80) {
            if (a[0x178] == 4) a[0x103] = 0xff;
            Weapon_step_normal_attack(a);
        }
        BEGIN();
        if (a[9] == 2) {
            Actor_action_choose_by_facing(a);
            a[0xA7] = 0xff;
            if (a[9] == 2) Actor_action_turn_in_place(a);
        }
        END();
        fwrite(a, sizeof(player), 1, stdout);
        if (!enabled && firing) continue;
        assert(a[9] == 2 && HALF(0x44) == 0x200 && moves == t+2);
        assert(distance == moves * 0x200 && !a[0x198]);
        if (firing && t >= 1) assert((a[0x174] & 0x86) == 0x86);
        /* Feed the stepped displacement to real wall and ramp primitives. */
        s16 box[] = {0, 32, 0, 32, 0, 16};
        scratch[0xC0/2] = distance / 256;
        scratch[0xC4/2] = 4;
        assert(Map_clip_wall_left_bottom(box, 0x50) != 0);
        Map_part_slope_height(box, 0x0a);
        assert(box[4] == distance / 512);
    }
    assert(HALF(0x502) == 9);
}

void Actor_action_choose_standing(u8 *);
void Actor_action_choose_after_side_step(u8 *);
void Actor_action_side_step(u8 *);
void Actor_action_walk(u8 *);
void Weapon_step_special_attack(u8 *);
int Actor_try_weapon_request(u8 *, int);

enum { REST, WALKING, RUNNING, TURNING, AIR, TURN_FROM_REST, LOCKED };
/* Repeat the baseline pad matrix. Simulate the airborne request gate
 * without terrain, and drive the animation end cues explicitly. */
static void trace(int dir, int start, int hold, int weapon, int enabled) {
    reset();
    player.btn_turn_left = 512;
    if (!weapon) player.f171 = 0;
    int fire = weapon == 11 ? SPECIAL : FIRE;
    int stance = start == TURN_FROM_REST ? player.btn_turn_left : start == LOCKED ? AIM : 0;
    int direction = dir | (start == WALKING ? WALK : 0);
    /* Start turning or aiming with no direction. Fire before moving,
     * including a released tap with the attack still active. */
    int move_at = stance ? (hold == 2 ? 2 : 4) : start == REST ? 0 : -8;
    Nearobj_target[0] = start == LOCKED ? SCRATCHPAD(0) : 0;
    Hud_drawn_gauges[0] = 2;
    int active = 0;
    for (int t = -8; t < 26; ++t) {
        pad(stance | (t < move_at ? 0 : direction) |
            (start == TURNING && t >= -2 && t < 14 ? 512 : 0) |
            (t >= 0 && t < hold ? fire : 0));
        if (start == AIR && t == -2) a[9] = 8;
        if (a[0x174] & 0xc0) {
            a[0x103] = 255;
            if (a[0x174] & 64) Weapon_step_special_attack(a);
            else Weapon_step_normal_attack(a);
        }
        if (stance && (t == 0 || (t == move_at && weapon == 1))) {
            assert(a[9] == (start == LOCKED ? 14 : 4));
            if (t == move_at) assert(a[0x174] & 0x80);
        }
        BEGIN();
        switch (a[9]) {
        case 0: Actor_action_choose_idle(a); break;
        case 1: Actor_action_choose_standing(a); break;
        case 2: Actor_action_choose_by_facing(a); break;
        case 4: Actor_action_choose_followup(a); break;
        case 6: Actor_action_choose_after_side_step(a); break;
        case 8: if (a[0x112] != 2) Actor_try_weapon_request(a, 2); break;
        case 14: Actor_action_check_aim_exit(a); break;
        }
        if (a[9] == 2) {
            a[0xa7] = 255;
            Actor_action_turn_in_place(a);
        } else if (a[9] == 1) Actor_action_walk(a);
        else if (a[9] == 4) Actor_action_held_turn(a);
        else if (a[9] == 6) Actor_action_side_step(a);
        else if (a[9] == 14) Actor_action_aim_target(a);
        END();
        if (start == LOCKED) {
            assert(a[9] == 14 && !distance && !HALF(68) && !HALF(72));
            assert(HALF(0x10A) == 0x200);
        }
        active |= a[0x174] & 0xc0;
        fwrite(a, sizeof(player), 1, stdout);
        fwrite(&distance, sizeof(distance), 1, stdout);
    }
    if (enabled && weapon == 1 && start != AIR) assert(active == 0x80);
}

void Actor_action_stand(u8 *);
void Actor_action_snap_turn(u8 *);

enum { L1 = 512, R1 = 1024, PASSES = 60 };
static const int dirs[] = {UP, LEFT, DOWN, RIGHT, UP|LEFT, UP|RIGHT, DOWN|LEFT, DOWN|RIGHT};
static const int starts[] = {0, L1, R1, WALK|UP, WALK|DOWN, UP, LEFT, DOWN, RIGHT,
                             WALK|LEFT, WALK|RIGHT, JUMP};
#define STARTS (sizeof starts / sizeof *starts)

static void step(int input) {
    pad(input);
    a[0xa7] = a[0x103] = 255;
    if (a[0x174] & 128) Weapon_step_normal_attack(a);
    BEGIN();
    switch (a[9]) {
    case 0: Actor_action_choose_idle(a); break;
    case 1: Actor_action_choose_standing(a); break;
    case 2: Actor_action_choose_by_facing(a); break;
    case 4:
#ifdef MUTANT
        if (input & FIRE) { swapped_turn(a); break; }
#endif
        Actor_action_choose_followup(a); break;
    case 5: break;
    case 6: Actor_action_choose_after_side_step(a); break;
    default: assert(0);
    }
    switch (a[9]) {
    case 0: Actor_action_stand(a); break;
    case 1: Actor_action_walk(a); break;
    case 2: Actor_action_turn_in_place(a); break;
    case 4: Actor_action_held_turn(a); break;
    case 5: Actor_action_snap_turn(a); break;
    case 6: Actor_action_side_step(a); break;
    case 7: case 8: break;
    default: assert(0);
    }
    END();
    /* Synthetic ground contact after the jump starter. Keep pad history. */
    if (a[9] == 7 || a[9] == 8) {
        a[9] = 0;
        HALF(10) = 0;
    }
}

static void prepare(int start) {
    reset();
    player.btn_turn_left = L1;
    player.btn_turn_right = R1;
    for (int i = 0; i < 4; i++) step(start);
}

static unsigned draw(unsigned *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return *seed >> 16;
}

static int twins(unsigned seed, int random, int enabled) {
    unsigned state = seed;
    int start = starts[seed % STARTS];
    int dir = dirs[seed / STARTS % 8] | (seed / STARTS / 8 % 2 ? WALK : 0);
    int inputs[PASSES], keys = 0;
    for (int t = 0; t < PASSES; t++) {
        if (random) {
            if (!t || draw(&state) % 4 == 0) {
                keys = draw(&state) % 5 ? dirs[draw(&state) % 8] : 0;
                if (draw(&state) & 1) keys |= WALK;
                keys |= (draw(&state) % 3) * L1;
                if (draw(&state) % 5 == 0) keys |= JUMP;
                if (draw(&state) & 1) keys |= FIRE;
            }
        } else {
            keys = (start & (L1 | R1 | JUMP)) | (t < 2 ? start & ~JUMP : dir);
            if (!t || seed / STARTS / 16) keys |= FIRE;
        }
        inputs[t] = keys;
        /* A new jump with fire follows BASE weapon priority. Exercise that
         * combination separately below. Keep fire on all held-jump passes. */
        if ((keys & JUMP) && !((t ? inputs[t-1] : start) & JUMP))
            inputs[t] &= ~FIRE;
    }
    int reference[PASSES][12];
    for (int fire = 0; fire <= 1; fire++) {
        pc_run_shoot_set(enabled && fire);
        prepare(start);
        for (int t = 0; t < PASSES; t++) {
            step(fire ? inputs[t] : inputs[t] & ~FIRE);
            int movement[] = {a[9], a[10], a[11], a[0x112], HALF(68), HALF(72),
                              HALF(20), HALF(22), HALF(24), HALF(86), HALF(0x116), moves};
            if (!enabled) {
                fwrite(a, sizeof(player), 1, stdout);
            } else if (!fire) {
                memcpy(reference[t], movement, sizeof movement);
            } else if (memcmp(reference[t], movement, sizeof movement)) {
                fprintf(stderr, "%s seed=%u first pass=%d prefix:", random ? "random" : "matrix", seed, t);
                for (int j = 0; j <= t; j++) fprintf(stderr, " %x", inputs[j]);
                fprintf(stderr, "\n");
                return 1;
            }
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    int enabled = argc > 1 && strcmp(argv[1], "enabled") == 0;
#ifdef NORMAL
    reset();
    pc_run_shoot_set(enabled);
    HALF(0x136) = WALK;
    pad(WALK | FIRE);
    a[0x174] = 0x86;
    assert(Stage_trigger_actor_can_use(a) == enabled);
    pad(WALK);
    assert(!Stage_trigger_actor_can_use(a));
    HALF(0x11E) = WALK;
    a[0x177] = 2;
    assert(!Stage_trigger_actor_can_use(a));
    a[0x177] = 0;
    a[0x174] = 0x40;
    assert(!Stage_trigger_actor_can_use(a));
    a[0x174] = 0x80;
    player.f171 = 0;
    assert(!Stage_trigger_actor_can_use(a));
#endif
    if (argc == 3 && strcmp(argv[2], "controls")) {
        int random = !strcmp(argv[2], "random");
        unsigned n = random ? 2000 : STARTS * 32;
        for (unsigned i = 0; i < n; i++) if (twins(i, random, enabled)) return 1;
        return 0;
    }
    int directions[] = {UP, LEFT, DOWN, RIGHT, UP|LEFT, UP|RIGHT, DOWN|LEFT, DOWN|RIGHT};
    controls(enabled);
    /* With a fresh jump press, compare the whole actor to the unhooked
     * trace from each start, including walking and holding a turn. */
    for (unsigned i = 0; i < STARTS; ++i) {
        if (starts[i] == JUMP) continue;
        prepare(starts[i]);
        step(JUMP | FIRE | WALK | UP | RIGHT | R1);
        fwrite(a, sizeof(player), 1, stdout);
    }
    for (int i = 0; i < 8; ++i) {
        for (int start = REST; start <= LOCKED; ++start) {
            for (int walk = 0; walk <= (start >= TURN_FROM_REST); ++walk) {
                int dir = directions[i] | (walk ? WALK : 0);
                for (int hold = 2; hold <= 24; hold += 22) {
                    trace(dir, start, hold, 0, enabled);
                    trace(dir, start, hold, 11, enabled);
                    if (argc <= 2 || start == AIR || start == LOCKED)
                        trace(dir, start, hold, 1, enabled);
                }
            }
        }
    }
    if (argc > 2) return 0;
    for (int dir = UP; dir <= RIGHT; dir *= 2)
        for (int firing = 0; firing <= 2; ++firing)
            script(dir, firing, enabled);
    return 0;
}
