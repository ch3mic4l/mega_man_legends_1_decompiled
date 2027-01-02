#ifndef PC_OVERLAY_H
#define PC_OVERLAY_H

#include "common.h"
#include "ps1ptr.h"

#include <stddef.h>

/* The overlay layer (docs/pc-port/video.md, "Overlay layer"): text, message windows, boxes, ring segments and pictures drawn over the finished
 * game picture at the window's own resolution. It only reads the game's memory and the VRAM of the renderer that draws (the font), and
 * never writes them.
 *
 * A feature fills a PcOverlay (a plain list, no allocation); the presenter places each item with pc_overlay_item_rect, asks
 * pc_overlay_item_draw for its pixels and blends them over the picture; a window's inside it mixes with the picture first
 * (pc_overlay_item_inside). No SDL type here.
 *
 * Every length is a fraction of the height of the game's picture as shown in the window, so an item keeps its size relative to the
 * picture at any window size and is never stretched. */

typedef enum {
    PC_OVERLAY_TOP_LEFT,
    PC_OVERLAY_TOP_RIGHT,
    PC_OVERLAY_BOTTOM_LEFT,
    PC_OVERLAY_BOTTOM_RIGHT,
    PC_OVERLAY_CENTRE
} PcOverlayAnchor;

/* The item's own corner lies x, y inwards from the same corner of the picture. For the centre: the item's centre, x right and y down. */
typedef struct {
    PcOverlayAnchor anchor;
    float x, y;
} PcOverlayPlace;
NATIVE_ONLY(PcOverlayPlace);

typedef struct {
    u8 r, g, b, a; /* a 255 = opaque */
} PcOverlayColor;
NATIVE_ONLY(PcOverlayColor);

/* RGBA bytes, row-major, alpha not premultiplied. The pixels must stay valid while the item is listed; change `version` when they change. */
typedef struct {
    const u8 *rgba;
    u32 w, h, version;
} PcOverlayPicture;
NATIVE_ONLY(PcOverlayPicture);

/* --- the game's font and window style --- */

#define PC_OVERLAY_CELL 12          /* a letter's cell is 12 x 12 of the game's pixels */
#define PC_OVERLAY_GAME_LINES 240   /* the picture's height in the game's pixels: text of size 12/240 is as large as the game's own */
#define PC_OVERLAY_GAME_PIXEL (1.0f / PC_OVERLAY_GAME_LINES)
#define PC_OVERLAY_GAME_TEXT (12.0f / PC_OVERLAY_GAME_LINES)
#define PC_OVERLAY_CHARS 95         /* printable ASCII */
#define PC_OVERLAY_PAGE_W 60        /* the letters' part of the font page: halfwords a row, texel rows */
#define PC_OVERLAY_PAGE_H 84

/* Where the game keeps them. The caller passes the places, so the layer names no game symbol and a test can pass its own. */
typedef struct {
    const u16 *vram;        /* 1024 x 512 */
    const u8 *advances;     /* the pen's step, by text code */
    const u16 *cluts;       /* the palette id, by text colour */
    const u8 *window;       /* a message window's two flat colours: RGB added, RGB taken away */
    const u8 *edges;        /* its frame: the grey of the four corners of the top, bottom, left and right edge */
} PcOverlayGameFont;
NATIVE_ONLY(PcOverlayGameFont);

/* The letters as last read, held in memory only. A character the page lacks has a small drawing of our own. */
typedef struct {
    u32 version;            /* changes with every change of the letters or the style; 0: nothing read yet */
    int from_game;          /* the game's page is there (it is not until the game has loaded it) */
    u16 page[PC_OVERLAY_PAGE_H][PC_OVERLAY_PAGE_W];
    u16 clut[4];            /* the first text colour's palette */
    u8 cell[PC_OVERLAY_CHARS][PC_OVERLAY_CELL][PC_OVERLAY_CELL]; /* palette indices 0..3 */
    u8 advance[PC_OVERLAY_CHARS], ink[PC_OVERLAY_CHARS];         /* the pen's step; the columns that hold ink, from the left */
    u8 palette[4][4];       /* RGBA */
    u8 window[6], edges[16];
} PcOverlayFont;
NATIVE_ONLY(PcOverlayFont);

/* The strokes our own letter for printable ASCII `c` is drawn with (overlay_font.c, "A glyph of ours"), "" for any other. */
const char *pc_overlay_strokes(char c);

