/* N10: the backdrop's layers in the in-between picture (backdrop.h).
 *
 * A layer is a grid of 32x32 tiles that repeats in both directions; the record's scroll says which point of it lies at the
 * screen's corner. Its way from one pass to the next is known where the game computes it: a drifting layer adds its own step, a
 * layer that follows the camera gets a new scroll from yaw and pitch. Up and down that scroll is compared before it is wrapped,
 * because a layer can be lower than a fast look moves it; sideways a whole turn is the layer's width, so the shorter way round is
 * the right one. A script may slide a layer on top of that, by a pixel or so a pass (the opening flight, the Main Gate, the title's
 * picture): that much is part of the way. What moves it further put it there.
 *
 * Passes: the pass just built is N, the list the next flip ends is N-1's (between.c). A layer's way is therefore settled when its
 * chain is recorded, while the pass before is still in the other bank. */
#include "backdrop.h"
#include "gpu_select.h"
#include "memmap.h"
#include "pc_hooks.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgpu.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TILE 32
#define ONE 65536           /* a pixel of the scroll words */
#define SLIDE (2 * ONE)     /* no script slides a layer by more than 0x15555 a pass (docs/design-2.0/interpolation.md) */
#define SCREEN_W 320
#define SCREEN_H 240

/* the game's TitleRec (src/main/world_draw.c), by what this file reads */
typedef struct {
    u8 flags, drifts;       /* 1: moves, 2: drawn; drifts: by its own step, else with the camera */
    u16 h2;
    s32 scroll[2];          /* 16.16 */
    s16 place[2];           /* the whole pixels it is drawn at */
    s32 before[2];          /* `scroll` before this pass's step */
    u16 h18[6];
    s16 cols, rows;
    u16 clut;
    u16 h2A[5];
    u32 tiles;
} Record;
PS1_LAYOUT(Record, 0x38);

typedef struct {
    unsigned pass;          /* the pass that drew it */
    unsigned raw_pass;      /* the pass that moved it */
    int64_t raw[2];             /* the scroll before the wrap */
    const u8 *chain, *end;  /* its DR_MODE, and behind its last sprite */
    s32 cols, rows;
    u32 tiles;
    u8 drifts, state;
    int64_t at[2], way[2];      /* this pass's scroll, and the way to it from the pass before */
    u32 word[PC_BACKDROP_TILES];    /* U, V and palette of each tile, as the sprites carry them */
} Layer;

static Layer bank[2][PC_BACKDROP_LAYERS];
static unsigned pass = 3;           /* the pass being built; a zeroed layer belongs to none */
static double fraction = 1;
static unsigned back = 2;           /* the list drawn again is that of `pass` - back: 2 at the flip, 1 right behind the walk */
static int logging;
static unsigned long long shown_total[PC_BACKDROP_STATES], filled_total;
static struct {
    int state;                      /* -1: not drawn */
    int from[2], to[2], at[2], width, height;
    unsigned sprites, extra;
} drawn[PC_BACKDROP_LAYERS];

static int64_t wrap(int64_t v, int64_t size) {
    v %= size;
    return v < 0 ? v + size : v;
}

static int pixel(int64_t v) {
    return (int)(v >> 16);
}

void pc_backdrop_move(unsigned n, const void *record) {
    const Record *r = record;
    Layer *l = &bank[pass & 1][n];

    l->raw_pass = pass;
    l->raw[0] = r->scroll[0];
    l->raw[1] = r->scroll[1];
}

static u8 settle(Layer *l, const Layer *old, const Record *r) {
    int64_t size[2] = {(int64_t)l->cols * TILE * ONE, (int64_t)l->rows * TILE * ONE};
    int moved = l->raw_pass == pass;

    if (old->pass != pass - 1 || old->state == PC_BACKDROP_ODD) return PC_BACKDROP_FIRST;
    if (old->tiles != l->tiles || old->cols != l->cols || old->rows != l->rows || old->drifts != l->drifts) return PC_BACKDROP_CHANGED;
    for (int i = 0; i < 2; ++i) {
        int64_t way = 0, rest;

        if (moved && l->drifts) {
            way = l->raw[i] - r->before[i];
        } else if (moved && i == 1 && old->raw_pass == pass - 1) {
            way = (s32)((u32)l->raw[1] - (u32)old->raw[1]);
        } else if (moved) {
            way = wrap(l->at[i] - old->at[i], size[i]);
            if (way * 2 == size[i]) return PC_BACKDROP_FAR;
            if (way * 2 > size[i]) way -= size[i];
        }
        rest = wrap(l->at[i] - old->at[i] - way, size[i]);
        if (rest * 2 > size[i]) rest -= size[i];
        if (llabs(rest) > (moved && !l->drifts ? 0 : SLIDE)) return PC_BACKDROP_JUMP;
        l->way[i] = way + rest;
    }
    return PC_BACKDROP_PLACED;
}

