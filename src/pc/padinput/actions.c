/* The 2.0 input layer (src/pc/features/input/) under scripted host input: look from the mouse and the right stick, OK from each device, mouse
 * and wheel bindings, the captured mouse and focus loss. Expected values are worked out by hand from input.h. */
#include "padinput.h"

#include "../features/input/input_sdl.h"
#include "pad.h"
#include "pad_sdl.h"

#include <stdio.h>
#include <string.h>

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

static void click(int button, int down) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    e.button.button = (Uint8)button;
    e.button.down = down != 0;
    push(&e, down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP);
}

static void wheel(float y, SDL_MouseWheelDirection direction) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    e.wheel.y = y;
    e.wheel.direction = direction;
    push(&e, SDL_EVENT_MOUSE_WHEEL);
}

/* one pass of the game loop: a vblank, then the layer's values for the pass */
static void pass(void) {
    frame();
    pc_input_pass();
}

static int look_is(int x, int y) {
    if (pc_input_look_x() == x && pc_input_look_y() == y) return 1;
    fprintf(stderr, "  look %d %d, wanted %d %d\n", (int)pc_input_look_x(), (int)pc_input_look_y(), x, y);
    return 0;
}

static int ok_is(int pressed, int held) {
    return pc_input_ok_pressed() == pressed && pc_input_ok_held() == held;
}

/* a gamepad button down and up with no vblank between: both events are queued, and SDL's state is "up" again */
static void tap(VPad *pad, SDL_GamepadButton b) {
    vbutton(pad, b, 1);
    SDL_UpdateGamepads();
    vbutton(pad, b, 0);
    SDL_UpdateGamepads();
}

/* port 1 as the game reads it, for this mask */
static int pad_is(u16 mask) {
    return port1[0] == 0x00 && port1[1] == 0x41 && port1[2] == (u8)~mask && port1[3] == (u8)(~mask >> 8);
}

static void settings(int mouse, int mouse_invert, int stick, int stick_invert) {
    PcInputSettings s = {.mouse_sensitivity = mouse, .stick_sensitivity = stick, .mouse_invert_y = mouse_invert, .stick_invert_y = stick_invert};

    pc_input_settings(&s);
}

static void test_mouse_look(SDL_Window *window) {
    /* nobody asks: nothing is captured, collected or shown */
    focus(1);
    motion(50, 50);
    click(SDL_BUTTON_LEFT, 1);
    pass();
    CHECK(!pc_input_mouse_captured() && !SDL_GetWindowRelativeMouseMode(window));
    CHECK(look_is(0, 0) && ok_is(0, 0) && pad_is(0));
    click(SDL_BUTTON_LEFT, 0);
    focus(0);
    pass();

    /* wanted, but the window has no focus */
    pc_input_want(PC_INPUT_AIM, PC_INPUT_LOOK);
    motion(50, 50);
    pass();
    CHECK(!pc_input_mouse_captured() && look_is(0, 0));
    focus(1);
    pass();
    /* wanted and focused, but the look steers nothing yet (the title, the scene before the player has him): the mouse stays the player's own, its
     * motion nobody's */
    CHECK(!pc_input_mouse_captured() && !SDL_GetWindowRelativeMouseMode(window) && look_is(0, 0));
    motion(70, 30);
    pass();
    CHECK(!pc_input_mouse_captured() && look_is(0, 0));
    pc_input_steer(1);
    CHECK(pc_input_mouse_captured() && SDL_GetWindowRelativeMouseMode(window));
    pass();
    CHECK(look_is(0, 0));
    /* back on the title, and into play again: taken at once, and what was moved meanwhile turns nothing */
    pc_input_steer(0);
    CHECK(!pc_input_mouse_captured() && !SDL_GetWindowRelativeMouseMode(window));
    motion(-90, 15);
    pc_input_steer(1);
    CHECK(pc_input_mouse_captured() && SDL_GetWindowRelativeMouseMode(window));
    pass();
    CHECK(look_is(0, 0));

    /* motion is summed over the vblanks of a pass and used once; SDL's y grows downwards, look's upwards */
    motion(10, -4);
    frame();
    motion(5, -6);
    pass();
    CHECK(look_is(15, 10) && pad_is(0));
    pass();
    CHECK(look_is(0, 0));

    /* sensitivity, invert, and the fraction kept for the next pass */
    settings(50, 1, 100, 0);
    motion(3, 3);
    pass();
    CHECK(look_is(1, 1));
    motion(1, 1);
    pass();
    CHECK(look_is(1, 1));
    motion(-4, -4);
    pass();
    CHECK(look_is(-2, -2));
    settings(100, 0, 100, 0);

    /* a text box keeps the mouse; a menu lets it go and its motion never reaches play */
    pc_input_set_screen(PC_INPUT_TEXT);
    CHECK(pc_input_mouse_captured());
    motion(7, 0);
    frame();
    pc_input_set_screen(PC_INPUT_MENU);
    CHECK(!pc_input_mouse_captured() && !SDL_GetWindowRelativeMouseMode(window));
    motion(7, 0);
    pass();
    CHECK(look_is(0, 0));
    pc_input_set_screen(PC_INPUT_PLAY);
    CHECK(pc_input_mouse_captured());
    pass();
    CHECK(look_is(0, 0));

    /* focus loss drops the motion and the mouse; focus takes it back */
    motion(9, 9);
    frame();
    focus(0);
    pass();
    CHECK(!pc_input_mouse_captured() && look_is(0, 0));
    motion(9, 9);
    focus(1);
    pass();
    CHECK(pc_input_mouse_captured() && look_is(0, 0));

    /* a second user keeps the look alive when the first stops */
    pc_input_want(PC_INPUT_SKIP, PC_INPUT_LOOK);
    pc_input_want(PC_INPUT_AIM, 0);
    CHECK(pc_input_mouse_captured());
    pc_input_want(PC_INPUT_SKIP, 0);
    CHECK(!pc_input_mouse_captured());
    motion(9, 9);
    pass();
    CHECK(look_is(0, 0));
}

