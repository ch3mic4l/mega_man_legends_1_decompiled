/* The layers of a picture (overlay.h): one slot for each feature that draws, in a fixed order, joined to the one list the presenter draws. */
#include "overlay.h"

#include <stdio.h>
#include <string.h>

static const char *const names[PC_OVERLAY_LAYER_COUNT] = {
    [PC_OVERLAY_LAYER_TIMER] = "play timer",     [PC_OVERLAY_LAYER_CROSSHAIR] = "crosshair",
    [PC_OVERLAY_LAYER_SKIP] = "Skip prompt",     [PC_OVERLAY_LAYER_OPTIONS] = "Options window",
    [PC_OVERLAY_LAYER_QUIT] = "Quit game",
    [PC_OVERLAY_LAYER_TEST_CARD] = "test card",
};

static struct {
    PcOverlayLayerFn fn[PC_OVERLAY_LAYER_COUNT];
    PcOverlay own[PC_OVERLAY_LAYER_COUNT]; /* pc_overlay_layer_begin's lists */
    PcOverlayGameFont game;
    const u16 *(*vram)(void);
    PcOverlayFont font;
    PcOverlay picture;
    int warned, hold;
} s;

void pc_overlay_layer_set(PcOverlayLayer slot, PcOverlayLayerFn fn) {
    s.fn[slot] = fn;
}

void pc_overlay_layers_font(const PcOverlayGameFont *game, const u16 *(*vram)(void)) {
    s.game = *game;
    s.game.vram = NULL;
    s.vram = vram;
}

void pc_overlay_layers_hold(int on) {
    s.hold = on;
}

PcOverlay *pc_overlay_layer_begin(PcOverlayLayer slot) {
    if (s.vram != NULL && !(s.hold && s.font.version != 0)) {
        PcOverlayGameFont game = s.game;

        game.vram = s.vram();
        pc_overlay_font_read(&s.font, &game);
    }
    pc_overlay_clear(&s.own[slot], &s.font);
    return &s.own[slot];
}

/* How many of a list's items, from its first, still fit in the room left, which they take. */
static int fitting(const PcOverlay *list, int *items, int *letters) {
    int i;

    for (i = 0; i < list->count; i++) {
        int n = (int)strlen(list->item[i].look.text);

        if (*items == 0 || n > *letters) {
            break;
        }
        *items -= 1;
        *letters -= n;
    }
    return i;
}

const PcOverlay *pc_overlay_compose(void) {
    const PcOverlay *list[PC_OVERLAY_LAYER_COUNT] = {NULL};
    int keep[PC_OVERLAY_LAYER_COUNT] = {0}, items = PC_OVERLAY_MAX_ITEMS, letters = PC_OVERLAY_MAX_LETTERS, slot, cut = -1;

    for (slot = PC_OVERLAY_LAYER_COUNT - 1; slot >= 0; slot--) { /* the upper layers take their room first */
        list[slot] = s.fn[slot] != NULL ? s.fn[slot]() : NULL;
        if (list[slot] == NULL || list[slot]->count == 0) {
            continue;
        }
        if (cut < 0) {
            keep[slot] = fitting(list[slot], &items, &letters);
            if (keep[slot] < list[slot]->count) {
                cut = slot;
            }
        }
        if (slot == PC_OVERLAY_LAYER_TEST_CARD) {
            break;
        }
    }
    if (cut >= 0 && !s.warned) {
        s.warned = 1;
        fprintf(stderr, "pc_game: the overlay is full (%d elements, %d letters): the end of the %s and anything below it is left out\n",
                PC_OVERLAY_MAX_ITEMS, PC_OVERLAY_MAX_LETTERS, names[cut]);
    }
    if (items == PC_OVERLAY_MAX_ITEMS) {
        return NULL;
    }
    pc_overlay_clear(&s.picture, NULL); /* each item keeps the font of its own list */
    for (slot = 0; slot < PC_OVERLAY_LAYER_COUNT; slot++) {
        if (keep[slot] != 0) {
            memcpy(&s.picture.item[s.picture.count], list[slot]->item, (size_t)keep[slot] * sizeof(s.picture.item[0]));
            s.picture.count += keep[slot];
        }
    }
    return &s.picture;
}
