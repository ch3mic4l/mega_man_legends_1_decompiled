/* 2.0 mouse and right-stick aim (src/pc/features/aim/) under scripted host input: the handlers of the game's aim hooks are called as the
 * game calls them, on a player record of this file's own. Expected values are worked out by hand from aim.h and input.h. */
#include "padinput.h"

#include "../features/aim/aim.h"
#include "../features/input/input_sdl.h"
#include "plwork.h"

#include <stdio.h>
#include <string.h>

static PL_WORK rec;

/* the record's halfwords PL_WORK does not name (PS1-layout): the aim pitch, its speed, and the four input words */
enum { PITCH = 0x108, PITCH_SPEED = 0x10C, INPUT = 0x11C };

static s32 r16(int off) {
    s16 v;

    memcpy(&v, (u8 *)&rec + off, 2);
    return v;
}

static void w16(int off, s32 v) {
    s16 h = (s16)v;

    memcpy((u8 *)&rec + off, &h, 2);
}

static void push(SDL_Event *e, SDL_EventType type) {
    e->type = type;
    CHECK(SDL_PushEvent(e));
}

static void focus(int gained) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    push(&e, gained ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST);
}

static void motion(float x, float y) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    e.motion.xrel = x;
    e.motion.yrel = y;
    push(&e, SDL_EVENT_MOUSE_MOTION);
}

static void settings(int mouse, int mouse_invert, int stick, int stick_invert) {
    PcInputSettings s = {mouse, stick, mouse_invert, stick_invert};

    pc_input_settings(&s);
}

enum { SCENE, PLAY };

/* One pass of the game loop: a vblank, the top of the pass (pc_game's features_pass), then Player_step_input: on its pad branch it copies
 * the pad's row into the record and reaches PC_HOOK(player_input); a scene, a menu or a text box takes another branch. */
static void game_pass(int play, int held) {
    int i;

    frame();
    pc_aim_pass();
    pc_input_pass();
    if (play) {
        for (i = 0; i < 4; i++) w16(INPUT + 2 * i, held);
        pc_aim_player_input(&rec);
    }
}

/* `pitch`: how far up he aims; the game's own pitch has up negative */
static int aim_is(int heading, int pitch) {
    if (rec.rot.y == heading && pc_aim_pitch() == -pitch) return 1;
    fprintf(stderr, "  heading 0x%X up %d, wanted 0x%X %d\n", (unsigned)rec.rot.y, -(int)pc_aim_pitch(), (unsigned)heading, pitch);
    return 0;
}

/* the shot's rotation (the heading and what PC_HOOK(shot_pitch) answers) is the crosshair's, its pitch is `want` (the player's own but in a
 * lock), and the crosshair is shown or not */
static int shot_goes(int shown, int want) {
    PcAimCrosshair cross;
    int pitch = 0x7777;

    pc_aim_crosshair(&cross);
    return pc_aim_shot_pitch(&pitch) == 1 && pitch == cross.pitch && pitch == want && cross.yaw == rec.rot.y && cross.shown == shown;
}
static int shot_is_crosshair(int shown) {
    return shot_goes(shown, (int)pc_aim_pitch());
}

enum { TURN_LEFT = 0x0004, TURN_RIGHT = 0x0008, FORWARD = 0x1000, FIRE = 0x8000, LOCK = 0x0100, STANCE = 0x0200 };

static void test_off(SDL_Window *window) {
    PcAimCrosshair cross;
    int v = 0x7777;

    CHECK(!pc_aim_on());
    focus(1);
    motion(40, -10);
    game_pass(PLAY, TURN_LEFT | FORWARD);
    /* nothing is captured or changed, and no hook answers */
    CHECK(!pc_input_mouse_captured() && !SDL_GetWindowRelativeMouseMode(window));
    CHECK(aim_is(0x0FF0, 0) && r16(INPUT) == (TURN_LEFT | FORWARD) && r16(INPUT + 2) == (TURN_LEFT | FORWARD));
    CHECK(pc_aim_shot_pitch(&v) == 0 && v == 0x7777);
    CHECK(pc_aim_manual(&rec, &v) == 0 && v == 0x7777);
    w16(PITCH, 0x77);
    w16(PITCH_SPEED, 9);
    pc_aim_stance_pitch(&rec, 0);
    pc_aim_stance_pitch(&rec, 1);
    CHECK(r16(PITCH) == 0x77 && r16(PITCH_SPEED) == 9 && pc_aim_pitch() == 0);
    pc_aim_crosshair(&cross);
    CHECK(!cross.shown);
}

