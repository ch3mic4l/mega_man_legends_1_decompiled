#ifndef PC_BINDINGS_PAGE_H
#define PC_BINDINGS_PAGE_H

#include "options_menu.h"

/* The Key bindings page of the Options screen (docs/pc-options-pages.md, "Key bindings"): what the player sees of the model (bindings.h) and
 * what a button does there. It is the page of the row `Key bindings` on Controls (options_menu.h, "a page of a row's own").
 *
 * The heading window is the table's head: the rows in sight, then `Keyboard`, `Mouse`, `Controller`. The list window has
 * PC_BINDINGS_PAGE_SHOWN lines of rows, which scroll with the cursor, and one line below them that never scrolls: `Reset all` and `Back`.
 * A row is one line; a cell whose two names have no room side by side makes it two. Every name is shown whole: a column is as wide as
 * its widest name, by the brief names ("L Shift") where the whole ones ("Left Shift") have no room, and only a name still too wide
 * is drawn in smaller letters (bindings_page.c, columns()). The help
 * window has what a button does, the cell's default, the model's messages and the two questions (a swap; Reset all), whose cursor starts
 * on `No`.
 *
 * Buttons: the directions move; Cross waits for a new input, Square clears the cell, Select gives it its default back, Triangle and `Back`
 * leave. Each change is in the settings file before the next pass (one that could not be written: pc_bindings_page_keep). No game
 * memory and no SDL here. */

#define PC_BINDINGS_PAGE_SHOWN 8

extern const PcOptionsSubPage pc_bindings_page;

/* The changes whose save failed (the page said so on stderr) are saved now; nothing to save: nothing happens. The Options screen calls it
 * when it closes and when the program ends (options_screen.h), so a change is not lost with a settings file that could not be written
 * at the moment of the change and of leaving this page. */
void pc_bindings_page_keep(void);

/* For the tests: the line under the cursor (a row of the model, then Reset all, then Back), its column, and the first row in sight. */
void pc_bindings_page_cursor(int *line, int *column, int *top);

#endif /* PC_BINDINGS_PAGE_H */