/* The text code of a character in the game's font, -1 if the font has none. */
int pc_overlay_text_code(char c);

/* Reads the font again if the game's differs from the one held; cheap when nothing changed. Call it before filling a list with text. */
void pc_overlay_font_read(PcOverlayFont *font, const PcOverlayGameFont *game);

/* What a picture can hold, all its layers together; a list holds as many items. Controls uses up to 40. */
#define PC_OVERLAY_MAX_ITEMS 64
#define PC_OVERLAY_MAX_LETTERS 1024
#define PC_OVERLAY_MAX_TEXT 64 /* with the terminator */
#define PC_OVERLAY_MAX_W 4.0f  /* the widest item; the tallest is 1, the picture's height */

typedef enum { PC_OVERLAY_TEXT, PC_OVERLAY_WINDOW, PC_OVERLAY_BOX, PC_OVERLAY_RING, PC_OVERLAY_PICTURE, PC_OVERLAY_CROSS } PcOverlayKind;

/* What an item looks like; two items with equal looks have equal pixels (compared as bytes, so unused fields are 0). */
typedef struct {
    PcOverlayKind kind;
    PcOverlayColor color;
    float w, h;
    float cross_side;   /* opaque arm: centre within the same square as the faded mask */
    float radius;       /* box */
    float thickness;    /* ring */
    float start, sweep; /* ring, in turns clockwise from the top */
    PcOverlayPicture picture;
    const PcOverlayFont *font; /* text, window */
    u32 font_version;
    char text[PC_OVERLAY_MAX_TEXT];
} PcOverlayLook;
NATIVE_ONLY(PcOverlayLook);

typedef struct {
    PcOverlayPlace place;
    PcOverlayLook look;
} PcOverlayItem;
NATIVE_ONLY(PcOverlayItem);

/* Drawn in order, the last on top. */
typedef struct {
    const PcOverlayFont *font;
    int count;
    PcOverlayItem item[PC_OVERLAY_MAX_ITEMS];
} PcOverlay;
NATIVE_ONLY(PcOverlay);

typedef struct {
    int x, y, w, h;
} PcOverlayRect;
NATIVE_ONLY(PcOverlayRect);

/* For features. Each int drawing call adds one item and returns 0, or adds nothing and returns -1: the list is full or a size is out of range. */
/* An empty list whose text and windows will use `font`, which the caller owns and has read (pc_overlay_font_read). */
void pc_overlay_clear(PcOverlay *o, const PcOverlayFont *font);
/* One line of printable ASCII (anything else shows as '?') in the game's font; `size` is a cell's height (PC_OVERLAY_GAME_TEXT: as in the
 * game). The colour multiplies the font's own, so white is the game's text. */
int pc_overlay_text(PcOverlay *o, PcOverlayPlace place, float size, PcOverlayColor color, const char *text);
/* A message window as the game draws it, the frame of one game pixel included in w x h. Text goes over it as an item of its own. */
int pc_overlay_window(PcOverlay *o, PcOverlayPlace place, float w, float h);
/* A filled box; radius rounds its corners (half the smaller side makes a pill or a disc). */
int pc_overlay_box(PcOverlay *o, PcOverlayPlace place, float w, float h, float radius, PcOverlayColor color);
/* Size 1 to 10, side 2 * size + 3 game pixels. Adds one item when faded or four when opaque. No result. */
void pc_overlay_cross(PcOverlay *o, PcOverlayPlace place, int size, PcOverlayColor color);
/* `sweep` turns (0..1; 1 = the whole ring) clockwise from `start` turns past the top, inside a square of side `diameter`. */
int pc_overlay_ring(PcOverlay *o, PcOverlayPlace place, float diameter, float thickness, float start, float sweep, PcOverlayColor color);
/* The picture scaled to w x h; colour and alpha multiply it (white, 255 = as it is). */
int pc_overlay_picture(PcOverlay *o, PcOverlayPlace place, float w, float h, const PcOverlayPicture *picture, PcOverlayColor color);
/* The width a line of text of this size takes. */
float pc_overlay_text_width(const PcOverlayFont *font, float size, const char *text);

/* --- the layers of a picture (overlay_layers.c) --- */

