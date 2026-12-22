#ifndef PC_FEATURES_INPUT_SDL_H
#define PC_FEATURES_INPUT_SDL_H

#include "input.h"

#include <SDL3/SDL.h>

/* The SDL side of the 2.0 actions, for src/pc/sdl/ and the tests. */

/* A wheel notch is a press with no release: it holds its PS1 button this many vblanks, then lets it go as long, so a pass of up to three
 * vblanks sees both. A fast spin is cut at PC_INPUT_WHEEL_MAX notches waiting. */
#define PC_INPUT_WHEEL_VBLANKS 3
#define PC_INPUT_WHEEL_MAX 4
/* [A] the right stick's dead zone, of 32767: about a quarter */
#define PC_INPUT_STICK_DEAD 8000

/* The window whose mouse is captured; NULL before it closes. */
void pc_input_attach(SDL_Window *window);
/* Mouse and focus events; pad_sdl.c hands on every event it gets. */
void pc_input_handle_event(const SDL_Event *event);
/* The PS1 buttons the mouse holds now. */
u16 pc_input_mouse_mask(void);
/* SDL button 1..32, wheel up/down 33/34, or zero. */
int pc_input_mouse_source(u32 bit);
/* Those of them that a mouse button bound to OK holds too. */
u16 pc_input_mouse_ok_mask(void);
/* A key or a gamepad button bound to OK went down. Without the focus it is no press. */
void pc_input_ok_press(void);
/* After each vblank's pad refresh: the wheel's holds run on, and a trigger bound to OK is looked at (it has no button event). */
void pc_input_vblank(void);
/* Releases the mouse buttons and forgets motion and presses; bindings, settings and wants stay. */
void pc_input_reset(void);

#endif /* PC_FEATURES_INPUT_SDL_H */
