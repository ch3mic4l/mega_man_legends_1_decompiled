#ifndef PC_OPTIONS_MENU_H
#define PC_OPTIONS_MENU_H

#include "../overlay/overlay.h"
#include "../glyphs.h"
#include "option_table.h"

/* The new pages of the game's Options screen (docs/pc-options-pages.md): the page and cursor, what a button does, and the list of
 * things to draw. Page 0 is the game's own page, which the game draws and handles; pages 1 to 3 are the option table's.
 * No game memory and no SDL here: options_screen.c joins this to the running game. */

#define PC_OPTIONS_PAGES (1 + PC_OPTION_PAGE_COUNT)

typedef enum { PC_OPTIONS_CUE_NONE, PC_OPTIONS_CUE_MOVE, PC_OPTIONS_CUE_CHANGE } PcOptionsCue;

/* Back to page 0, as every visit starts. */
void pc_options_menu_open(void);
int pc_options_menu_page(void);
/* The row under the cursor; -1 on the game's page. */
int pc_options_menu_row(void);

/* One pass of the game with the buttons (PC_PAD_*) held and newly pressed. L2 and R2 turn the page; on a new page the directions and Cross
 * work it, and every other button is the game's. Returns the sound the press deserves. */
PcOptionsCue pc_options_menu_pass(u16 held, u16 pressed);
/* Called with every row a press changed. */
void pc_options_menu_on_change(void (*changed)(PcOptionId id));

/* The part of a window that holds its text, in the game's pixels from the picture's top left; the window reaches `margin` further out. */
typedef struct {
    int x, y, w, h, margin;
} PcOptionsWindow;
typedef struct {
    PcOptionsWindow heading, list, help;
} PcOptionsLayout;

/* 12x12 pictures of the font page that are no letters. `shapes` is the four face buttons in one picture, 48x12. */
typedef struct {
    PcOverlayPicture cursor, l2, r2, shapes;
    const Glyph *keys;
} PcOptionsIcons;
NATIVE_ONLY(PcOptionsIcons);

/* Adds the page to the list: on the game's page only its name and place among the pages, else all three windows. */
void pc_options_menu_draw(PcOverlay *o, const PcOptionsLayout *layout, const PcOptionsIcons *icons);

#endif /* PC_OPTIONS_MENU_H */