static void test_mouse(void) {
    static const int moves[] = {3, -7, 100, 0, -4101, 4096, 1};
    int heading = 0x0FF0, i;

    pc_aim_set(1);
    CHECK(pc_aim_on() && pc_input_mouse_captured());
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0FF0, 0));

    /* a turn lands in the pass after the motion, whole, once: right is a larger heading, modulo a full turn; up is up */
    motion(40, -10);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0018, 10) && shot_is_crosshair(1));
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0018, 10));
    heading = 0x0018;
    for (i = 0; i < (int)SDL_arraysize(moves); i++) {
        motion((float)moves[i], 0);
        game_pass(PLAY, 0);
        heading = (heading + moves[i]) & 0xFFF;
        CHECK(aim_is(heading, 10));
    }
    /* motion of several vblanks is one turn; the hook reached twice in a pass (it is not) would not turn twice */
    motion(5, 0);
    frame();
    motion(6, 0);
    frame();
    motion(7, 0);
    game_pass(PLAY, 0);
    heading = (heading + 18) & 0xFFF;
    CHECK(aim_is(heading, 10));
    pc_aim_player_input(&rec);
    CHECK(aim_is(heading, 10));

    /* the sum over many passes, with a sensitivity that leaves a fraction every pass: 300 counts at 50 % are 150 units, none lost */
    settings(50, 0, 100, 0);
    for (i = 0; i < 300; i++) {
        int before = rec.rot.y;

        motion(1, -1);
        game_pass(PLAY, 0);
        CHECK(((rec.rot.y - before) & 0xFFF) == (i & 1));
    }
    heading = (heading + 150) & 0xFFF;
    CHECK(aim_is(heading, 160));
    /* the option rows: sensitivity 200 %, and invert */
    settings(200, 1, 100, 0);
    motion(-10, -10);
    game_pass(PLAY, 0);
    heading = (heading - 20) & 0xFFF;
    CHECK(aim_is(heading, 140));
    settings(100, 0, 100, 0);

    /* both limits of the pitch: it stops there and comes back at once */
    motion(0, -371);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, 0x1FF));
    motion(0, -1);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, 0x200) && shot_is_crosshair(1));
    motion(0, -5000);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, 0x200));
    motion(0, 3);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, 0x1FD));
    motion(0, 30000);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, -0x200) && shot_is_crosshair(1));
    motion(0, -2);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, -0x1FE));

    /* the game's own turn buttons are taken out of all four input words, look or not; the others stay: he walks and fires as he aims */
    motion(9, 0);
    game_pass(PLAY, TURN_LEFT | FORWARD | FIRE);
    heading = (heading + 9) & 0xFFF;
    CHECK(aim_is(heading, -0x1FE) && shot_is_crosshair(1));
    for (i = 0; i < 4; i++) CHECK(r16(INPUT + 2 * i) == (s16)(FORWARD | FIRE));
    game_pass(PLAY, TURN_LEFT | TURN_RIGHT);
    for (i = 0; i < 4; i++) CHECK(r16(INPUT + 2 * i) == 0);
    CHECK(aim_is(heading, -0x1FE));
    /* no look: the heading is left as the game wrote it, also a negative one; the next look turns from there */
    rec.rot.y = -0x80;
    game_pass(PLAY, 0);
    CHECK(aim_is(-0x80, -0x1FE));
    motion(1, 0);
    game_pass(PLAY, 0);
    CHECK(aim_is(0xF81, -0x1FE));
    rec.rot.y = 0x0800;
}

