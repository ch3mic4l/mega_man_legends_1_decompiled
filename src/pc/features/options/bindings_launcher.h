#ifndef PC_BINDINGS_LAUNCHER_H
#define PC_BINDINGS_LAUNCHER_H

#include "../../game/user_config.h"

/* The bindings model (bindings.h) for the launcher, before the game's input layer runs: the same table, rules and settings lines, so the
 * launcher shows the input that will press each button. Nothing is put into force: the game's start does that (pc_bindings_start). No game
 * header here: the launcher is C++. `button` is a PS1 button's number (pc_user_button_name). */

#ifdef __cplusplus
extern "C" {
#endif

/* Reads the bindings of `config`; the changes go into it, and the launcher saves it. A bad line gets its warning at the game's start. */
void pc_bindings_open(PcUserConfig *config);
/* The names of the button's inputs as the settings file has them ("Return, Keypad Enter"), "None" for none. Valid until the next call. */
const char *pc_bindings_shown(int button, int gamepad);
/* Gives the button an input: a key's SDL scancode, or a gamepad button's SDL number + 1 (the triggers: SDL_GAMEPAD_BUTTON_COUNT + 1 and
 * + 2). A button that had it gets what this one had, and pc_bindings_message tells. 0, or -1 when refused, with the reason there. */
int pc_bindings_take(int button, int gamepad, int input);
/* The button's default again; a swap likewise. */
int pc_bindings_put_back(int button, int gamepad);
/* The defaults of every button and of OK on the keyboard and the gamepad; the mouse, which the launcher does not show, stays. */
void pc_bindings_put_back_all(void);
/* The line to show: why something was refused, or which row has the input; "" for nothing. */
const char *pc_bindings_message(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_BINDINGS_LAUNCHER_H */
