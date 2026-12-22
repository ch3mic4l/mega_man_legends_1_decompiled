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
    if (slot->inside != NULL) {
        SDL_DestroyTexture(slot->inside);
        slot->inside = NULL;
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

/* The game's two steps as two flat fills: the picture minus the colour, stopping at 0, then half and half with the other colour. False, with
 * nothing drawn, if the renderer has no subtracting blend mode. OpenGL takes one only with the same operation for colour and alpha. */
static bool fill_inside(SDL_Renderer *renderer, const SDL_FRect *to, const PcOverlayInside *in, bool *ok) {
    const SDL_BlendMode take = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_REV_SUBTRACT,
                                                          SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_REV_SUBTRACT);
    SDL_BlendMode mode;
    u8 r, g, b, a;

    /* the colour is also what SDL_RenderClear uses, so both go back as they were */
    if (!SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a) || !SDL_GetRenderDrawBlendMode(renderer, &mode) ||
        !SDL_SetRenderDrawBlendMode(renderer, take)) {
        return false;
    }
    *ok = SDL_SetRenderDrawColor(renderer, in->taken.r, in->taken.g, in->taken.b, 255) && SDL_RenderFillRect(renderer, to) &&
          SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) &&
          SDL_SetRenderDrawColor(renderer, in->added.r, in->added.g, in->added.b, 128) && SDL_RenderFillRect(renderer, to);
    *ok = SDL_SetRenderDrawColor(renderer, r, g, b, a) && *ok;
    *ok = SDL_SetRenderDrawBlendMode(renderer, mode) && *ok;
    return true;
}

/* The same without that blend mode (SDL's software renderer): reads back what is drawn there so far, mixes it and draws it again. */
static bool mix_inside(PcOverlaySlot *slot, SDL_Renderer *renderer, const SDL_FRect *to, const PcOverlayInside *in) {
    SDL_Rect part = {(int)to->x, (int)to->y, (int)to->w, (int)to->h}, window = {0, 0, 0, 0};
    SDL_Surface *raw, *rgba = NULL;
    SDL_FRect at;
    float tw, th;
    bool ok;
    int y;

    if (!SDL_GetRenderOutputSize(renderer, &window.w, &window.h)) {
        return false;
    }
    if (!SDL_GetRectIntersection(&part, &window, &part)) {
        return true; /* wholly outside the window */
    }
    raw = SDL_RenderReadPixels(renderer, &part);
    if (raw != NULL) {
        rgba = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(raw);
    }
    if (rgba == NULL) {
        return false;
    }
    for (y = 0; y < rgba->h; y++) {
        pc_overlay_inside_mix(in, (u8 *)rgba->pixels + y * rgba->pitch, (size_t)rgba->w);
    }
    if (slot->inside != NULL && (!SDL_GetTextureSize(slot->inside, &tw, &th) || (int)tw != rgba->w || (int)th != rgba->h)) {
        SDL_DestroyTexture(slot->inside);
        slot->inside = NULL;
    }
    if (slot->inside == NULL) {
        slot->inside = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, rgba->w, rgba->h);
    }
    at = (SDL_FRect){(float)part.x, (float)part.y, (float)rgba->w, (float)rgba->h};
    ok = slot->inside != NULL && SDL_SetTextureBlendMode(slot->inside, SDL_BLENDMODE_NONE) &&
         SDL_SetTextureScaleMode(slot->inside, SDL_SCALEMODE_NEAREST) && SDL_UpdateTexture(slot->inside, NULL, rgba->pixels, rgba->pitch) &&
         SDL_RenderTexture(renderer, slot->inside, NULL, &at);
    SDL_DestroySurface(rgba);
    return ok;
}

static bool draw_items(PcOverlaySdl *s, SDL_Renderer *renderer, const PcOverlay *o, const PcOverlayRect *shown) {
    bool ok = true;
    int i;

    for (i = 0; i < o->count; i++) {
        PcOverlaySlot *slot = &s->slot[i];
        const PcOverlayItem *item = &o->item[i];
        PcOverlayInside in;
        PcOverlayRect r;
        SDL_FRect to;

        pc_overlay_item_rect(item, shown, &r);
        if ((slot->texture == NULL || slot->shown_h != shown->h || memcmp(&slot->look, &item->look, sizeof(slot->look)) != 0) &&
            !redraw(slot, renderer, &item->look, shown->h, r.w, r.h)) {
            ok = false;
            continue;
        }
        if (pc_overlay_item_inside(&item->look, shown->h, r.w, r.h, &in)) {
            bool filled = true;

            to = (SDL_FRect){(float)(r.x + in.area.x), (float)(r.y + in.area.y), (float)in.area.w, (float)in.area.h};
            if (!fill_inside(renderer, &to, &in, &filled)) {
                filled = mix_inside(slot, renderer, &to, &in);
            }
            ok = filled && ok;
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