static void test_stance_and_lock(void) {
    int v;

    game_pass(PLAY, 0);
    /* the stance's manual path: whatever its entry and its pitch buttons wrote, the record's pitch is the 2.0 pitch and its speed 0 */
    w16(PITCH, 0x77);
    w16(PITCH_SPEED, 9);
    pc_aim_stance_pitch(&rec, 0);
    CHECK(r16(PITCH) == 0x1FE && r16(PITCH_SPEED) == 0 && shot_is_crosshair(1));
    /* manual unless the lock-on button is held */
    w16(INPUT, FORWARD);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 1);
    w16(INPUT, FORWARD | LOCK);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 0);
    /* locked on, the game moves its pitch towards the target: the shot and the crosshair take it, the player's own pitch stays */
    w16(PITCH, 0x1C0);
    w16(PITCH_SPEED, 9);
    pc_aim_stance_pitch(&rec, 1);
    CHECK(r16(PITCH) == 0x1C0 && r16(PITCH_SPEED) == 9 && aim_is(0x0800, -0x1FE) && shot_goes(1, 0x1C0));
    /* the look moves his own meanwhile; the next step of the lock is what the shot takes */
    motion(0, -10);
    game_pass(PLAY, LOCK);
    CHECK(aim_is(0x0800, -0x1F4));
    w16(PITCH, 0x1A0);
    pc_aim_stance_pitch(&rec, 1);
    CHECK(aim_is(0x0800, -0x1F4) && shot_goes(1, 0x1A0));
    /* the target is gone while the button is held, or it is let go: the stance's manual path, his own pitch at once, with what he moved */
    motion(0, -4);
    game_pass(PLAY, LOCK);
    CHECK(shot_is_crosshair(1));
    pc_aim_stance_pitch(&rec, 0);
    CHECK(aim_is(0x0800, -0x1F0) && r16(PITCH) == 0x1F0 && shot_is_crosshair(1));
    /* let go out of a lock into a walk: no stance step comes any more */
    w16(PITCH, 0x1C0);
    pc_aim_stance_pitch(&rec, 1);
    CHECK(shot_goes(1, 0x1C0));
    game_pass(PLAY, 0);
    CHECK(shot_is_crosshair(1));
    /* a scene or a menu takes the pad away in the lock: the pass it stops in is the lock's last */
    pc_aim_stance_pitch(&rec, 1);
    CHECK(shot_goes(1, 0x1C0));
    game_pass(SCENE, 0);
    game_pass(SCENE, 0);
    CHECK(shot_goes(0, 0x1F0));
    /* placed at a spawn point out of a lock */
    game_pass(PLAY, LOCK);
    pc_aim_stance_pitch(&rec, 1);
    pc_aim_player_placed(&rec);
    CHECK(shot_goes(0, 0));
    motion(0, 0x1F0);
    game_pass(PLAY, 0);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0800, -0x1F0) && shot_is_crosshair(1));
}

static void test_ignored(void) {
    PcAimCrosshair cross;
    int i;

    /* a scene or a text box (the game does not read the pad for him): the look of those passes never arrives, not even afterwards */
    pc_input_set_screen(PC_INPUT_TEXT);
    for (i = 0; i < 3; i++) {
        motion(30, -5);
        game_pass(SCENE, 0);
        CHECK(aim_is(0x0800, -0x1F0));
    }
    pc_aim_crosshair(&cross);
    CHECK(!cross.shown);
    pc_input_set_screen(PC_INPUT_PLAY);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0800, -0x1F0));
    motion(1, 0);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0801, -0x1F0) && shot_is_crosshair(1));
    /* a menu: the mouse is let go; even a pass that reads the pad gets nothing */
    pc_input_set_screen(PC_INPUT_MENU);
    CHECK(!pc_input_mouse_captured());
    motion(30, -5);
    game_pass(PLAY, 0);
    motion(30, -5);
    game_pass(SCENE, 0);
    CHECK(aim_is(0x0801, -0x1F0));
    pc_input_set_screen(PC_INPUT_PLAY);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0801, -0x1F0));
    /* without the focus */
    focus(0);
    motion(30, -5);
    game_pass(PLAY, 0);
    focus(1);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0801, -0x1F0));
    /* placed at a spawn point, and the option switched: the pitch starts at 0 */
    pc_aim_player_placed(&rec);
    CHECK(aim_is(0x0801, 0));
    motion(0, -7);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0801, 7));
    pc_input_scheme(0);
    pc_aim_set(0);
    pc_input_scheme(1);
    pc_aim_set(1);
    CHECK(aim_is(0x0801, 0));
    PcAimCrosshair reset;
    pc_aim_crosshair(&reset);
    CHECK(!reset.shown);
    pc_input_scheme(0);
}

/* A fraction of a unit never crosses a pass that did not read the pad (the m7-aim20a review's finding 1); between passes that read it, it
 * stays. At 50 % a count is half a unit. `text`: a text box is up during the ignored pass; else a scene, on the play screen. */
