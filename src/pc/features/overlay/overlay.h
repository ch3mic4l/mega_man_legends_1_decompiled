#ifndef PC_OVERLAY_H
#define PC_OVERLAY_H

#include "common.h"
#include "ps1ptr.h"

/* The overlay layer (docs/pc-port.md, "Overlay layer"): text, boxes, ring segments and pictures drawn over the finished game picture at
 * the window's own resolution. It never touches the game's memory, its ordering tables or the software VRAM.
 *
 * A feature fills a PcOverlay (a plain list, no allocation); the presenter places each item with pc_overlay_item_rect, asks
 * pc_overlay_item_draw for its pixels and blends them over the picture. No SDL type here: a presenter only has to blend RGBA bitmaps.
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

#define PC_OVERLAY_MAX_ITEMS 32
#define PC_OVERLAY_MAX_TEXT 64 /* with the terminator */
#define PC_OVERLAY_MAX_W 4.0f  /* the widest item; the tallest is 1, the picture's height */

typedef enum { PC_OVERLAY_TEXT, PC_OVERLAY_BOX, PC_OVERLAY_RING, PC_OVERLAY_PICTURE } PcOverlayKind;

/* What an item looks like; two items with equal looks have equal pixels (compared as bytes, so unused fields are 0). */
typedef struct {
    PcOverlayKind kind;
    PcOverlayColor color;
    float w, h;
    float radius;       /* box */
    float thickness;    /* ring */
    float start, sweep; /* ring, in turns clockwise from the top */
    PcOverlayPicture picture;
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
    int count;
    PcOverlayItem item[PC_OVERLAY_MAX_ITEMS];
} PcOverlay;
NATIVE_ONLY(PcOverlay);

typedef struct {
    int x, y, w, h;
} PcOverlayRect;
NATIVE_ONLY(PcOverlayRect);

/* For features. Each call adds one item and returns 0, or adds nothing and returns -1: the list is full or a size is out of range. */
void pc_overlay_clear(PcOverlay *o);
/* One line of printable ASCII (anything else shows as '?'); `size` is the line's height, descenders included. Digits have one width. */
int pc_overlay_text(PcOverlay *o, PcOverlayPlace place, float size, PcOverlayColor color, const char *text);
/* A filled box; radius rounds its corners (half the smaller side makes a pill or a disc). */
int pc_overlay_box(PcOverlay *o, PcOverlayPlace place, float w, float h, float radius, PcOverlayColor color);
/* `sweep` turns (0..1; 1 = the whole ring) clockwise from `start` turns past the top, inside a square of side `diameter`. */
int pc_overlay_ring(PcOverlay *o, PcOverlayPlace place, float diameter, float thickness, float start, float sweep, PcOverlayColor color);
/* The picture scaled to w x h; colour and alpha multiply it (white, 255 = as it is). */
int pc_overlay_picture(PcOverlay *o, PcOverlayPlace place, float w, float h, const PcOverlayPicture *picture, PcOverlayColor color);
/* The width a line of text of this size takes. */
float pc_overlay_text_width(float size, const char *text);

/* The developer test card (pc_game --overlay-test-card): every kind of item, one at each anchor. */
void pc_overlay_test_card(PcOverlay *o);

/* For presenters. `shown` is where the game's picture lies in the window, in pixels. */
void pc_overlay_item_rect(const PcOverlayItem *item, const PcOverlayRect *shown, PcOverlayRect *out);
/* Writes w * h RGBA pixels with premultiplied alpha; w and h are the size pc_overlay_item_rect gave, shown_h the picture's height. */
void pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba);

/* overlay_font.c: the strokes of a character, in font units (see there). */
#define PC_OVERLAY_FONT_LINE 20
const char *pc_overlay_glyph(char c);

#endif /* PC_OVERLAY_H */
