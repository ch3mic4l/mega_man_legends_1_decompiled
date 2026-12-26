#ifndef PC_BINDINGS_H
#define PC_BINDINGS_H

#include "../../game/user_config.h"
#include "../input/bind.h"
#include "bindings_launcher.h"

/* The "Key bindings" page of the Options screen without its drawing (docs/design-2.0/options-menu.md, "The bindings sub-page"): a row for each
 * PS1 button and each 2.0 action, three columns (PcBindColumn), and what a player can do to a cell. A change acts at once, and nothing held at
 * that moment reaches the game before it has been let go.
 *
 * What the cells say is what the input layer does: pressing an input does what each row showing it says, and nothing else. An input is in one
 * row of its column. The default 2.0 right click pairs L2 and R2. OK may share: with any button in the mouse column (it counts in menus and text boxes, the button everywhere), and
 * with Cross on the keyboard and the gamepad, which it follows until it has an input of its own.
 *
 * A change writes the lines of the cells it changes. Every other line of the settings file stays as it is, unless the file would then give
 * something else than the page shows. */

typedef enum {
    PC_BINDINGS_IDLE,
    PC_BINDINGS_LET_GO,   /* waiting until everything held has been let go */
    PC_BINDINGS_LISTENING, /* waiting for the new input; ends by itself after 5 s, and on Escape */
    PC_BINDINGS_CONFLICT  /* the input is another row's: pc_bindings_answer */
} PcBindingsState;

typedef struct {
    char text[72];       /* the inputs by their whole names, ", " between two (two names of 31 letters have room); "" for none */
    char brief[72];      /* the same by the names for a narrow place (bind.h, PcBindNames) */
    char normal[72];     /* page default (R2 needs L2 at default for right click); for an OK that follows Cross, Cross's present input */
    int is_default;
    int follows;         /* OK without an input of its own: `text` is Cross's */
} PcBindingCell;

/* Takes the bindings of the settings and puts them into force. A bad value, and an input two rows ask for, take the default with a line on
 * stderr. Changes go into `config`; NULL (a developer run) keeps none. `path` is 2.0's settings file. */
void pc_bindings_start(PcUserConfig *config, const char *path);
/* The keyboard and mouse defaults follow the control scheme: call it when the scheme has changed. */
void pc_bindings_refresh(void);
/* Writes the changes, through pc_user_config_save. 0, or -1 with a message; the changes then stay in force and the next call tries again. */
int pc_bindings_save(char *err, size_t size);

int pc_bindings_rows(void);
/* The PC_PAD_ bit or PC_INPUT_OK_BIT of a row, and its name as shown ("Cross", "L1", "OK"). */
u32 pc_bindings_bit(int row);
void pc_bindings_label(int row, char *out, size_t size);
void pc_bindings_cell(int row, PcBindColumn column, PcBindingCell *cell);

/* The one text of an input, for the page and the help line: a key or a mouse input by its whole name (bind.h, pc_bind_names: the name the text
 * boxes and START show too), or a gamepad button as the option "Button pictures" has it:
 * the four shapes (UTF-8), or the letters of pc_bindings_pad_names' answer. */
void pc_bindings_input_text(PcBindColumn column, int input, char *out, size_t size);

/* Whose names the gamepad's buttons have: `names` answers 0 for the shapes, 1 for YBAX, 2 for XABY (the game gives the pictures' present
 * layout, which knows the connected gamepad's type: glyphs.h). NULL, as before the first call: by the option's value, "Auto" as the shapes. */
void pc_bindings_pad_names(int (*names)(void));

/* What the player does to a cell. 0, or -1 when refused; pc_bindings_message says why. Only while the state is PC_BINDINGS_IDLE. */
int pc_bindings_change(int row, PcBindColumn column);    /* waits for a press */
int pc_bindings_clear(int row, PcBindColumn column);
int pc_bindings_reset(int row, PcBindColumn column);     /* may end in PC_BINDINGS_CONFLICT */
void pc_bindings_reset_all(void);

/* Once a pass while the page is open. */
PcBindingsState pc_bindings_pass(void);
/* The conflict's answer: 1 swaps the two inputs, 0 leaves both. */
void pc_bindings_answer(int swap);
/* The page closes: gives up what is under way. */
void pc_bindings_cancel(void);
/* The seconds left to press something, rounded up. */
int pc_bindings_seconds(void);

#endif /* PC_BINDINGS_H */