static void fraction_case(int text) {
    int heading = rec.rot.y, pitch = (int)pc_aim_pitch(), i;

    game_pass(PLAY, 0);
    /* half a unit in a pass that reads the pad is kept, and makes one unit with the next pass's half */
    motion(1, -1);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, pitch));
    motion(1, -1);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading + 1, pitch + 1));
    /* half a unit arrives in a pass that does not read the pad; the first pass that reads it again brings half a unit of its own:
     * no turn, the old half is gone (kept, the two would be a unit); its own half stays for the pass after it */
    if (text) pc_input_set_screen(PC_INPUT_TEXT);
    motion(1, -1);
    game_pass(SCENE, 0);
    if (text) pc_input_set_screen(PC_INPUT_PLAY);
    motion(1, -1);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading + 1, pitch + 1));
    motion(1, -1);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading + 2, pitch + 2));
    /* a half left by the last pass that read the pad does not cross the ignored passes either */
    motion(1, -1);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading + 2, pitch + 2));
    if (text) pc_input_set_screen(PC_INPUT_TEXT);
    for (i = 0; i < 2; i++) game_pass(SCENE, 0);
    if (text) pc_input_set_screen(PC_INPUT_PLAY);
    motion(1, -1);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading + 2, pitch + 2));
    /* back to where he was: that pass's half and five counts the other way are two whole units */
    motion(-5, 5);
    game_pass(PLAY, 0);
    CHECK(aim_is(heading, pitch));
}

static void test_fraction(void) {
    settings(50, 0, 100, 0);
    fraction_case(0);
    fraction_case(1);
    settings(100, 0, 100, 0);
}

/* `n` passes in play with these buttons held; 1 when the crosshair was shown (1) or hidden (0) after every one of them. */
static int passes_show(int n, int held, int shown) {
    int i, all = 1;

    for (i = 0; i < n; i++) {
        game_pass(PLAY, held);
        all &= shot_is_crosshair(shown);
    }
    return all;
}

/* The stick's crosshair (aim.h): shown while he aims and for 30 passes after, never while he only walks. The crosshair is asked here before
 * the top of the next pass has closed the pass (the game asks after it): a pass that aims shows one game_pass later, and the 30 count from there.
 * His record is what the top of a pass finds, so what the pass before left: a stance byte set here before a game_pass is "he stood in it when the
 * last pass ended", and that game_pass shows it; cleared, the next game_pass is the first of the 30. */
