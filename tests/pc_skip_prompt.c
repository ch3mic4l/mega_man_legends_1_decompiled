/* The Skip prompt's layer (src/pc/features/skip/skip_prompt.c) on the real overlay lists: what it draws in each state, with each input, and
 * where. The skip, the clock, the Options screen, the input and the text boxes are made up here. No game data. */
#include "features/glyph_art.h"
#include "features/glyphs.h"
#include "features/options/bindings.h"
#include "features/options/options_screen.h"
#include "features/overlay/overlay.h"
#include "features/skip/skip.h"
#include "features/skip/skip_prompt.h"
#include "clock.h"
#include "mojislot.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "pc_skip_prompt.c:%d: %s\n", __LINE__, #c); exit(1); } } while (0)

MojiSlot Moji_work[5];
u8 D_800C4C48[16] = {1};
static PcSkipState state;
static PcOverlay options_list;
static int options_up, options_drawn, asked;
static u32 vblank = 1000;
static PcBindColumn column;
static const char *name;
static u16 shade;
static GlyphLayout layout;
static char face[3] = "A";

PcSkipState pc_skip_state(void) { return state; }
u32 pc_clock_vblanks(void) { return vblank; }
int pc_options_screen_up(void) { return options_up; }
const PcOverlay *pc_options_screen_overlay(void) { return options_drawn ? &options_list : NULL; }
PcBindColumn pc_glyph_ok(int *input, Glyph *picture) {
    asked++;
    memset(picture, 0, sizeof(*picture));
    picture->style = GLYPH_FACE;
    memcpy(picture->label, face, sizeof(face));
    *input = 7;
    return column;
}
GlyphLayout pc_glyph_layout(void) { return layout; }
void pc_glyph_pixels(const Glyph *glyph, u16 words[12][3]) {
    (void)glyph;
    for (int i = 0; i < 36; i++) words[i / 3][i % 3] = shade;
}
void pc_bindings_input_text(PcBindColumn c, int input, char *out, size_t size) {
    REQUIRE(c == column && input == 7);
    snprintf(out, size, "%s", name);
}

/* What the picture has; its rows in the game's pixels, from the top. */
static struct {
    int items, windows, rings, boxes, pictures, texts;
    float top, bottom, left, track, sweep;
    const char *label, *input;
    u32 version;
} got;

static int look(void) {
    const PcOverlay *o = pc_overlay_compose();

    memset(&got, 0, sizeof(got));
    if (o == NULL) return 0;
    for (int i = 0; i < o->count; i++) {
        const PcOverlayItem *item = &o->item[i];
        float bottom = 240.0f - item->place.y * 240.0f, top = bottom - item->look.h * 240.0f, right = item->place.x * 240.0f;

        REQUIRE(item->place.anchor == PC_OVERLAY_BOTTOM_RIGHT);
        got.items++;
        if (item->look.kind == PC_OVERLAY_WINDOW) {
            got.windows++;
            got.top = top;
            got.bottom = bottom;
            got.left = right + item->look.w * 240.0f;
            REQUIRE(i == 0 && fabsf(right - 8.0f) < 0.01f);
            continue;
        }
        REQUIRE(top > got.top && bottom < got.bottom && right > 8.0f && right + item->look.w * 240.0f < got.left);     /* all in the window */
        if (item->look.kind == PC_OVERLAY_RING) {
            REQUIRE(item->look.start == 0.0f);
            if (got.rings++ == 0) got.track = item->look.sweep;
            else got.sweep = item->look.sweep;
        } else if (item->look.kind == PC_OVERLAY_BOX) {
            got.boxes++;
        } else if (item->look.kind == PC_OVERLAY_PICTURE) {
            got.pictures++;
            got.version = item->look.picture.version;
            REQUIRE(fabsf(item->look.w * 240.0f - 12.0f) < 0.01f && fabsf(item->look.h * 240.0f - 12.0f) < 0.01f);
            if (layout == GLYPH_OFF) {
                REQUIRE(item->look.picture.w == 12 && item->look.picture.h == 12);
                REQUIRE(memcmp(item->look.picture.rgba, o->item[0].look.font->palette[shade & 3], 4) == 0);
            } else { /* the ground of the disc, left of the letter: green for A, red for B (docs/design-2.0/glyphs.md) */
                const u8 *p = item->look.picture.rgba + (48 * 96 + 12) * 4;

                REQUIRE(item->look.picture.w == 96 && item->look.picture.h == 96);
                REQUIRE(p[3] == 255 && p[2] < 80 && (face[0] == 'A' ? p[1] > p[0] + 60 : p[0] > p[1] + 60));
            }
        } else if (got.texts++ == 0 && got.boxes) {
            got.input = item->look.text;
        } else {
            got.label = item->look.text;
        }
    }
    return 1;
}

static void box(int i, int y, int lines) {
    Moji_work[i].flags = lines ? 1u << 31 : 0;
    Moji_work[i].y = (u16)y;
    Moji_work[i].hcells = (u8)lines;
    Moji_work[i].hB6 = 4;
}

static void again(void) {               /* a new prompt, with every closed box forgotten */
    state.show = PC_SKIP_HIDDEN;
    vblank += 100;
    REQUIRE(!look());
    state.show = PC_SKIP_SHOWN;
}

static u16 vram[1024 * 512];
static const u16 *read_vram(void) { return vram; }

