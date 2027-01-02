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

/* Pictures one line high that are no letters: 12 x 12 cells of the font page, or finer ones of our own for the same place. `shapes` is the
 * four face buttons side by side, as the boxes show them now; `own` is each of them alone (Triangle, Circle, Cross, Square) by the console's
 * shapes, whatever the option "Button pictures" shows in their place. */
typedef struct {
    PcOverlayPicture cursor, l2, r2, shapes;
    PcOverlayPicture own[4];
    const Glyph *keys;
} PcOptionsIcons;
NATIVE_ONLY(PcOptionsIcons);

/* Adds the page to the list: on the game's page only its name and place among the pages, else all three windows. */
void pc_options_menu_draw(PcOverlay *o, const PcOptionsLayout *layout, const PcOptionsIcons *icons);

/* --- a page of a row's own (bindings_page.h) --- */

/* An action row's page. Cross on the row opens it; from then on it has every pass and the whole picture, until its `pass` says it has
 * closed (the cursor is then on the row again) or the screen closes under it. */
typedef struct {
    void (*open)(void);
    /* As pc_options_menu_pass, for every button. *stay = 0: the page has closed itself. */
    PcOptionsCue (*pass)(u16 held, u16 pressed, int *stay);
    void (*draw)(PcOverlay *o, const PcOptionsLayout *layout, const PcOptionsIcons *icons);
    /* The screen closes, or the program ends, with the page up. */
    void (*close)(void);
} PcOptionsSubPage;
void pc_options_menu_sub_page(PcOptionId row, const PcOptionsSubPage *page);
/* 1 while a row's own page is up: no button is the game's then, and L2 and R2 turn no page. */
int pc_options_menu_sub(void);

/* What such a page draws and moves with, the same as the pages here: x and y are the game's pixels from the picture's top left. */
float pc_options_draw_width(const PcOverlay *o, const char *text);
void pc_options_draw_text(PcOverlay *o, float x, float y, PcOverlayColor color, const char *text);
void pc_options_draw_picture(PcOverlay *o, float x, float y, PcOverlayColor color, const PcOverlayPicture *picture);
/* The same in letters `size` of the game's pixels high (a line's are 12), a text `size` / 12 as wide as pc_options_draw_width has it; a square
 * picture `size` wide and high. */
void pc_options_draw_text_sized(PcOverlay *o, float x, float y, float size, PcOverlayColor color, const char *text);
void pc_options_draw_picture_sized(PcOverlay *o, float x, float y, float size, PcOverlayColor color, const PcOverlayPicture *picture);
void pc_options_draw_window(PcOverlay *o, const PcOptionsWindow *window);
/* The text over the window's lines, broken at blanks. */
void pc_options_draw_help(PcOverlay *o, const PcOptionsWindow *window, const char *help);
/* The direction (PC_PAD_UP ...) that counts in this pass, or 0: a press, and a held one's repeats as the game's lists have them. */
u16 pc_options_menu_direction(u16 held, u16 pressed);

#endif /* PC_OPTIONS_MENU_H */