static void test_stick_look(VPad *pad) {
    pc_input_want(PC_INPUT_AIM, PC_INPUT_LOOK);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, PC_INPUT_STICK_DEAD);
    pass();
    CHECK(look_is(0, 0));
    /* a rate: the same every pass; nothing reaches the pad */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    pass();
    CHECK(look_is(72, 0) && pad_is(0));
    pass();
    CHECK(look_is(72, 0));
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, -32768);
    pass();
    CHECK(look_is(-72, 0));
    /* half way past the dead zone is a quarter of the rate */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 20384);
    pass();
    CHECK(look_is(18, 0));
    /* a corner is no faster than an edge */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, -32767);
    pass();
    CHECK(look_is(50, 50));
    /* up is up unless inverted; the sensitivity is its own */
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    pc_input_want(PC_INPUT_AIM, 0);
    pc_input_want(PC_INPUT_AIM, PC_INPUT_LOOK);
    pass();
    CHECK(look_is(0, 72));
    settings(100, 0, 200, 1);
    pass();
    CHECK(look_is(0, -144));
    /* the mouse adds to it with its own settings */
    motion(3, -5);
    pass();
    CHECK(look_is(3, -139));
    settings(100, 0, 100, 0);
    pc_input_set_screen(PC_INPUT_MENU);
    pass();
    CHECK(look_is(0, 0));
    pc_input_set_screen(PC_INPUT_PLAY);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, 0);
    pass();
    CHECK(look_is(0, 0));
    pc_input_want(PC_INPUT_AIM, 0);
}

static void test_default_ok(VPad *pad) {
    /* a press from before anyone asked is held, not pressed */
    key(SDL_SCANCODE_Z, 1);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_CROSS));
    pc_input_want(PC_INPUT_SKIP, PC_INPUT_OK);
    pass();
    CHECK(ok_is(0, 1));
    key(SDL_SCANCODE_Z, 0);
    pass();
    CHECK(ok_is(0, 0));

    /* Cross's key: pressed for one pass, held until it is up; repeats are no new press */
    key(SDL_SCANCODE_Z, 1);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_CROSS));
    key(SDL_SCANCODE_Z, 1);
    pass();
    CHECK(ok_is(0, 1));
    key(SDL_SCANCODE_Z, 0);
    pass();
    CHECK(ok_is(0, 0));
    /* down and up between two passes is still a press */
    key(SDL_SCANCODE_Z, 1);
    key(SDL_SCANCODE_Z, 0);
    pass();
    CHECK(ok_is(1, 1) && pad_is(0));
    pass();
    CHECK(ok_is(0, 0));
    key(SDL_SCANCODE_X, 1);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_CIRCLE));
    key(SDL_SCANCODE_X, 0);

    /* Cross's gamepad button, here down and up within a pass of two vblanks */
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_CROSS));
    pass();
    CHECK(ok_is(0, 1));
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    pass();
    CHECK(ok_is(0, 0));
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    frame();
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    pass();
    CHECK(ok_is(1, 1));
    pass();
    CHECK(ok_is(0, 0));

    /* the left mouse button: not in play, nor when a text box opens over a held one */
    click(SDL_BUTTON_LEFT, 1);
    pass();
    CHECK(ok_is(0, 0));
    pc_input_set_screen(PC_INPUT_TEXT);
    pass();
    CHECK(ok_is(0, 0));
    click(SDL_BUTTON_LEFT, 0);
    click(SDL_BUTTON_LEFT, 1);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_CROSS));    /* Cross in the game's own menus and text boxes, with 1.0's keys too */
    pass();
    CHECK(ok_is(0, 1));
    pc_input_set_screen(PC_INPUT_PLAY);
    pass();
    CHECK(ok_is(0, 0));
    click(SDL_BUTTON_LEFT, 0);
    pc_input_set_screen(PC_INPUT_MENU);
    click(SDL_BUTTON_LEFT, 1);
    click(SDL_BUTTON_RIGHT, 1);
    pass();
    CHECK(ok_is(1, 1));
    click(SDL_BUTTON_LEFT, 0);
    pass();
    CHECK(ok_is(0, 0));

    /* focus loss lets go of a held button and forgets a press */
    click(SDL_BUTTON_LEFT, 1);
    frame();
    focus(0);
    pass();
    CHECK(ok_is(0, 0));
    focus(1);
    key(SDL_SCANCODE_Z, 1);
    frame();
    focus(0);
    pass();
    CHECK(ok_is(0, 0) && pad_is(0));
    focus(1);
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_want(PC_INPUT_SKIP, 0);
    pass();
}

