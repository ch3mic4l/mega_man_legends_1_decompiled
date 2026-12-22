#ifndef PC_OVERLAY_SDL_H
#define PC_OVERLAY_SDL_H

#include "../features/overlay/overlay.h"

#include <SDL3/SDL.h>

/* The overlay layer on an SDL renderer: one texture per item, redrawn only when the item's look or the picture's height changes. */
typedef struct {
    SDL_Texture *texture;
    SDL_Texture *inside; /* a window's mixed inside, only on a renderer without the subtracting blend mode */
    PcOverlayLook look;
    int shown_h, w, h;
} PcOverlaySlot;
NATIVE_ONLY(PcOverlaySlot);

typedef struct {
    PcOverlaySlot slot[PC_OVERLAY_MAX_ITEMS];
    int used;   /* slots 0..used-1 may hold a texture */
    int warned; /* a failure is reported once */
} PcOverlaySdl;
NATIVE_ONLY(PcOverlaySdl);

/* Draws the items over the picture that was just drawn with the renderer's logical presentation, before SDL_RenderPresent,
 * and leaves that presentation as it was. An empty list draws and allocates nothing. An item that cannot be drawn is left out: the
 * layer never stops the game. */
void pc_overlay_sdl_draw(PcOverlaySdl *s, SDL_Renderer *renderer, const PcOverlay *o);
void pc_overlay_sdl_free(PcOverlaySdl *s);

#endif /* PC_OVERLAY_SDL_H */
