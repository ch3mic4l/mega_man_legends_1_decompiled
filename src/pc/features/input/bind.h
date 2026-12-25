#ifndef PC_FEATURES_BIND_H
#define PC_FEATURES_BIND_H

#include "common.h"

/* The input layer's bindings for whoever changes them while the game runs (../options/bindings.h): what can be bound, by which input, and
 * the capture of the next press. No SDL type here. An input is a number of its column, PC_BIND_NONE for no input; its name is the one the
 * settings file has. */

typedef enum { PC_BIND_KEYBOARD, PC_BIND_MOUSE, PC_BIND_GAMEPAD, PC_BIND_COLUMNS } PcBindColumn;
#define PC_BIND_NONE 0

/* What can be bound, in the order of pad_sdl.c's table: a PC_PAD_ bit or PC_INPUT_OK_BIT; 0 past the last. */
u32 pc_bind_row(int index);
/* The n-th input a row has by default; PC_BIND_NONE past the last (START has two keys). OK has the left mouse button and, on the keyboard and
 * the gamepad, none of its own: it follows Cross. */
int pc_bind_default(PcBindColumn column, u32 bit, int n, int modern);
/* An input by its name, PC_BIND_NONE for "none"; -1 when there is none of this name. */
int pc_bind_input(PcBindColumn column, const char *name);
/* The name; "" for an input that has none it could be saved by. */
const char *pc_bind_name(PcBindColumn column, int input);
/* The names a player reads for a key or an input of the mouse, the same wherever one is shown: text boxes and START (../key_names.c), the Key
 * bindings page and the Skip prompt (../options/bindings.h). `whole` is the name in full ("Left Shift", "Left click", "Wheel up"), `brief` the
 * one for a narrow place ("L Shift", "L-click"), `tight` the one for the narrowest strip of a text line ("LShft", "LMB", "Whl up"). No input
 * (PC_BIND_NONE) is "Unbound", "Unbound" and "None". A gamepad's input has none here: its names follow the option "Button pictures"
 * (pc_bindings_input_text), and all three are "". */
typedef struct {
    char whole[32], brief[32], tight[32];
} PcBindNames;
void pc_bind_names(PcBindColumn column, int input, PcBindNames *out);
/* Why the input cannot be bound, for the player; NULL when it can. */
const char *pc_bind_refused(PcBindColumn column, int input);
/* Binds the row at once; "" gives back the default. 0, or -1 for a bad name or bit. */
int pc_bind_apply(PcBindColumn column, u32 bit, const char *name);
/* Bind an automatically moved key so Left and Right keep strafing. */
int pc_bind_moved_key(u32 bit, const char *name);

/* Whatever is held now counts as let go, for the pad and for OK, until it has really been let go. A wheel is held while its notches come less
 * than PC_BIND_WHEEL_QUIET vblanks apart: the rest of a flick is nobody's. */
#define PC_BIND_WHEEL_QUIET 15
void pc_bind_let_go(void);

/* The capture: from its start to its stop no press reaches the pad or OK. It waits until everything held has been let go, then takes the
 * first press on the column's device. Escape, 5 seconds without a press (or with something held), a lost focus and the last gamepad
 * unplugged (its column) give up. The stop lets go what is held (pc_bind_let_go), so neither the press nor its release is seen by anyone. */
typedef enum { PC_CAPTURE_OFF, PC_CAPTURE_LET_GO, PC_CAPTURE_LISTENING, PC_CAPTURE_TAKEN, PC_CAPTURE_GAVE_UP } PcCapture;
#define PC_CAPTURE_VBLANKS (5 * 60)

/* -1 (and no capture) for the gamepad column without a gamepad. */
int pc_capture_start(PcBindColumn column);
PcCapture pc_capture_state(int *input);
/* The vblanks left before it gives up. */
int pc_capture_left(void);
void pc_capture_stop(void);

#endif /* PC_FEATURES_BIND_H */