static void test_stick_crosshair(VPad *pad) {
    static const int fires[] = {0x80, 0x40, 0xC0};
    int i;

    /* one pass with the stick just out of its dead zone of 8000, too little to turn him: the stick looks now, not the mouse */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 9000);
    game_pass(PLAY, FORWARD);
    CHECK(!pc_input_look_mouse() && pc_input_look_stick() && pc_input_stick_there());
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    /* that pass and 30 more, walking or standing; the 31st has none, nor has any pass in which he only walks, jumps or turns with the buttons */
    CHECK(passes_show(1, 0, 1) && !pc_input_look_stick());
    CHECK(passes_show(15, FORWARD, 1) && passes_show(15, 0, 1));
    CHECK(passes_show(1, FORWARD, 0));
    CHECK(passes_show(60, FORWARD | TURN_LEFT, 0) && passes_show(5, 0, 0));
    /* inside the dead zone the stick aims at nothing */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 7900);
    CHECK(passes_show(3, FORWARD, 0) && !pc_input_look_stick());
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    /* the aim stance, for as long as he stands in it and 30 passes more */
    rec.f09 = 0x0E;
    game_pass(PLAY, 0);
    CHECK(passes_show(50, 0, 1));
    rec.f09 = 0;
    CHECK(passes_show(30, FORWARD, 1) && passes_show(1, FORWARD, 0));
    /* a weapon's action, the buster's or the special weapon's: while it runs and 30 passes more. The fire button alone, with no action, is none */
    for (i = 0; i < (int)SDL_arraysize(fires); i++) {
        rec.f174 = (s8)fires[i];
        game_pass(PLAY, FIRE);
        CHECK(passes_show(40, FIRE, 1));
        rec.f174 = 0;
        CHECK(passes_show(30, 0, 1) && passes_show(1, 0, 0));
    }
    CHECK(passes_show(40, FIRE, 0));
    rec.f174 = 0x3F;        /* the other bits of the byte are no weapon's action */
    CHECK(passes_show(3, 0, 0));
    rec.f174 = 0;
    /* a pass that did not read the pad for him aims at nothing: the stick held through a scene, the stance's byte left in the record */
    game_pass(SCENE, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    rec.f09 = 0x0E;
    for (i = 0; i < 3; i++) game_pass(SCENE, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    rec.f09 = 0;
    CHECK(passes_show(3, 0, 0));
    /* the clock runs through a text or a scene. A short one: back within the second, from the second pass that reads the pad again (the mouse's rule) */
    rec.f09 = 0x0E;
    game_pass(PLAY, 0);
    rec.f09 = 0;
    game_pass(PLAY, 0);                           /* the first pass after the stance: 1 */
    for (i = 0; i < 5; i++) game_pass(SCENE, 0);  /* 2 .. 6 */
    CHECK(shot_is_crosshair(0));
    CHECK(passes_show(1, 0, 0));                  /* 7, and the pass before it read no pad */
    CHECK(passes_show(23, 0, 1));                 /* 8 .. 30 */
    CHECK(passes_show(1, 0, 0));
    /* a long one: none afterwards, until he aims again */
    rec.f09 = 0x0E;
    game_pass(PLAY, 0);
    rec.f09 = 0;
    for (i = 0; i < 31; i++) game_pass(SCENE, 0);
    CHECK(passes_show(4, FORWARD, 0));
    /* the mouse and back: with the mouse always, with the stick again only while he aims; no mark of the mouse's stays */
    motion(3, 0);
    game_pass(PLAY, 0);
    CHECK(pc_input_look_mouse() && passes_show(60, FORWARD, 1));
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, -20000);
    game_pass(PLAY, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, 0);
    CHECK(!pc_input_look_mouse() && passes_show(31, 0, 1) && passes_show(10, FORWARD, 0));
    /* the option switched while it shows: he has not aimed since */
    rec.f09 = 0x0E;
    game_pass(PLAY, 0);
    rec.f09 = 0;
    CHECK(passes_show(2, 0, 1));
    pc_input_scheme(0);
    pc_aim_set(0);
    pc_input_scheme(1);
    pc_aim_set(1);
    CHECK(passes_show(5, FORWARD, 0));
    motion(2, 0);                                 /* as test_stick left it: the mouse looks */
    game_pass(PLAY, 0);
}

/* No gamepad is open (padinput.c calls it before it attaches one): nothing but the mouse's rule, whatever he does. */
void test_aim_no_pad(void) {
    SDL_Window *window = SDL_CreateWindow("pc_padinput aim, no pad", 64, 64, 0);

    CHECK(window != NULL);
    if (window == NULL) return;
    frame();
    pc_input_attach(window);
    pc_input_steer(1);
    settings(100, 0, 100, 0);
    memset(&rec, 0, sizeof(rec));
    rec.btn_normal_attack = FIRE;
    pc_input_scheme(1);
    pc_aim_set(1);
    CHECK(!pc_input_stick_there());
    rec.f09 = 0x0E;
    rec.f174 = (s8)0x80;
    CHECK(passes_show(40, FIRE, 0));
    motion(2, 0);
    game_pass(PLAY, 0);
    CHECK(passes_show(40, FIRE, 1));
    rec.f09 = 0;
    rec.f174 = 0;
    CHECK(passes_show(40, 0, 1));
    pc_input_scheme(0);
    pc_aim_set(0);
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_steer(0);
    pc_input_attach(NULL);
    SDL_DestroyWindow(window);
    frame();
}

/* a gamepad's stance button locks on alone, whatever the stick does and whatever looked last; the same button of the keyboard does not */
static void test_pad_lock(VPad *pad) {
    int v = 7;

    motion(1, 0);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 1);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 0);
    motion(1, 0);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 0);
    /* let go on the pad, the game's word still has it: its last pass locks too */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 0);
    game_pass(PLAY, 0);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 1);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 1);
    /* a press of either trigger levels his aim, once: the stick moves it from there, in the hold and after it */
    motion(0, -50);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_pitch() == -50);
    game_pass(PLAY, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    motion(0, -7);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_pitch() == -7);
    motion(0, -5);
    game_pass(PLAY, STANCE | LOCK);
    CHECK(pc_aim_pitch() == -12);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
    game_pass(PLAY, 0);
    CHECK(pc_aim_pitch() == -12);
    /* the other trigger is not the stance's */
    vaxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767);
    game_pass(PLAY, STANCE | LOCK);
    CHECK(pc_aim_pitch() == 0);
    /* the stance's trigger levels also when it comes second */
    motion(0, -9);
    game_pass(PLAY, LOCK);
    CHECK(pc_aim_pitch() == -9);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    game_pass(PLAY, STANCE | LOCK);
    CHECK(pc_aim_pitch() == 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
    game_pass(PLAY, LOCK);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 1);
    vaxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0);
    game_pass(PLAY, 0);
    motion(-1, 0);    /* the first look's one unit; the second was made in the lock and turned nothing */
    game_pass(PLAY, 0);
}