/* From the bottom to the top. A layer lies over all of the layers before it; with a test card up, nothing else is drawn or asked. */
typedef enum {
    PC_OVERLAY_LAYER_CROSSHAIR,
    PC_OVERLAY_LAYER_TIMER,
    PC_OVERLAY_LAYER_SKIP,      /* the Skip prompt */
    PC_OVERLAY_LAYER_OPTIONS,   /* the Options window */
    PC_OVERLAY_LAYER_QUIT,
    PC_OVERLAY_LAYER_TEST_CARD, /* for developers */
    PC_OVERLAY_LAYER_COUNT
} PcOverlayLayer;

/* A feature's layer: asked once for each picture shown in the window, before it is drawn. Returns the list to draw, which must stay as it is
 * until the next call, or NULL (or an empty list) for nothing. */
typedef const PcOverlay *(*PcOverlayLayerFn)(void);

/* A feature puts its function in its slot once, when it starts; NULL empties the slot. It needs no line in frontend.c. What each calls:
 *
 * Play timer:   PcOverlay *o = pc_overlay_layer_begin(PC_OVERLAY_LAYER_TIMER);
 *               pc_timer_display(o);  return o;            (before both: if (!pc_timer_visible()) return NULL;)
 *               pc_overlay_layer_set(PC_OVERLAY_LAYER_TIMER, timer_layer);
 * Crosshair:    PcOverlay *o = pc_overlay_layer_begin(PC_OVERLAY_LAYER_CROSSHAIR);
 *               pc_overlay_ring(o, ...);  return o;        (before both: return NULL while not aiming)
 *               pc_overlay_layer_set(PC_OVERLAY_LAYER_CROSSHAIR, crosshair_layer);
 * Skip prompt:  PcOverlay *o = pc_overlay_layer_begin(PC_OVERLAY_LAYER_SKIP);
 *               pc_overlay_ring(o, ..., pc_skip_state().progress, ...);  return o;   (before both: return NULL while PC_SKIP_HIDDEN)
 *               pc_overlay_layer_set(PC_OVERLAY_LAYER_SKIP, skip_layer); */
void pc_overlay_layer_set(PcOverlayLayer slot, PcOverlayLayerFn fn);

/* For use inside a layer's function: the slot's own list, empty, its text in the game's font as it is now. */
PcOverlay *pc_overlay_layer_begin(PcOverlayLayer slot);

/* For the frontend: register the tables and a VRAM reader. The reader supplies game->vram at each use. */
void pc_overlay_layers_font(const PcOverlayGameFont *game, const u16 *(*vram)(void));

/* For the frontend, before each picture: 1 while it is black. The layers then keep the font as last read, and the VRAM is not asked for: under Vulkan
 * that is a readback. A font never read is read once all the same. */
void pc_overlay_layers_hold(int on);

/* For the frontend, once for each picture: all layers as one list, the lowest first; NULL when no layer has anything, and then nothing was
 * read or copied. When the layers together pass PC_OVERLAY_MAX_ITEMS or PC_OVERLAY_MAX_LETTERS, the upper ones are kept: what is left out is
 * the end of the lowest that has any, which the log says once. */
const PcOverlay *pc_overlay_compose(void);

/* The developer test card (pc_game --overlay-test-card): every kind of item, one at each anchor. */
void pc_overlay_test_card(PcOverlay *o, const PcOverlayFont *font);

/* For presenters. `shown` is where the game's picture lies in the window, in pixels. */
void pc_overlay_item_rect(const PcOverlayItem *item, const PcOverlayRect *shown, PcOverlayRect *out);
/* The inside of a message window, which no bitmap can hold: the game changes the picture behind it, per channel, first
 * B - taken (not below 0), then the mean of that and `added`. Both are the game's 5-bit colours widened to 8 bits; a is 255. */
typedef struct {
    PcOverlayRect area; /* counted from the item's top left pixel */
    PcOverlayColor taken, added;
} PcOverlayInside;
NATIVE_ONLY(PcOverlayInside);

/* 1 if the item has an inside: do both steps on the picture in `area`, then blend the item's own bitmap (empty there) over it. Else 0. */
int pc_overlay_item_inside(const PcOverlayLook *look, int shown_h, int w, int h, PcOverlayInside *out);
/* Both steps on `count` RGBA pixels in the game's own 5-bit arithmetic, for a presenter without the blend modes; alpha becomes 255. */
void pc_overlay_inside_mix(const PcOverlayInside *inside, u8 *rgba, size_t count);
/* Writes w * h RGBA pixels with premultiplied alpha; w and h are the size pc_overlay_item_rect gave, shown_h the picture's height. */
void pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba);

#endif /* PC_OVERLAY_H */