/* a gamepad's OK is a press however short, and one press only */
static void test_short_press(VPad *pad) {
    SDL_Event e;
    int i;

    pc_input_want(PC_INPUT_SKIP, PC_INPUT_OK);
    pass();
    tap(pad, SDL_GAMEPAD_BUTTON_SOUTH);
    pass();
    CHECK(ok_is(1, 1) && pad_is(0));    /* the pad bytes still miss it, as in 1.0 */
    pass();
    CHECK(ok_is(0, 0));
    tap(pad, SDL_GAMEPAD_BUTTON_EAST);
    pass();
    CHECK(ok_is(0, 0));

    /* a pass that comes after the event and before the vblank has the press; the vblank does not give it again */
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    SDL_UpdateGamepads();
    while (SDL_PollEvent(&e)) pc_pad_sdl_handle_event(&e);
    pc_input_pass();
    CHECK(ok_is(1, 1));
    for (i = 0; i < 4; i++) {
        pass();
        CHECK(ok_is(0, 1) && pad_is(PC_PAD_CROSS));
    }
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    pass();
    CHECK(ok_is(0, 0));

    /* a gamepad that is not open */
    memset(&e, 0, sizeof(e));
    e.gbutton.which = 0x7FFFFFFF;
    e.gbutton.button = SDL_GAMEPAD_BUTTON_SOUTH;
    e.gbutton.down = true;
    push(&e, SDL_EVENT_GAMEPAD_BUTTON_DOWN);
    pass();
    CHECK(ok_is(0, 0));

    /* the mouse's */
    pc_input_set_screen(PC_INPUT_TEXT);
    click(SDL_BUTTON_LEFT, 1);
    click(SDL_BUTTON_LEFT, 0);
    pass();
    CHECK(ok_is(1, 1));
    pass();
    CHECK(ok_is(0, 0));
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_want(PC_INPUT_SKIP, 0);
}

/* without the focus every action is neutral on every pass, whatever is held; the pad bytes are not touched by that */
static void test_unfocused(VPad *pad) {
    int i;

    pc_input_want(PC_INPUT_AIM, PC_INPUT_LOOK | PC_INPUT_OK);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    pass();
    CHECK(look_is(72, 0) && ok_is(1, 1));

    /* a held stick and button */
    focus(0);
    for (i = 0; i < 4; i++) {
        pass();
        CHECK(look_is(0, 0) && ok_is(0, 0) && pad_is(PC_PAD_CROSS));
    }
    /* still held when the focus is back: held, but no new press */
    focus(1);
    pass();
    CHECK(look_is(72, 0) && ok_is(0, 1));
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    pass();
    CHECK(look_is(0, 0) && ok_is(0, 0));

    /* gamepad: a press made without the focus, seen by a pass or not */
    focus(0);
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    pass();
    CHECK(ok_is(0, 0));
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    pass();
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    frame();
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    frame();
    tap(pad, SDL_GAMEPAD_BUTTON_SOUTH);
    focus(1);
    pass();
    CHECK(ok_is(0, 0));

    /* keyboard */
    focus(0);
    key(SDL_SCANCODE_Z, 1);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_CROSS));
    key(SDL_SCANCODE_Z, 0);
    pass();
    key(SDL_SCANCODE_Z, 1);
    key(SDL_SCANCODE_Z, 0);
    focus(1);
    pass();
    CHECK(ok_is(0, 0));

    /* mouse: motion and the left button over a text box */
    pc_input_set_screen(PC_INPUT_TEXT);
    focus(0);
    motion(9, 9);
    click(SDL_BUTTON_LEFT, 1);
    pass();
    CHECK(look_is(0, 0) && ok_is(0, 0));
    focus(1);
    pass();
    CHECK(look_is(0, 0) && ok_is(0, 0));
    click(SDL_BUTTON_LEFT, 0);
    focus(0);
    frame();
    click(SDL_BUTTON_LEFT, 1);
    click(SDL_BUTTON_LEFT, 0);
    focus(1);
    pass();
    CHECK(ok_is(0, 0));

    /* the values of the last pass go at once */
    click(SDL_BUTTON_LEFT, 1);
    pass();
    CHECK(ok_is(1, 1));
    focus(0);
    frame();
    CHECK(look_is(0, 0) && ok_is(0, 0));
    focus(1);
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_want(PC_INPUT_AIM, 0);
    pass();
}

