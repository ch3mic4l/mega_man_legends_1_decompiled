#ifndef PC_OPTIONS_SCREEN_H
#define PC_OPTIONS_SCREEN_H

#include "../overlay/overlay.h"
#include "option_table.h"

/* Joins the new pages (options_menu.h) to the game's Options screen, on the title and in the START menu. The game's own page keeps running
 * underneath, waiting for its answer. While the screen is open the game never sees L2 or R2; while a new page is shown it sees only Start,
 * Triangle, L1 and R1, with which it leaves the screen or turns to the next START page as ever, and its page is left out of the picture.
 * While the Key bindings page (bindings_page.h) is up the game sees no button at all, and one held as that page opens or closes counts for
 * nobody until it has been let go.
 * The game's memory is only read, but for the buttons in the pad's buffer. */

/* `save` keeps the rows the player changed (changed[row] != 0); called when the screen closes and, for a program that ends, at
 * pc_options_screen_end. It answers 0 when they are kept (or this run keeps none), and anything else when they could not be: the rows
 * then stay changed, and the next close of the screen or the program's end hands them to it again, with what was changed since.
 * NULL: nothing is kept. Install after every other handler of the pads_update hook. */
void pc_options_screen_install(int (*save)(const unsigned char changed[PC_OPT_COUNT]));
/* `held` answers 1 while an input that is OK and not Cross is held (pc_input_ok_alone): its press then does on every new page, and on a row's
 * own page, what a press of Cross does ("Cross or OK", docs/design-2.0/options-menu.md). The game never gets it. NULL: no such input. */
void pc_options_screen_ok(int (*held)(void));
void pc_options_screen_close(void);
/* The program ends: the screen is closed as above, and rows whose save failed at an earlier close, the screen long shut, are handed to
 * `save` one last time (nothing else would: a close of a closed screen does nothing). The key bindings likewise. For atexit. */
void pc_options_screen_end(void);
/* The screen is open now, on any page. */
int pc_options_screen_up(void);

/* What to draw over the picture now on show; NULL for nothing. The Options window's layer (overlay.h), which the install sets. */
const PcOverlay *pc_options_screen_overlay(void);

#endif /* PC_OPTIONS_SCREEN_H */