int main(void) {
    static u16 cluts[8];
    static u8 advances[256], window[6] = {0x40, 0x60, 0xC0, 0x20, 0x20, 0x80}, edges[16];
    float top;

    pc_overlay_layers_font(&(PcOverlayGameFont){NULL, advances, cluts, window, edges}, read_vram);
    REQUIRE(!look());
    pc_skip_prompt_start();

    /* hidden: nothing, and nothing asked */
    REQUIRE(!look() && asked == 0);

    /* the pad: text, picture, track, and the progress as it is */
    state.show = PC_SKIP_SHOWN;
    column = PC_BIND_GAMEPAD;
    shade = 0x1111;
    REQUIRE(look());
    REQUIRE(got.windows == 1 && got.rings == 1 && got.track == 1.0f && got.pictures == 1 && got.texts == 1 && got.boxes == 0);
    REQUIRE(strcmp(got.label, "Skip Cutscene") == 0 && got.version == 1);
    for (int held = 1; held < 180; held++) {
        state.progress = (float)held / 180.0f;
        REQUIRE(look() && got.rings == 2 && got.sweep == state.progress && got.version == 1);
    }
    state.progress = 0.0f;              /* let go */
    REQUIRE(look() && got.rings == 1);
    shade = 0x2222;                     /* another button picture */
    REQUIRE(look() && got.version == 2);
    layout = GLYPH_YBAX;                /* a picture of our own, made once */
    REQUIRE(look() && got.pictures == 1 && got.version == 3);
    REQUIRE(look() && got.version == 3);
    face[0] = 'B';
    REQUIRE(look() && got.version == 4);
    layout = GLYPH_OFF;                 /* and the game's cell again, though it is as it was */
    REQUIRE(look() && got.version == 5);
    REQUIRE(look() && got.version == 5);

    /* a key and a mouse button, and another name from one picture to the next */
    column = PC_BIND_KEYBOARD;
    name = "Left Shift";
    REQUIRE(look() && got.pictures == 0 && got.boxes == 1 && got.texts == 2 && strcmp(got.input, "Left Shift") == 0);
    REQUIRE(strcmp(got.label, "Skip Cutscene") == 0);
    column = PC_BIND_MOUSE;
    name = "Left click";
    REQUIRE(look() && strcmp(got.input, "Left click") == 0);

    /* the scene is over and the skip has not seen it yet */
    for (int show = PC_SKIP_SHOWN; show <= PC_SKIP_SKIPPING; show++) {
        state = (PcSkipState){(PcSkipShow)show, 1.0f, 0};
        D_800C4C48[0] = 0;
        REQUIRE(!look());
        D_800C4C48[0] = 1;
        REQUIRE(look());
    }

    /* skipping: a word, a full ring, nothing to hold */
    asked = 0;
    state = (PcSkipState){PC_SKIP_SKIPPING, 1.0f, 1};
    REQUIRE(look() && got.items == 4 && got.sweep == 1.0f && got.texts == 1 && strcmp(got.label, "Skipping") == 0 && asked == 0);

    /* the Options screen, up or still drawn */
    state = (PcSkipState){PC_SKIP_SHOWN, 0.5f, 0};
    options_up = 1;
    REQUIRE(!look());
    options_up = 0;
    options_drawn = 1;
    REQUIRE(!look());
    options_drawn = 0;
    REQUIRE(look());

    /* places. A box of three lines at y = 170 takes the rows 165 to 211, its frame included. */
    again();
    REQUIRE(look() && got.top > 199.9f && got.top < 200.1f && got.bottom < 222.5f);
    top = got.top;
    box(0, 170, 3);
    REQUIRE(look() && got.top > 11.9f && got.top < 12.1f);              /* to the top right */
    box(0, 0, 0);
    vblank += 60;
    REQUIRE(look() && got.top < 12.1f);                                 /* and stays there when the box is gone */
    again();
    REQUIRE(look() && got.top == top);                                  /* a new prompt starts at the bottom right */
    box(1, 20, 3);
    REQUIRE(look() && got.top == top);                                  /* a box elsewhere moves nothing */
    box(0, 170, 3);
    REQUIRE(look() && got.top >= 61.0f + 2.0f && got.bottom <= 165.0f - 2.0f);     /* between the two */
    again();
    box(1, 0, 0);
    vblank += 4;
    REQUIRE(look() && got.top >= 63.0f);                                /* a box that closed this moment is still on the picture */
    again();
    REQUIRE(look() && got.top < 12.1f);

    /* the scene's own skip keeps the picture, so a box still has the right of way; run fast nothing is seen of the box */
    box(0, 0, 0);
    again();
    REQUIRE(look() && got.top == top);
    box(0, 170, 3);
    state = (PcSkipState){PC_SKIP_SKIPPING, 1.0f, 1};
    REQUIRE(look() && got.top == top);
    state.unseen = 0;
    REQUIRE(look() && got.top < 12.1f);
    state = (PcSkipState){PC_SKIP_SHOWN, 0.0f, 0};

    /* every place of one box, of one line to six: never over it */
    for (int lines = 1; lines <= 6; lines++) {
        for (int y = 5; y + lines * 12 + 5 <= 240; y++) {
            box(0, y, lines);
            again();
            REQUIRE(look() && (got.top >= (float)(y + lines * 12 + 5) || got.bottom <= (float)(y - 5)));
        }
    }
    puts("pc-skip-prompt: PASS");
    return 0;
}