void pc_backdrop_chain(unsigned n, const void *record, const void *chain, const void *end) {
    const Record *r = record;
    Layer *l = &bank[pass & 1][n];
    int64_t count = (int64_t)r->cols * r->rows;

    l->pass = pass;
    l->chain = chain;
    l->end = end;
    l->cols = r->cols;
    l->rows = r->rows;
    l->tiles = r->tiles;
    l->drifts = r->drifts != 0;
    l->at[0] = l->at[1] = l->way[0] = l->way[1] = 0;
    l->state = PC_BACKDROP_ODD;
    if (r->cols <= 0 || r->rows <= 0 || count > PC_BACKDROP_TILES || (r->tiles & PS1_RAM_MASK) + count * 4 > PS1_RAM_SIZE) return;
    /* a layer that stands still is drawn at its place whatever the scroll word holds */
    for (int i = 0; i < 2; ++i) l->at[i] = pixel(r->scroll[i]) == r->place[i] ? r->scroll[i] : (int64_t)r->place[i] * ONE;
    for (int i = 0; i < 2; ++i) {
        if (r->place[i] < 0 || r->place[i] >= (i ? r->rows : r->cols) * TILE) return;
    }
    const u32 *tiles = PS1_P(u32, r->tiles);
    for (int64_t i = 0; i < count; ++i) l->word[i] = tiles[i] + ((u32)r->clut << 14);
    l->state = settle(l, &bank[(pass - 1) & 1][n], r);
    if (l->state != PC_BACKDROP_PLACED) l->way[0] = l->way[1] = 0;
}

int pc_backdrop_holds(const u32 *source) {
    const u8 *at = (const u8 *)source - sizeof(u32);        /* the packet's tag */

    for (unsigned n = 0; source && n < PC_BACKDROP_LAYERS; ++n) {
        const Layer *l = &bank[(pass - 1) & 1][n];
        if (l->pass == pass - 1 && at > l->chain && at < l->end) return l->state;
    }
    return -1;
}

/* The switch's call for each rectangle it draws again: moves a layer's sprite in `words`. Behind the layer's last one it returns
 * the tiles to add. `pass` has just begun and the list is the one of the pass before the last: its bank is not written again before
 * this pass's backdrop. Right behind its walk the list is the one of the pass before. */
