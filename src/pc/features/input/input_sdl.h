#ifndef PC_FEATURES_INPUT_SDL_H
#define PC_FEATURES_INPUT_SDL_H

#include "bind.h"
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
/* The mouse button that is OK while a prompt is up, numbered likewise: its own, or Cross's while OK is not bound by itself. A wheel, which
 * cannot be held, only when there is no button. */
int pc_input_mouse_ok_source(void);
/* Those of them that a mouse button bound to OK holds too. */
u16 pc_input_mouse_ok_mask(void);
/* A key or a gamepad button bound to OK went down. Without the focus it is no press. */
void pc_input_ok_press(void);
/* After each vblank's pad refresh: the wheel's holds run on, and a trigger bound to OK is looked at (it has no button event). */
void pc_input_vblank(void);
/* Releases the mouse buttons and forgets motion and presses; bindings, settings and wants stay. */
void pc_input_reset(void);

/* The gate of bind.h's capture, in pad_sdl.c's way of every input. An event it takes goes no further. */
bool pc_input_gate_event(const SDL_Event *event);
/* What the gate lets through of a gamepad's button (its number, or a trigger's after them) and of its left stick (axis 0 x, 1 y). */
int pc_input_gate_pad(SDL_Gamepad *pad, int source, int pressed);
int pc_input_gate_stick(SDL_Gamepad *pad, int axis, int value);
/* A key event the window's own keys (Escape, F11) must not act on: it is the capture's. */
bool pc_input_owns_key(const SDL_Event *event);
void pc_input_capture_vblank(void);

#endif /* PC_FEATURES_INPUT_SDL_H */
