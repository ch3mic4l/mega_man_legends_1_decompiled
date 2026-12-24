#ifndef PC_GLYPHS_H
#define PC_GLYPHS_H

#include "common.h"
#include "input/bind.h"

typedef enum { GLYPH_OFF, GLYPH_AUTO, GLYPH_YBAX, GLYPH_XABY, GLYPH_SHAPES } GlyphLayout;
typedef enum { GLYPH_CAP, GLYPH_FACE, GLYPH_MOUSE_NUMBER, GLYPH_ORIGINAL } GlyphStyle;
typedef struct {
    GlyphStyle style;
    char label[3];
    int original;
    char name[32], compact[32], tight[32]; /* empty for a controller picture */
} Glyph;

/* The SDL adapter supplies the eight descriptions in font order. */
void pc_glyph_bindings(GlyphLayout layout, Glyph out[8]);
const Glyph *pc_glyph_page_keys(const Glyph *keys);
void pc_glyph_install(int switch_given);
void pc_glyph_script_pad(void);
int pc_glyph_option(const char *name);
GlyphLayout pc_glyph_layout(void);
void pc_glyph_refresh(void);
void pc_glyph_on_names(void (*update)(const Glyph *));
void pc_glyph_art(const Glyph *glyph, u16 words[12][3]);
/* Any description, the console's own shapes too: those come from the game's font page as the game loaded it. */
void pc_glyph_pixels(const Glyph *glyph, u16 words[12][3]);

/* What to hold for OK, on the device used last; on another one if that device has none, or only the wheel, which lets go between its notches.
 * For a gamepad `picture` is its button by the option "Button pictures", for a key or a mouse button `input` is its number (bind.h). OK
 * follows Cross until it has an input of its own. */
PcBindColumn pc_glyph_ok(int *input, Glyph *picture);

#endif
