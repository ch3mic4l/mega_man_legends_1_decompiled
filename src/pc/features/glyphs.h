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

#endif
