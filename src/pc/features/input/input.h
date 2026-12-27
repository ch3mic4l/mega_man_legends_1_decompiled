#ifndef PC_FEATURES_INPUT_H
#define PC_FEATURES_INPUT_H

#include "common.h"

/* The 2.0 actions: look X, look Y and OK (docs/design-2.0/controls.md, "The 2.0 input layer"). Everything else stays a PS1 button of
 * pad_sdl.c. No SDL type here: a feature includes this header alone; the SDL side is input_sdl.h.
 *
 * A feature says what it wants with pc_input_want, says what is on screen with pc_input_set_screen, and calls pc_input_pass once at the
 * start of each pass of the game loop; the values below then hold for that pass. While nobody wants anything the layer collects nothing,
 * the mouse stays free and the pad bytes are 1.0's. The mouse is taken only while the look steers (pc_input_steer). */

/* the binding of OK, beside the 16 PC_PAD_ bits (pc_pad_sdl_bind, pc_input_bind_mouse) */
#define PC_INPUT_OK_BIT 0x10000u

/* actions, for pc_input_want */
#define PC_INPUT_LOOK 1u
#define PC_INPUT_OK 2u

typedef enum {
    PC_INPUT_AIM,
    PC_INPUT_SKIP,
    PC_INPUT_MASH,
    PC_INPUT_USERS
} PcInputUser;

typedef enum {
    PC_INPUT_PLAY,    /* the default */
    PC_INPUT_TEXT,    /* a text box or a prompt waits for OK */
    PC_INPUT_MENU     /* a menu is up: the mouse is released */
} PcInputScreen;

/* `user` wants these actions from now on (0: none). An action nobody wanted before starts empty: no old motion, no old press. */
void pc_input_want(PcInputUser user, u32 actions);
void pc_input_set_screen(PcInputScreen screen);
/* Whether the look steers anything (0 at the start). While it does not, the mouse is the player's own whatever is wanted and whatever is on
 * screen: free, its pointer visible, its motion nobody's. The game says so (pc_main.c: not on the title, nor after it before the player has
 * Mega Man in hand). Motion made before is not there when the mouse is taken. */
void pc_input_steer(int on);
/* Between passes, after the Options page commits the new scheme. */
void pc_input_scheme(int modern);
/* Refresh the owner before SDL dispatch and pad sampling, between frame tops. */
void pc_input_set_owner_poll(void (*poll)(void));
void pc_input_layout(int layout);
void pc_input_pass(void);

/* This pass's look, in the game's angle units (4096 a turn); positive is right and up. Mouse motion since the last pass (100 %: one unit a
 * count) plus the right stick's rate (100 %: up to 0x48 a pass, the game's own fastest turn). Fractions are carried to the next pass. */
s32 pc_input_look_x(void);
s32 pc_input_look_y(void);
/* 1 while the mouse is what looks: the last pass with any look had mouse motion; 0 after a pass the right stick moved alone, and before any.
 * A menu, a focus change or a pass with no look does not change it. */
int pc_input_look_mouse(void);
/* 1 in a pass whose look the right stick had a part in: it was held past its dead zone, however little, and the look was taken (the focus, no
 * menu, LOOK wanted). 0 in every other pass, also in one the mouse moved alone. */
int pc_input_look_stick(void);
/* 1 while a gamepad is open: there is a right stick to look with. */
int pc_input_stick_there(void);
/* The PC_PAD_ bits the gamepads hold now; keys and the mouse do not count. */
u16 pc_input_gamepad_held(void);
/* Drops the fractions of a unit the look keeps from pass to pass (not the motion that arrived since the last pass). A feature whose look of
 * the last pass went nowhere calls it before pc_input_pass: its next look then starts from nothing (2.0 aim, after a scene or a text box). */
void pc_input_look_restart(void);

/* OK: the key, pad button and mouse button bound to `ok`. By default those bound to Cross, and the left mouse button.
 * A mouse button bound to OK (the left one by default) counts only when it goes down while a text box or a menu is up: in play it fires.
 * While the window has no focus every action, look too, is neutral, and what went down then is no press later; a button still held is held.
 * A wheel bound to OK or to Cross counts for OK only what it is turned with the focus: a part of a notch turned without it is forgotten.
 * pressed: went down since the last pass, however short; held: pressed or still down. */
int pc_input_ok_held(void);
int pc_input_ok_pressed(void);
/* The PC_PAD_ bits that inputs bound to OK put into the pad mask of the last vblank, with or without the focus: Cross while OK follows it, none for
 * an input that is OK alone, that button's for one that is OK and a button. */
u16 pc_input_ok_bits(void);

/* 1 while an input the player bound to OK is held that the pad mask does not already give as Cross: OK's own key or gamepad button, and its
 * own mouse button except where the mouse mask makes that one Cross (with a text box or a menu up; pc_input_mouse_mask) and without the focus.
 * 0 while OK follows Cross. For a menu of ours, which takes OK as it takes Cross (the Options pages); nobody has to want OK for it. */
int pc_input_ok_alone(void);

/* 1 while the mouse is in relative mode: LOOK is wanted and steers (pc_input_steer), the window has the focus and no menu is up. */
int pc_input_mouse_captured(void);

typedef struct {
    int mouse_sensitivity, stick_sensitivity;    /* percent */
    int mouse_invert_y, stick_invert_y;
} PcInputSettings;
void pc_input_settings(const PcInputSettings *settings);

/* Binds a mouse button to a PC_PAD_ bit or to PC_INPUT_OK_BIT: left, middle, right, x1, x2, button6 .. button32, wheel_up, wheel_down or none.
 * No PS1 button has a mouse button by default. 0, or -1 for a bad name or bit. */
int pc_input_bind_mouse(u32 bit, const char *name);

#endif /* PC_FEATURES_INPUT_H */