/* The look does not turn him in a pass whose lock follows a target, with either device's button and however fast it is; without the lock it does,
 * from the heading the lock left. A heading outside 0..0xFFF comes back as the game wrote it. */
static void test_lock_heading(VPad *pad) {
    int heading = rec.rot.y, held, v;

    for (held = LOCK; held <= STANCE; held += STANCE - LOCK) {
        if (held == STANCE) vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
        rec.rot.y = -0x80;
        motion(300, 0);
        game_pass(PLAY, held | STANCE);
        CHECK(rec.rot.y == 300 - 0x80);
        CHECK(pc_aim_manual(&rec, &v) == 1 && v == 0 && rec.rot.y == -0x80);
        pc_aim_stance_pitch(&rec, 1);
        CHECK(rec.rot.y == -0x80);
        /* the lock turned him: a pass without a look leaves that, asked twice too */
        rec.rot.y = 0x0340;
        game_pass(PLAY, held | STANCE);
        CHECK(pc_aim_manual(&rec, &v) == 1 && v == 0 && pc_aim_manual(&rec, &v) == 1 && rec.rot.y == 0x0340);
        /* no target: the game does not ask, the look turns him */
        motion(300, 0);
        game_pass(PLAY, held | STANCE);
        pc_aim_stance_pitch(&rec, 0);
        CHECK(rec.rot.y == 0x0340 + 300);
        if (held == STANCE) vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
        game_pass(PLAY, 0);
    }
    /* the keyboard's stance alone follows nothing */
    motion(-300, 0);
    game_pass(PLAY, STANCE);
    CHECK(pc_aim_manual(&rec, &v) == 1 && v == 1 && rec.rot.y == 0x0340);
    game_pass(PLAY, 0);
    rec.rot.y = (s16)heading;
}

/* the two buttons as the game's word has them: from the bytes the game reads (psx-spx: byte 3, bit 0 is L2, bit 1 is R2, 0 is held) */
static int port_word(void) {
    return ((port1[3] & 1) ? 0 : LOCK) | ((port1[3] & 2) ? 0 : STANCE);
}

/* One pass as the game makes it near an enemy: its word is the port's, `lag` passes old (0 or 1); its stance step follows the target unless
 * PC_HOOK(aim_manual) says manual. The mouse looks 10 up. Returns 1 when it was manual. */
static int foe_pass(int lag) {
    static int last;
    int manual = 7, now, i;

    motion(0, -10);
    frame();
    now = port_word();
    pc_aim_pass();
    pc_input_pass();
    for (i = 0; i < 4; i++) w16(INPUT + 2 * i, lag ? last : now);
    last = now;
    pc_aim_player_input(&rec);
    CHECK(pc_aim_manual(&rec, &manual) == 1);
    pc_aim_stance_pitch(&rec, !manual);
    return manual;
}

/* A key and a gamepad hold the same button, then the gamepad lets go (`unplug`: is unplugged) while the key stays down: the word never
 * drops the button, but two passes later it is the key's alone, and his aim the mouse's again. `sc`/`trigger`: the stance's button or the
 * lock-on's, which locks with the key too, but no longer levels. */