/* the vblanks, of the next n, on which port 1 shows exactly `mask` (bit 0: the first) */
static u32 vblanks_with(u16 mask, int n) {
    u32 seen = 0;
    int i;

    for (i = 0; i < n; i++) {
        frame();
        if (pad_is(mask)) seen |= 1u << i;
    }
    return seen;
}

/* With the same physical edges, changing the owner can affect only the
 * shared click in layout 0. Compare the port bytes every pass. */
static void test_owner_twins(void) {
    u16 baseline[256];
    for (int trial = 0; trial < 2; trial++) {
        u32 seed = 0x7a55;
        int held = 0, text = 0, blocked = 0;
        pc_input_set_screen(PC_INPUT_PLAY);
        for (int i = 0; i < 256; i++) {
            seed = seed * 1664525u + 1013904223u;
            int next = seed >> 29;
            if (trial && (seed & 0x10000)) {
                text = !text;
                blocked = held & 1;
                pc_input_set_screen(text ? PC_INPUT_TEXT : PC_INPUT_PLAY);
            }
            if ((held ^ next) & 1) click(SDL_BUTTON_LEFT, next & 1);
            if ((held ^ next) & 2) click(SDL_BUTTON_RIGHT, (next >> 1) & 1);
            if ((held ^ next) & 4) key(SDL_SCANCODE_W, next >> 2);
            held = next;
            blocked &= held;
            frame();
            u16 mask = (u16)~(port1[2] | (port1[3] << 8));
            if (!trial) baseline[i] = mask;
            u16 expected = baseline[i] & ~PC_PAD_SQUARE;
            if ((held & 1) && !blocked) expected |= text ? PC_PAD_CROSS : PC_PAD_SQUARE;
            if (!pad_is(expected)) {
                fprintf(stderr, "owner twin %d pass %d expected %04x got %04x\n", trial, i, expected, mask);
                CHECK(pad_is(expected));
                break;
            }
        }
        click(SDL_BUTTON_LEFT, 0);
        click(SDL_BUTTON_RIGHT, 0);
        key(SDL_SCANCODE_W, 0);
        frame();
    }
    pc_input_set_screen(PC_INPUT_PLAY);
}

