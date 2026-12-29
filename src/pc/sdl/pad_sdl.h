#ifndef PC_PAD_SDL_H
#define PC_PAD_SDL_H

#include "pad.h"

#include <SDL3/SDL.h>

/* Keyboard and gamepad input for the pad core (docs/pc-port/clock-and-pad.md, "Clock and pad"): SDL3 events and gamepad state become the 16-bit
 * button mask of src/pc/runtime/pad.h. The frontend owns the event loop: it calls SDL_PollEvent and hands every event to
 * pc_pad_sdl_handle_event; the core asks pc_pad_sdl_mask() at each vblank (pc_pad_sdl_init installs it as the pad source).
 * SDL must have been initialised with SDL_INIT_GAMEPAD (which brings in the events subsystem). Digital pad only (id 0x41):
 * no analog values, no rumble, no DualShock mode. One mapping table per kind lives in pad_sdl.c.
 *
 * Mapping (an [A] choice, psx-spx has none; the table in the doc):
 *   keyboard: arrows = D-pad, Z X A S = CROSS CIRCLE SQUARE TRIANGLE, Q W = L1 R1, 1 2 = L2 R2, Enter = START, Right Shift = SELECT
 *   gamepad: SOUTH/EAST/WEST/NORTH = CROSS/CIRCLE/SQUARE/TRIANGLE, shoulders = L1/R1, BACK/START = SELECT/START, D-pad = D-pad,
 *            stick clicks = L3/R3, triggers = L2/R2 above 50 %, left stick as a second D-pad past the dead zone. */

/* [A] a trigger counts as pressed from this SDL axis value on (the axis runs 0..32767: this is 50.0015 %, "more than half") and
 * the left stick counts as a direction from this distance from the centre on (the dead zone is below it) */
#define PC_PAD_SDL_TRIGGER_MIN 16384
#define PC_PAD_SDL_STICK_MIN 16384
/* gamepads opened at once; their buttons are ORed (any pad drives port 1) */
#define PC_PAD_SDL_MAX_GAMEPADS 4

/* Test-only admission filter. By default (NULL) every gamepad SDL reports is opened, at init and when one is plugged in. A program that
 * must not depend on what is attached to the machine (src/pc/padinput/padinput.c: the headless input test) installs a filter before
 * pc_pad_sdl_init: it is asked once for each gamepad (init's enumeration and every SDL_EVENT_GAMEPAD_ADDED) and a device it refuses is
 * never opened. The game's front end never sets one. The filter stays until it is set again (pc_pad_sdl_quit leaves it). */
typedef bool (*PcPadSdlAdmit)(SDL_JoystickID id, void *user);
void pc_pad_sdl_set_admit_filter(PcPadSdlAdmit admit, void *user);

/* Replace one PS1 button's sources before init. SDL scancode names, SDL button names, left_trigger/right_trigger, or none.
 * Escape and F11 belong to the window. Invalid values return -1 and leave the mapping alone.
 * bit is a PC_PAD_ bit, or PC_INPUT_OK_BIT (../features/input/input.h), which follows CROSS until it is bound. */
int pc_pad_sdl_bind(int gamepad, u32 bit, const char *name);
/* Bind an automatically moved key so Left and Right keep strafing. */
int pc_pad_sdl_moved_key(u32 bit, const char *name);
/* Gives the button its default sources back; OK follows CROSS again. 0, or -1 for a bad bit. */
int pc_pad_sdl_bind_default(int gamepad, u32 bit);

/* For ../features/input/bind.h. A source is an SDL_Scancode or an SDL_GamepadButton; the two triggers come after SDL's buttons. */
#define PC_PAD_SDL_BAD_NAME (-2)
int pc_pad_sdl_source_named(int gamepad, const char *name);           /* "none": SDL's unknown key or invalid button */
const char *pc_pad_sdl_source_name(int gamepad, int source);          /* "" for one without a name */
u32 pc_pad_sdl_row(int index);                                        /* the bits of the mapping table, each once; 0 past the last */
int pc_pad_sdl_default_source(int gamepad, u32 bit, int n, int modern);           /* the n-th; past the last SDL's unknown key or invalid button */
/* The gamepad open in a slot below PC_PAD_SDL_MAX_GAMEPADS, or NULL. */
SDL_Gamepad *pc_pad_sdl_gamepad(int slot);
/* Lets go of every key. */
void pc_pad_sdl_release_keys(void);

/* Current source, including overrides. Trigger ids start at SDL_GAMEPAD_BUTTON_COUNT. */
int pc_pad_sdl_source(int gamepad, u32 bit);
/* OK's: Cross's until OK is bound by itself. SDL's unknown key or invalid button for none. */
int pc_pad_sdl_ok_source(int gamepad);
typedef enum { PC_DEVICE_NONE, PC_DEVICE_PAD, PC_DEVICE_KEY, PC_DEVICE_MOUSE } PcDevice;
PcDevice pc_pad_sdl_device(SDL_GamepadType *type);

/* Opens the gamepads that are present (those the filter admits), clears the keyboard state, installs pc_pad_sdl_mask as the pad core's source. 0, or -1. */
int pc_pad_sdl_init(void);
/* Closes the gamepads and removes the source. */
void pc_pad_sdl_quit(void);
/* Takes keyboard events (SDL_EVENT_KEY_DOWN/UP), a gamepad button going down (for OK's presses only), gamepad hot-plug (SDL_EVENT_GAMEPAD_ADDED/REMOVED) and window focus loss (releases every key);
 * any other event is ignored here. Every event also goes to the 2.0 input layer (../features/input/input_sdl.h), which has the mouse. */
void pc_pad_sdl_handle_event(const SDL_Event *event);
/* The mask now: the held keys ORed with every open gamepad's current state (SDL's state as of its last update) and the mouse buttons
 * the player bound (none by default). */
u16 pc_pad_sdl_mask(void);
void pc_pad_sdl_scheme(int modern);
void pc_pad_sdl_side_buttons(int shoulders);
/* The PC_PAD_ bits the gamepads alone hold now. */
u16 pc_pad_sdl_gamepads(void);
/* 1: an arrow key that has no binding is a direction too. One held as this changes counts from its next press. */
void pc_pad_sdl_menu_arrows(int on);
/* 1 while a key (gamepad 0) or a gamepad button (1) bound to OK is held. */
int pc_pad_sdl_ok(int gamepad);
/* 1 while a key or a gamepad button that the player bound to OK is held: an input of OK's own row, so never one that only follows Cross.
 * What the mask leaves out counts here neither: a key or button held since a binding changed, until it was let go (bind.h). */
int pc_pad_sdl_ok_alone(void);
/* pc_input_ok_bits (../features/input/input.h). */
u16 pc_pad_sdl_ok_bits(void);
/* 1 while OK is bound to a gamepad's trigger and one is held; a button's presses come from its events instead. */
int pc_pad_sdl_ok_trigger(void);
/* The right stick of the open gamepad that pushes it furthest, SDL's axes (-32768..32767, down and right positive); 0, 0 without one. */
void pc_pad_sdl_right_stick(int *x, int *y);
/* The gamepads open now. */
int pc_pad_sdl_gamepad_count(void);

#endif /* PC_PAD_SDL_H */