static void key_and_pad_case(SDL_Scancode sc, SDL_GamepadAxis trigger, int unplug, int lag) {
    int stance = trigger == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, bit = stance ? STANCE : LOCK, i, before;
    VPad pad = {NULL, 0};

    CHECK(vattach(&pad, "padinput aim gamepad") == 0);
    if (pad.joy == NULL) return;
    pc_aim_player_placed(&rec);
    foe_pass(lag);
    foe_pass(lag);
    /* the key alone: the mouse's pitch stays, every pass */
    key(sc, 1);
    for (i = 0; i < 4; i++) {
        before = (int)pc_aim_pitch();
        CHECK(foe_pass(lag) == (stance || (lag && i == 0)) && pc_aim_pitch() == before - 10);
    }
    /* the gamepad too: it locks on and levels */
    vaxis(&pad, trigger, 32767);
    for (i = 0; i < 4; i++) CHECK(foe_pass(lag) == 0 && pc_aim_pitch() == 0);
    if (unplug) vdetach(&pad);
    else vaxis(&pad, trigger, 0);
    foe_pass(lag);
    foe_pass(lag);
    for (i = 0; i < 6; i++) {
        before = (int)pc_aim_pitch();
        CHECK(foe_pass(lag) == stance && pc_aim_pitch() == before - 10);
        CHECK(port_word() == bit && r16(INPUT) == bit);
    }
    key(sc, 0);
    foe_pass(lag);
    foe_pass(lag);
    CHECK(port_word() == 0);
    if (!unplug) vdetach(&pad);
}

static void test_key_and_pad(void) {
    int i, heading = rec.rot.y;

    for (i = 0; i < 4; i++) {
        key_and_pad_case(SDL_SCANCODE_2, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, i & 1, i >> 1);
        key_and_pad_case(SDL_SCANCODE_1, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, i & 1, i >> 1);
    }
    pc_aim_player_placed(&rec);
    rec.rot.y = (s16)heading;
    w16(PITCH, 0);
    game_pass(PLAY, 0);
}

static void test_stick(VPad *pad) {
    int i;

    /* the right stick is a rate: the same angle every pass, 0x48 at the edge; while it is held the crosshair is there */
    game_pass(PLAY, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    for (i = 1; i <= 60; i++) {
        game_pass(PLAY, 0);
        CHECK(aim_is((0x0801 + 72 * i) & 0xFFF, 0));
    }
    CHECK(shot_is_crosshair(1));
    rec.rot.y = 0x0100;
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, -32768);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0100 - 72, 0));
    /* up is up; both limits */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, -32768);
    for (i = 1; i <= 8; i++) {
        game_pass(PLAY, 0);
        CHECK(aim_is(0x0100 - 72, i < 8 ? 72 * i : 0x200));
    }
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, 32767);
    for (i = 1; i <= 16; i++) game_pass(PLAY, 0);
    CHECK(aim_is(0x0100 - 72, -0x200) && shot_is_crosshair(1));
    /* the stick's own option rows: 50 %, inverted */
    settings(100, 0, 50, 1);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0100 - 72, -0x200 + 36));
    settings(100, 0, 100, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, 0);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0100 - 72, -0x200 + 36) && shot_is_crosshair(1));    /* just let go: within its second */
    /* a scene ignores the stick too */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    for (i = 0; i < 3; i++) game_pass(SCENE, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0100 - 72, -0x200 + 36));
    /* the mouse moves: its crosshair is back */
    motion(2, 0);
    game_pass(PLAY, 0);
    CHECK(aim_is(0x0100 - 70, -0x200 + 36) && shot_is_crosshair(1));
    test_stick_crosshair(pad);
}

void test_aim(VPad *pad) {
    SDL_Window *window = SDL_CreateWindow("pc_padinput aim", 64, 64, 0);

    CHECK(window != NULL);
    if (window == NULL) return;
    frame();
    pc_input_attach(window);
    pc_input_steer(1);      /* these passes are play: the game reads the pad for him (the title and what comes before play: actions.c) */
    settings(100, 0, 100, 0);
    memset(&rec, 0, sizeof(rec));
    rec.rot.y = 0x0FF0;
    rec.btn_turn_left = TURN_LEFT;
    rec.btn_turn_right = TURN_RIGHT;
    rec.btn_forward = FORWARD;
    rec.btn_normal_attack = FIRE;
    rec.btn_snap_turn = LOCK;
    rec.btn_aim = STANCE;

    test_off(window);
    test_mouse();
    test_stance_and_lock();
    test_ignored();
    test_fraction();
    test_pad_lock(pad);
    test_lock_heading(pad);
    test_key_and_pad();
    test_stick(pad);

    pc_aim_set(0);
    CHECK(!pc_input_mouse_captured());
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_steer(0);
    pc_input_attach(NULL);
    SDL_DestroyWindow(window);
    frame();
}
