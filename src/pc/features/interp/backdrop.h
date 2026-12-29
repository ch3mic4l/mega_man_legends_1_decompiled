#ifndef PC_INTERP_BACKDROP_H
#define PC_INTERP_BACKDROP_H

#include "common.h"

/* N10 (docs/design-2.0/interpolation.md, "The backdrop at 60"): the sky's layers in the in-between picture. The two hooks in
 * Backdrop_draw_layers only read the game's records. The layer's own sprites are shifted to the in-between place where they stand
 * in the kept list, and the tiles that come into view at its edges are added behind its last sprite. */

enum {
    PC_BACKDROP_PLACED,     /* has a known way from the pass before */
    PC_BACKDROP_FIRST,      /* not drawn in the pass before */
    PC_BACKDROP_CHANGED,    /* other tiles, another size or another way of moving */
    PC_BACKDROP_JUMP,       /* more than two pixels from where its movement leads: a script put it there */
    PC_BACKDROP_FAR,        /* half its width or more at once: either way round would do */
    PC_BACKDROP_ODD,        /* a place outside the layer (the title's picture ends 11 pixels left of its own edge), or a size no table of the game has */
    PC_BACKDROP_STATES
};

#define PC_BACKDROP_LAYERS 11u
#define PC_BACKDROP_TILES 8192u     /* the largest table of the game has 80 x 64 (tools/pc/backdrop_census.py) */

/* between.c's calls: `t` once, then each frame top, before the next pass is built. `shown`: the picture armed by the call before
 * was drawn. */
void pc_backdrop_enable(double t);
void pc_backdrop_frame(int shown);
/* The window's pictures at 60 FPS: the pass just walked, drawn again right behind its walk at time `t`, as often as there are pictures in
 * between. */
void pc_backdrop_replay(double t);
/* The layer that holds the sprite read from `source` in the pass being walked: its state, or -1 for none. */
int pc_backdrop_holds(const u32 *source);
void pc_backdrop_report(void);
void pc_backdrop_log(int on);       /* --between-backdrop: a line per layer and in-between picture */

#endif