static void test_scheme(VPad *pad) {
    static const char *names[] = {"left", "middle", "right", "x1", "x2"};
    int x, y;
    focus(0);
    focus(1);
    frame();
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_scheme(1);
    test_owner_twins();
    key(SDL_SCANCODE_W, 1);
    key(SDL_SCANCODE_A, 1);
    click(SDL_BUTTON_LEFT, 1);
    click(SDL_BUTTON_RIGHT, 1);
    frame();
    CHECK(pad_is(PC_PAD_UP | PC_PAD_LEFT | PC_PAD_SQUARE | PC_PAD_L2 | PC_PAD_R2));
    pc_input_layout(1);
    frame();
    CHECK(pad_is(PC_PAD_UP | PC_PAD_SQUARE | PC_PAD_L2 | PC_PAD_R2));
    key(SDL_SCANCODE_A, 0);
    key(SDL_SCANCODE_A, 1);
    frame();
    CHECK(pad_is(PC_PAD_UP | PC_PAD_L1 | PC_PAD_SQUARE | PC_PAD_L2 | PC_PAD_R2));
    pc_input_set_screen(PC_INPUT_TEXT);
    pc_input_layout(1);
    frame();
    CHECK(pad_is(PC_PAD_UP | PC_PAD_L2 | PC_PAD_R2));
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_layout(1);
    frame();
    CHECK(pad_is(PC_PAD_UP | PC_PAD_L2 | PC_PAD_R2));
    pc_input_scheme(0);
    frame();
    CHECK(pad_is(0));
    key(SDL_SCANCODE_W, 0);
    key(SDL_SCANCODE_A, 0);
    click(SDL_BUTTON_LEFT, 0);
    click(SDL_BUTTON_RIGHT, 0);
    key(SDL_SCANCODE_W, 1);
    frame();
    CHECK(pad_is(PC_PAD_R1));
    key(SDL_SCANCODE_W, 0);
    frame();
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    vaxis(pad, SDL_GAMEPAD_AXIS_LEFTX, -32768);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    frame();
    CHECK(pad_is(PC_PAD_LEFT | PC_PAD_CROSS));
    pc_input_scheme(1);
    pc_input_layout(1);
    frame();
    pc_pad_sdl_right_stick(&x, &y);
    CHECK(pad_is(0) && x == 0 && y == 0);
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_LEFTX, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    frame();
    pc_pad_sdl_right_stick(&x, &y);
    vaxis(pad, SDL_GAMEPAD_AXIS_LEFTX, -32768);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
    frame();
    pc_pad_sdl_right_stick(&x, &y);
    CHECK(pad_is(PC_PAD_L1) && x == 32767);
    vaxis(pad, SDL_GAMEPAD_AXIS_LEFTX, 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHTX, 0);
    frame();
    pc_input_layout(0);
    pc_input_set_screen(PC_INPUT_TEXT);
    click(SDL_BUTTON_LEFT, 1);
    frame();
    CHECK(pad_is(PC_PAD_CROSS));
    pc_input_set_screen(PC_INPUT_PLAY);
    frame();
    CHECK(pad_is(0));
    click(SDL_BUTTON_LEFT, 0);
    frame();
    for (int i = 1; i <= 32; i++) {
        char number[16];
        snprintf(number, sizeof(number), "button%d", i);
        CHECK(pc_input_bind_mouse(PC_PAD_CIRCLE, i <= 5 ? names[i - 1] : number) == 0);
        click(i, 1);
        frame();
        CHECK(pad_is(PC_PAD_CIRCLE));
        click(i, 0);
        frame();
        CHECK(pad_is(0));
    }
    CHECK(pc_input_bind_mouse(PC_PAD_TRIANGLE, "button32") == 0);
    click(32, 1);
    frame();
    CHECK(pad_is(PC_PAD_CIRCLE | PC_PAD_TRIANGLE));
    click(32, 0);
    frame();
    pc_input_scheme(0);
}

