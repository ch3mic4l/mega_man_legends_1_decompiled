#ifndef PC_PADINPUT_H
#define PC_PADINPUT_H

#include "common.h"

#include <SDL3/SDL.h>

/* What the files of pc_padinput share (padinput.c has the program, its pads and its checks). */

void padinput_check(int ok, const char *what, const char *file, int line);
#define CHECK(c) padinput_check((c) != 0, #c, __FILE__, __LINE__)

/* An attached virtual gamepad: button index = SDL_GamepadButton, axis index = SDL_GamepadAxis. */
typedef struct {
    SDL_Joystick *joy;
    SDL_JoystickID id;
} VPad;

/* port 1's receive buffer: the bytes the game reads */
extern u8 port1[8];

/* The pending events go to the input layer, then the clock moves to the next vblank (which refreshes port1). */
void frame(void);
void key(SDL_Scancode sc, int down);
void vbutton(VPad *p, SDL_GamepadButton b, int down);
void vaxis(VPad *p, SDL_GamepadAxis a, int value);
/* Plugs in one more gamepad of the test's own (0, or -1), and unplugs it: the input layer has seen the hot-plug event when they return. */
int vattach(VPad *p, const char *name);
void vdetach(VPad *p);

/* base_pad.c: random host input; the pad bytes must be those of the 1.0 input code. `pad` is the one gamepad open. */
void test_base_pad(VPad *pad);

/* actions.c: the 2.0 actions, driven by scripted keys, buttons, wheel, motion, sticks and focus losses; it binds inputs of its own. */
void test_actions(VPad *pad);

/* aim.c: 2.0 mouse and right-stick aim, its hook handlers driven by scripted motion and stick values on a player record of its own. */
void test_aim(VPad *pad);
/* The same before any gamepad is attached: the stick's crosshair needs one. */
void test_aim_no_pad(void);

#endif /* PC_PADINPUT_H */
