#ifndef PC_GLYPHS_H
#define PC_GLYPHS_H

#include "common.h"
#include "input/bind.h"
#include "../gpu/gpu_select.h"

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
/* Hears each change of the eight (NULL: they leave the page) and says where it put their names: the long ones of the eight, the compact, the
 * tight, each w 0 if there is none. */
#define PC_GLYPH_STRIPS 24
typedef void (*PcGlyphNames)(const Glyph *keys, GpuVkPicture strips[PC_GLYPH_STRIPS]);
void pc_glyph_on_names(PcGlyphNames update);
void pc_glyph_art(const Glyph *glyph, u16 words[12][3]);
/* The layout the pictures of a gamepad follow now: GLYPH_YBAX, GLYPH_XABY or GLYPH_SHAPES. "Auto" is the connected gamepad's type; no pictures
 * (GLYPH_OFF) and no gamepad are the game's shapes. */
GlyphLayout pc_glyph_pad_layout(void);
/* Picture i of the eight as it stands on the page now, for a picture of its own elsewhere (pc_glyph_sharp); NULL: the game's own cells are there.
 * pc_glyph_changes is another number after each change of any of them. */
const Glyph *pc_glyph_shown(int i);
u32 pc_glyph_changes(void);
/* The game's own picture i of the eight (the font's order: Circle, Triangle, Cross, Square, L1, L2, R1, R2), whatever is shown in its place now.
 * 0 while none is kept: the font page then holds the game's own. */
int pc_glyph_original(int i, u16 words[12][3]);
/* Any description, the console's own shapes too: those come from the game's font page as the game loaded it. */
void pc_glyph_pixels(const Glyph *glyph, u16 words[12][3]);

/* What to hold for OK, on the device used last; on another one if that device has none, or only the wheel, which lets go between its notches.
 * For a gamepad `picture` is its button by the option "Button pictures", for a key or a mouse button `input` is its number (bind.h). OK
 * follows Cross until it has an input of its own. */
PcBindColumn pc_glyph_ok(int *input, Glyph *picture);

#endif