static void test_mouse_bindings(void) {
    int i;

    focus(0);    /* the random input may have left mouse buttons down */
    focus(1);
    frame();
    CHECK(pc_input_bind_mouse(PC_PAD_SQUARE, "left") == 0);
    CHECK(pc_input_bind_mouse(PC_PAD_CROSS, "right") == 0);
    CHECK(pc_input_bind_mouse(PC_PAD_TRIANGLE, "x2") == 0);
    CHECK(pc_input_bind_mouse(PC_PAD_CIRCLE, "button32") == 0);
    CHECK(pc_input_bind_mouse(PC_PAD_L1, "wheel_up") == 0);
    CHECK(pc_input_bind_mouse(PC_PAD_R1, "wheel_down") == 0);
    CHECK(pc_input_bind_mouse(PC_PAD_L2, "Left") == -1);
    CHECK(pc_input_bind_mouse(PC_PAD_L2, "button33") == -1);
    CHECK(pc_input_bind_mouse(PC_PAD_L2, "") == -1);
    CHECK(pc_input_bind_mouse(3, "left") == -1);

    /* a click is the button's press, with the keys and the pad */
    click(SDL_BUTTON_LEFT, 1);
    click(SDL_BUTTON_X2, 1);
    click(32, 1);
    key(SDL_SCANCODE_UP, 1);
    frame();
    CHECK(pad_is(PC_PAD_SQUARE | PC_PAD_TRIANGLE | PC_PAD_CIRCLE | PC_PAD_UP));
    click(SDL_BUTTON_X2, 0);
    click(32, 0);
    click(SDL_BUTTON_MIDDLE, 1);    /* not bound */
    key(SDL_SCANCODE_UP, 0);
    frame();
    CHECK(pad_is(PC_PAD_SQUARE));
    focus(0);
    frame();
    CHECK(pad_is(0));
    focus(1);
    frame();
    CHECK(pad_is(0));

    /* a notch: three vblanks down, three up; two notches are two presses */
    wheel(1, SDL_MOUSEWHEEL_NORMAL);
    CHECK(vblanks_with(PC_PAD_L1, 8) == 0x07);
    wheel(-2, SDL_MOUSEWHEEL_NORMAL);
    CHECK(vblanks_with(PC_PAD_R1, 14) == 0x1C7);
    wheel(1, SDL_MOUSEWHEEL_FLIPPED);
    CHECK(vblanks_with(PC_PAD_R1, 8) == 0x07);
    /* a fine wheel adds up; turning back starts again */
    wheel(0.5f, SDL_MOUSEWHEEL_NORMAL);
    CHECK(vblanks_with(0, 4) == 0x0F);
    wheel(-0.75f, SDL_MOUSEWHEEL_NORMAL);
    CHECK(vblanks_with(0, 4) == 0x0F);
    wheel(-0.25f, SDL_MOUSEWHEEL_NORMAL);
    CHECK(vblanks_with(PC_PAD_R1, 8) == 0x07);
    /* a fast spin: four presses at most */
    wheel(100, SDL_MOUSEWHEEL_NORMAL);
    wheel(3, SDL_MOUSEWHEEL_NORMAL);
    CHECK(vblanks_with(PC_PAD_L1, 32) == 0x1C71C7);

    /* Cross's mouse button is OK in play as well */
    pc_input_want(PC_INPUT_MASH, PC_INPUT_OK);
    click(SDL_BUTTON_RIGHT, 1);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_CROSS));
    click(SDL_BUTTON_RIGHT, 0);
    pass();
    CHECK(ok_is(0, 0) && pad_is(0));

    /* notches turned without the focus go on to the pad, but are no OK when it is back; a new one is */
    CHECK(pc_input_bind_mouse(PC_PAD_CROSS, "wheel_up") == 0);
    focus(0);
    wheel(2, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_CROSS | PC_PAD_L1));
    focus(1);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_CROSS | PC_PAD_L1));
    for (i = 0; i < 12; i++) {
        pass();
        CHECK(ok_is(0, 0));
    }
    wheel(1, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(1, 1));
    pass();
    CHECK(ok_is(0, 1));
    for (i = 0; i < 6; i++) pass();
    /* a part of a notch turned without the focus goes on to the pad as well, and is no part of an OK (m7-input20afix1 review, P3): the
     * quarter that fills the pad's notch presses Cross and no OK; OK counts from zero, so the next three quarters are its notch */
    focus(0);
    wheel(0.75f, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(0, 0) && pad_is(0));
    focus(1);
    wheel(0.25f, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_CROSS | PC_PAD_L1));
    for (i = 0; i < 6; i++) {
        pass();
        CHECK(ok_is(0, 0));
    }
    wheel(0.5f, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(0, 0) && pad_is(0));
    wheel(0.25f, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(1, 1) && pad_is(0));
    pass();
    CHECK(ok_is(0, 1));
    /* a focus change ends the notch's hold, and OK's part does not come back */
    wheel(0.5f, SDL_MOUSEWHEEL_NORMAL);
    focus(0);
    focus(1);
    pass();
    CHECK(ok_is(0, 0));
    wheel(0.5f, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(0, 0) && pad_is(0));
    wheel(0.5f, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_CROSS | PC_PAD_L1));
    for (i = 0; i < 6; i++) pass();
    CHECK(ok_is(0, 0) && pad_is(0));
    CHECK(pc_input_bind_mouse(PC_PAD_CROSS, "right") == 0);
}

