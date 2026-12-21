/* The overlay layer on an SDL renderer (overlay_sdl.h). */
#include "overlay_sdl.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void drop(PcOverlaySlot *slot) {
    if (slot->texture != NULL) {
        SDL_DestroyTexture(slot->texture);
        slot->texture = NULL;
    }
}

static bool redraw(PcOverlaySlot *slot, SDL_Renderer *renderer, const PcOverlayLook *look, int shown_h, int w, int h) {
    u8 *rgba;
    bool ok;

    if (slot->texture == NULL || slot->w != w || slot->h != h) {
        drop(slot);
        slot->texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
        if (slot->texture == NULL || !SDL_SetTextureBlendMode(slot->texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED) ||
            !SDL_SetTextureScaleMode(slot->texture, SDL_SCALEMODE_NEAREST)) {
            drop(slot);
            return false;
        }
    }
    rgba = SDL_malloc((size_t)w * (size_t)h * 4);
    if (rgba == NULL) {
        drop(slot);
        return false;
    }
    pc_overlay_item_draw(look, shown_h, w, h, rgba);
    ok = SDL_UpdateTexture(slot->texture, NULL, rgba, w * 4);
    SDL_free(rgba);
    if (!ok) {
        drop(slot);
        return false;
    }
    slot->look = *look;
    slot->shown_h = shown_h;
    slot->w = w;
    slot->h = h;
    return true;
}

static bool draw_items(PcOverlaySdl *s, SDL_Renderer *renderer, const PcOverlay *o, const PcOverlayRect *shown) {
    bool ok = true;
    int i;

    for (i = 0; i < o->count; i++) {
        PcOverlaySlot *slot = &s->slot[i];
        const PcOverlayItem *item = &o->item[i];
        PcOverlayRect r;
        SDL_FRect to;

        pc_overlay_item_rect(item, shown, &r);
        if ((slot->texture == NULL || slot->shown_h != shown->h || memcmp(&slot->look, &item->look, sizeof(slot->look)) != 0) &&
            !redraw(slot, renderer, &item->look, shown->h, r.w, r.h)) {
            ok = false;
            continue;
        }
        to = (SDL_FRect){(float)r.x, (float)r.y, (float)r.w, (float)r.h};
        ok = SDL_RenderTexture(renderer, slot->texture, NULL, &to) && ok;
    }
    return ok;
}

void pc_overlay_sdl_draw(PcOverlaySdl *s, SDL_Renderer *renderer, const PcOverlay *o) {
    SDL_RendererLogicalPresentation fit;
    PcOverlayRect shown;
    SDL_FRect area;
    int count = o != NULL ? o->count : 0, w, h;
    bool ok;

    while (s->used > count) {
        drop(&s->slot[--s->used]);
    }
    if (count == 0) {
        return;
    }
    s->used = count;
    ok = SDL_GetRenderLogicalPresentation(renderer, &w, &h, &fit) && SDL_GetRenderLogicalPresentationRect(renderer, &area);
    if (ok) {
        shown.x = (int)lroundf(area.x);
        shown.y = (int)lroundf(area.y);
        shown.w = (int)lroundf(area.x + area.w) - shown.x;
        shown.h = (int)lroundf(area.y + area.h) - shown.y;
        if (shown.w < 1 || shown.h < 1) {
            return; /* a minimised window */
        }
        /* the window's own pixels while the items are drawn */
        ok = SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        ok = ok && draw_items(s, renderer, o, &shown);
        ok = SDL_SetRenderLogicalPresentation(renderer, w, h, fit) && ok;
    }
    if (!ok && !s->warned) {
        s->warned = 1;
        fprintf(stderr, "pc_game: the overlay is incomplete: %s\n", SDL_GetError());
    }
}

void pc_overlay_sdl_free(PcOverlaySdl *s) {
    while (s->used > 0) {
        drop(&s->slot[--s->used]);
    }
}