static u32 between_sprite(const u32 *source, u32 *words, const u32 (**extra)[4]) {
    static u32 added[(SCREEN_W / TILE + 1) * (SCREEN_H / TILE + 2)][4];
    const u8 *at = (const u8 *)source - sizeof(u32);        /* the packet's tag */
    Layer *l = NULL;
    unsigned n;
    u32 count = 0;

    if (!source) return 0;
    for (n = 0; n < PC_BACKDROP_LAYERS; ++n) {
        l = &bank[(pass - back) & 1][n];
        if (l->pass == pass - back && at > l->chain && at < l->end) break;
    }
    if (n == PC_BACKDROP_LAYERS) return 0;
    int shift[2] = {0, 0}, first[2], cells[2], index[2];
    if (l->state == PC_BACKDROP_PLACED) {
        for (int i = 0; i < 2; ++i) {
            int64_t old = l->at[i] - l->way[i];     /* the pass before, on this pass's side of the wrap */
            shift[i] = pixel(l->at[i]) - pixel((int64_t)floor((double)old + (double)l->way[i] * fraction));
        }
    }
    if (drawn[n].state < 0) {
        drawn[n].state = l->state;
        drawn[n].width = l->cols * TILE;
        drawn[n].height = l->rows * TILE;
        for (int i = 0; i < 2; ++i) {
            s32 size = (i ? l->rows : l->cols) * TILE;
            drawn[n].to[i] = pixel(l->at[i]);       /* an odd place is printed as it is */
            drawn[n].from[i] = l->way[i] ? (int)wrap(pixel(l->at[i] - l->way[i]), size) : drawn[n].to[i];
            drawn[n].at[i] = shift[i] ? (int)wrap(pixel(l->at[i]) - shift[i], size) : drawn[n].to[i];
        }
    }
    drawn[n].sprites++;
    int x = (s16)words[1] + shift[0], y = (s16)(words[1] >> 16) + shift[1];
    if (x <= -TILE || x >= SCREEN_W || y <= -TILE || y >= SCREEN_H) {
        x = -TILE;          /* out of view, and never round the coordinates' own end */
        y = 0;
    }
    words[1] = ((u32)x & 0xFFFFu) | (u32)y << 16;
    if (at + sizeof(SPRT) != l->end || l->state != PC_BACKDROP_PLACED || (!shift[0] && !shift[1])) return 0;
    for (int i = 0; i < 2; ++i) {
        int place = pixel(l->at[i]), screen = i ? SCREEN_H : SCREEN_W;
        index[i] = place / TILE;
        first[i] = -(place % TILE);
        cells[i] = (screen - first[i] + TILE - 1) / TILE;
        first[i] += shift[i];
    }
    int left = (int)floor(-(double)first[0] / TILE), top = (int)floor(-(double)first[1] / TILE);
    for (int row = top; first[1] + row * TILE < SCREEN_H; ++row) {
        for (int col = left; first[0] + col * TILE < SCREEN_W; ++col) {
            if (row >= 0 && row < cells[1] && col >= 0 && col < cells[0]) continue;     /* the game's own sprite is there */
            u32 *w = added[count++];
            w[0] = words[0];
            w[1] = ((u32)(first[0] + col * TILE) & 0xFFFFu) | (u32)(first[1] + row * TILE) << 16;
            w[2] = l->word[wrap(index[1] + row, l->rows) * l->cols + wrap(index[0] + col, l->cols)];
            w[3] = words[3];
        }
    }
    drawn[n].extra = count;
    *extra = (const u32 (*)[4])added;
    return count;
}

static void forget_drawn(void) {
    memset(drawn, 0, sizeof drawn);
    for (unsigned n = 0; n < PC_BACKDROP_LAYERS; ++n) drawn[n].state = -1;
}

void pc_backdrop_enable(double t) {
    fraction = t;
    back = 2;
    pass += 2;          /* what a bank still holds from before was not drawn in the pass before */
    forget_drawn();
    gpu_select_between_sprites(between_sprite);
}

void pc_backdrop_frame(int shown) {
    static const char *const names[] = {"placed", "first", "changed", "jump", "far", "odd"};

    for (unsigned n = 0; shown && n < PC_BACKDROP_LAYERS; ++n) {
        if (drawn[n].state < 0) continue;
        shown_total[drawn[n].state]++;
        filled_total += drawn[n].extra;
        if (logging) {
            printf("backdrop: pass %u layer %u from %d %d to %d %d at %d %d size %d %d %s sprites %u added %u\n", pass - 2, n,
                   drawn[n].from[0], drawn[n].from[1], drawn[n].to[0], drawn[n].to[1], drawn[n].at[0], drawn[n].at[1],
                   drawn[n].width, drawn[n].height, names[drawn[n].state], drawn[n].sprites, drawn[n].extra);
        }
    }
    forget_drawn();
    pass++;
}

void pc_backdrop_replay(double t) {
    fraction = t;
    back = 1;
    forget_drawn();
}

void pc_backdrop_report(void) {
    fprintf(stderr, "backdrop: placed=%llu left=%llu (first=%llu changed=%llu jump=%llu far=%llu odd=%llu) tiles-added=%llu\n",
            shown_total[PC_BACKDROP_PLACED],
            shown_total[PC_BACKDROP_FIRST] + shown_total[PC_BACKDROP_CHANGED] + shown_total[PC_BACKDROP_JUMP] +
                shown_total[PC_BACKDROP_FAR] + shown_total[PC_BACKDROP_ODD],
            shown_total[PC_BACKDROP_FIRST], shown_total[PC_BACKDROP_CHANGED], shown_total[PC_BACKDROP_JUMP], shown_total[PC_BACKDROP_FAR],
            shown_total[PC_BACKDROP_ODD], filled_total);
}

void pc_backdrop_log(int on) {
    logging = on;
}