static void test_bound_ok(VPad *pad) {
    CHECK(pc_pad_sdl_bind(0, PC_INPUT_OK_BIT, "not a key") == -1);
    CHECK(pc_pad_sdl_bind(0, PC_INPUT_OK_BIT, "Space") == 0);
    CHECK(pc_pad_sdl_bind(1, PC_INPUT_OK_BIT, "east") == 0);
    CHECK(pc_input_bind_mouse(PC_INPUT_OK_BIT, "middle") == 0);
    /* OK is no longer Cross */
    key(SDL_SCANCODE_Z, 1);
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 1);
    click(SDL_BUTTON_RIGHT, 1);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_CROSS));
    key(SDL_SCANCODE_Z, 0);
    vbutton(pad, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    click(SDL_BUTTON_RIGHT, 0);
    pass();
    /* a key of OK alone presses nothing on the pad; a shared button does both */
    key(SDL_SCANCODE_SPACE, 1);
    pass();
    CHECK(ok_is(1, 1) && pad_is(0));
    key(SDL_SCANCODE_SPACE, 0);
    vbutton(pad, SDL_GAMEPAD_BUTTON_EAST, 1);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_CIRCLE));
    vbutton(pad, SDL_GAMEPAD_BUTTON_EAST, 0);
    pass();
    CHECK(ok_is(0, 0));
    /* a short press of the bound button, and of Cross's */
    tap(pad, SDL_GAMEPAD_BUTTON_EAST);
    pass();
    CHECK(ok_is(1, 1) && pad_is(0));
    tap(pad, SDL_GAMEPAD_BUTTON_SOUTH);
    pass();
    CHECK(ok_is(0, 0));
    /* a trigger has no button events: one press from its axis, none if it went down without the focus */
    CHECK(pc_pad_sdl_bind(1, PC_INPUT_OK_BIT, "right_trigger") == 0);
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_R2));
    pass();
    CHECK(ok_is(0, 1));
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    pass();
    CHECK(ok_is(0, 0));
    focus(0);
    pass();
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    SDL_UpdateGamepads();
    focus(1);
    pass();
    CHECK(ok_is(0, 1));
    vaxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    pass();
    CHECK(ok_is(0, 0));
    CHECK(pc_pad_sdl_bind(1, PC_INPUT_OK_BIT, "east") == 0);

    pc_input_set_screen(PC_INPUT_TEXT);
    click(SDL_BUTTON_LEFT, 1);
    pass();
    CHECK(ok_is(0, 0) && pad_is(PC_PAD_SQUARE));
    click(SDL_BUTTON_LEFT, 0);
    click(SDL_BUTTON_MIDDLE, 1);
    pass();
    CHECK(ok_is(1, 1) && pad_is(PC_PAD_CROSS));
    click(SDL_BUTTON_MIDDLE, 0);
    pass();
    CHECK(ok_is(0, 0));
    /* the wheel can be OK: a press with nothing to hold */
    CHECK(pc_input_bind_mouse(PC_INPUT_OK_BIT, "wheel_down") == 0);
    wheel(-1, SDL_MOUSEWHEEL_NORMAL);
    pass();
    CHECK(ok_is(1, 1));
    pass();
    CHECK(ok_is(0, 0));
    CHECK(pc_input_bind_mouse(PC_INPUT_OK_BIT, "none") == 0);
    CHECK(pc_pad_sdl_bind(0, PC_INPUT_OK_BIT, "none") == 0);
    click(SDL_BUTTON_MIDDLE, 1);
    key(SDL_SCANCODE_SPACE, 1);
    pass();
    CHECK(ok_is(0, 0));
    click(SDL_BUTTON_MIDDLE, 0);
    key(SDL_SCANCODE_SPACE, 0);
    pass();
}

/* A click is Cross in every menu and text box, with either scheme's keys; the arrow keys are directions there in 2.0, whose own are W, A, S and D.
 * Whatever is held from one side to the other does nothing before it is let go. */
