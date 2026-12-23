#ifndef PC_GLYPHS_H
#define PC_GLYPHS_H

#include "common.h"

typedef enum { GLYPH_OFF, GLYPH_AUTO, GLYPH_YBAX, GLYPH_XABY, GLYPH_SHAPES } GlyphLayout;
typedef enum { GLYPH_CAP, GLYPH_FACE, GLYPH_MOUSE_NUMBER, GLYPH_ORIGINAL } GlyphStyle;
typedef struct {
    GlyphStyle style;
    char label[3];
    int original;
} Glyph;

/* The SDL adapter supplies the eight descriptions in font order. */
void pc_glyph_bindings(GlyphLayout layout, Glyph out[8]);
void pc_glyph_install(int switch_given);
void pc_glyph_script_pad(void);
int pc_glyph_option(const char *name);
GlyphLayout pc_glyph_layout(void);
void pc_glyph_refresh(void);
void pc_glyph_art(const Glyph *glyph, u16 words[12][3]);
/* The layout the pictures of a gamepad follow now: GLYPH_YBAX, GLYPH_XABY or GLYPH_SHAPES. "Auto" is the connected gamepad's type; no pictures
 * (GLYPH_OFF) and no gamepad are the game's shapes. */
GlyphLayout pc_glyph_pad_layout(void);
/* The game's own picture i of the eight (the font's order: Circle, Triangle, Cross, Square, L1, L2, R1, R2), whatever is shown in its place now.
 * 0 while none is kept: the font page then holds the game's own. */
int pc_glyph_original(int i, u16 words[12][3]);

#endif
