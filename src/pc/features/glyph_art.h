#ifndef PC_GLYPH_ART_H
#define PC_GLYPH_ART_H

#include "glyphs.h"

/* The sharp button pictures of the High resolution renderer (docs/design-2.0/glyphs.md, "Sharp pictures"): our own drawing, made from
 * circles, rounded boxes and the overlay's strokes at the size asked for. No picture file, and nothing of a console maker's. */

/* One of the eight of the font's order as the page holds it: `w` x 12 cells of `scale` x `scale` pixels, bytes R, G, B, A, straight alpha.
 * `text` NULL: the picture of `glyph` (w = 12), a console shape for GLYPH_ORIGINAL; else a key's name in a light cap as wide as its strip. */
void pc_glyph_sharp(const Glyph *glyph, const char *text, u32 w, u32 scale, u32 *rgba);

/* The size for a picture of the overlay, which makes it smaller to the window's own pixels: PC_GLYPH_SIDE square. */
#define PC_GLYPH_FINE 8
#define PC_GLYPH_SIDE (12 * PC_GLYPH_FINE)

#endif