static void test_menu_keys(void) {
    static const struct {
        SDL_Scancode key;
        u16 bit;
        const char *name;
    } arrow[] = {{SDL_SCANCODE_UP, PC_PAD_UP, "Up"}, {SDL_SCANCODE_DOWN, PC_PAD_DOWN, "Down"}, {SDL_SCANCODE_LEFT, PC_PAD_LEFT, "Left"},
                 {SDL_SCANCODE_RIGHT, PC_PAD_RIGHT, "Right"}};
    static const PcInputScreen screens[] = {PC_INPUT_TEXT, PC_INPUT_MENU};
    int modern, i, s;

    for (modern = 0; modern <= 1; modern++) {
        pc_input_scheme(modern);
        for (s = 0; s < 2; s++) {
            u16 play = modern ? PC_PAD_SQUARE : 0;

            pc_input_set_screen(PC_INPUT_PLAY);
            click(SDL_BUTTON_LEFT, 1);
            frame();
            CHECK(pad_is(play));
            pc_input_set_screen(screens[s]);
            frame();
            CHECK(pad_is(0));
            click(SDL_BUTTON_LEFT, 0);
            click(SDL_BUTTON_LEFT, 1);
            frame();
            CHECK(pad_is(PC_PAD_CROSS));
            pc_input_set_screen(PC_INPUT_PLAY);
            frame();
            CHECK(pad_is(0));
            click(SDL_BUTTON_LEFT, 0);
            click(SDL_BUTTON_LEFT, 1);
            frame();
            CHECK(pad_is(play));
            click(SDL_BUTTON_LEFT, 0);

            for (i = 0; i < 4; i++) {
                u16 in_play = modern ? 0 : arrow[i].bit;

                key(arrow[i].key, 1);
                frame();
                CHECK(pad_is(in_play));
                pc_input_set_screen(screens[s]);
                frame();
                CHECK(pad_is(in_play));    /* 2.0: held since play, not a press here, nor are its repeats */
                push(&(SDL_Event){.key = {.scancode = arrow[i].key, .down = true, .repeat = true}}, SDL_EVENT_KEY_DOWN);
                frame();
                CHECK(pad_is(in_play));
                key(arrow[i].key, 0);
                key(arrow[i].key, 1);
                frame();
                CHECK(pad_is(arrow[i].bit));
                pc_input_set_screen(screens[!s]);    /* from a menu to its question */
                frame();
                CHECK(pad_is(arrow[i].bit));
                pc_input_set_screen(PC_INPUT_PLAY);
                frame();
                CHECK(pad_is(in_play));
                key(arrow[i].key, 0);
                frame();
                CHECK(pad_is(0));
            }
        }
    }
    /* two keys for one direction, and one without the focus */
    pc_input_set_screen(PC_INPUT_MENU);
    key(SDL_SCANCODE_W, 1);
    key(SDL_SCANCODE_UP, 1);
    key(SDL_SCANCODE_W, 0);
    frame();
    CHECK(pad_is(PC_PAD_UP));
    focus(0);
    frame();
    CHECK(pad_is(0));
    focus(1);
    frame();
    CHECK(pad_is(0));
    key(SDL_SCANCODE_UP, 0);
    /* an arrow key the player gave to a button is that button, in play and in menus; the direction keeps its other key */
    for (i = 0; i < 4; i++) {
        CHECK(pc_pad_sdl_bind(0, PC_PAD_CIRCLE, arrow[i].name) == 0);
        for (s = 0; s < 3; s++) {
            pc_input_set_screen(s < 2 ? screens[s] : PC_INPUT_PLAY);
            key(arrow[i].key, 1);
            frame();
            CHECK(pad_is(PC_PAD_CIRCLE));
            key(arrow[i].key, 0);
            frame();
        }
        CHECK(pc_pad_sdl_bind_default(0, PC_PAD_CIRCLE) == 0);
    }
    /* 1.0: a mouse button the player gave to a pad button is that one in menus too; in 2.0 it is OK there */
    CHECK(pc_input_bind_mouse(PC_PAD_CIRCLE, "left") == 0);
    pc_input_set_screen(PC_INPUT_MENU);
    for (modern = 0; modern <= 1; modern++) {
        pc_input_scheme(modern);
        click(SDL_BUTTON_LEFT, 1);
        frame();
        CHECK(pad_is(modern ? PC_PAD_CROSS : PC_PAD_CIRCLE));
        click(SDL_BUTTON_LEFT, 0);
        frame();
    }
    CHECK(pc_input_bind_mouse(PC_PAD_CIRCLE, "none") == 0);
    pc_input_scheme(0);
    pc_input_set_screen(PC_INPUT_PLAY);
    frame();
    CHECK(pad_is(0));
}

void test_actions(VPad *pad) {
    static const u16 bound[] = {PC_PAD_SQUARE, PC_PAD_CROSS, PC_PAD_TRIANGLE, PC_PAD_CIRCLE, PC_PAD_L1, PC_PAD_R1};
    SDL_Window *window = SDL_CreateWindow("pc_padinput actions", 64, 64, 0);
    size_t i;

    CHECK(window != NULL);
    if (window == NULL) return;
    frame();    /* the window's own events */
    pc_input_attach(window);
    test_mouse_look(window);
    test_stick_look(pad);
    test_default_ok(pad);
    test_short_press(pad);
    test_unfocused(pad);

    /* a feature that reads the actions does not change the pad either */
    pc_input_want(PC_INPUT_AIM, PC_INPUT_LOOK | PC_INPUT_OK);
    test_base_pad(pad);
    pc_input_want(PC_INPUT_AIM, 0);

    test_menu_keys();
    test_scheme(pad);
    test_mouse_bindings();
    test_bound_ok(pad);

    CHECK(pc_pad_sdl_bind(0, PC_PAD_R1, "W") == 0);
    CHECK(pc_pad_sdl_bind(0, PC_PAD_SQUARE, "A") == 0);
    for (i = 0; i < SDL_arraysize(bound); i++) CHECK(pc_input_bind_mouse(bound[i], "none") == 0);
    pc_input_set_screen(PC_INPUT_PLAY);
    pc_input_want(PC_INPUT_MASH, 0);
    pc_input_attach(NULL);
    SDL_DestroyWindow(window);
    frame();
    CHECK(pad_is(0));
}
