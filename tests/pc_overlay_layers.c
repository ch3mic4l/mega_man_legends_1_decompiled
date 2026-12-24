/* The layers of a picture (overlay_layers.c) on the real SDL presenter (dummy video, software renderer): two layers at once in every pair, empty
 * slots, the limits and the test card. Every layer here is one box of its own colour in the middle and one in a place of its own.
 * No game data. Prints what tests/test_pc_overlay.py reads; a failed check ends the program. */
#include "video.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "pc_overlay_layers.c:%d: %s (%s)\n", __LINE__, #c, SDL_GetError()); exit(1); } } while (0)
#define W 640
#define H 480
enum { FEATURES = PC_OVERLAY_LAYER_TEST_CARD };

static u8 window[W * H * 3];
static int textures, fits, font_reads, asked[PC_OVERLAY_LAYER_COUNT];
static int requests;
static u16 pages[2][1024 * 512];

static const u16 *read_page(void) {
    return pages[++requests % 2];
}

bool __real_SDL_RenderTexture(SDL_Renderer *r, SDL_Texture *t, const SDL_FRect *a, const SDL_FRect *b);
bool __wrap_SDL_RenderTexture(SDL_Renderer *r, SDL_Texture *t, const SDL_FRect *a, const SDL_FRect *b) {
    textures++;
    return __real_SDL_RenderTexture(r, t, a, b);
}
bool __real_SDL_SetRenderLogicalPresentation(SDL_Renderer *r, int w, int h, SDL_RendererLogicalPresentation m);
bool __wrap_SDL_SetRenderLogicalPresentation(SDL_Renderer *r, int w, int h, SDL_RendererLogicalPresentation m) {
    fits++;
    return __real_SDL_SetRenderLogicalPresentation(r, w, h, m);
}
void __real_pc_overlay_font_read(PcOverlayFont *font, const PcOverlayGameFont *game);
void __wrap_pc_overlay_font_read(PcOverlayFont *font, const PcOverlayGameFont *game) {
    font_reads++;
    REQUIRE(requests == font_reads && game->vram == pages[font_reads % 2]);
    __real_pc_overlay_font_read(font, game);
}
bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    SDL_RendererLogicalPresentation m;
    SDL_Surface *raw, *rgb;
    int w, h, y;

    REQUIRE(SDL_GetRenderLogicalPresentation(r, &w, &h, &m));
    REQUIRE(__real_SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
    REQUIRE((raw = SDL_RenderReadPixels(r, NULL)) != NULL);
    REQUIRE(__real_SDL_SetRenderLogicalPresentation(r, w, h, m));
    REQUIRE((rgb = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGB24)) != NULL && rgb->w == W && rgb->h == H);
    for (y = 0; y < H; y++) memcpy(window + y * W * 3, (u8 *)rgb->pixels + y * rgb->pitch, W * 3);
    SDL_DestroySurface(rgb);
    SDL_DestroySurface(raw);
    return __real_SDL_RenderPresent(r);
}

/* --- the layers --- */

static const PcOverlayColor color[PC_OVERLAY_LAYER_COUNT] = {{200, 0, 0, 255}, {0, 200, 0, 255}, {0, 0, 200, 255}, {200, 200, 0, 255}, {0, 200, 200, 255}, {200, 0, 200, 255}};

static const PcOverlay *layer(PcOverlayLayer slot) {
    PcOverlay *o = pc_overlay_layer_begin(slot);

    asked[slot]++;
    REQUIRE(o->count == 0 && o->font->version != 0);
    REQUIRE(pc_overlay_box(o, (PcOverlayPlace){PC_OVERLAY_CENTRE, 0.0f, 0.0f}, 0.2f, 0.2f, 0.0f, color[slot]) == 0);
    REQUIRE(pc_overlay_box(o, (PcOverlayPlace){PC_OVERLAY_TOP_LEFT, 0.2f * (float)slot, 0.0f}, 0.1f, 0.1f, 0.0f, color[slot]) == 0);
    return o;
}
static const PcOverlay *timer(void) { return layer(PC_OVERLAY_LAYER_TIMER); }
static const PcOverlay *crosshair(void) { return layer(PC_OVERLAY_LAYER_CROSSHAIR); }
static const PcOverlay *skip(void) { return layer(PC_OVERLAY_LAYER_SKIP); }
static const PcOverlay *options(void) { return layer(PC_OVERLAY_LAYER_OPTIONS); }
static const PcOverlay *quit_menu(void) { return layer(PC_OVERLAY_LAYER_QUIT); }
static const PcOverlay *card(void) { return layer(PC_OVERLAY_LAYER_TEST_CARD); }
static const PcOverlayLayerFn feature[PC_OVERLAY_LAYER_COUNT] = {crosshair, timer, skip, options, quit_menu, card};

static const PcOverlay *nothing(void) { return NULL; }
static const PcOverlay *empty(void) { return pc_overlay_layer_begin(PC_OVERLAY_LAYER_SKIP); }

/* `boxes` boxes and `lines` lines of 63 letters, whose look tells them apart */
static int boxes[2], lines[2];
static const PcOverlay *many(int which, PcOverlayLayer slot) {
    PcOverlay *o = pc_overlay_layer_begin(slot);
    char text[PC_OVERLAY_MAX_TEXT];

    for (int i = 0; i < boxes[which]; i++) {
        REQUIRE(pc_overlay_box(o, (PcOverlayPlace){PC_OVERLAY_TOP_LEFT, 0.0f, 0.0f}, 0.01f, 0.01f, 0.0f, (PcOverlayColor){(u8)which, (u8)i, 0, 255}) == 0);
    }
    memset(text, 'i', sizeof(text));
    text[sizeof(text) - 1] = 0;
    for (int i = 0; i < lines[which]; i++) {
        REQUIRE(pc_overlay_text(o, (PcOverlayPlace){PC_OVERLAY_TOP_LEFT, 0.0f, 0.0f}, 0.01f, (PcOverlayColor){(u8)which, (u8)i, 1, 255}, text) == 0);
    }
    return o;
}
static const PcOverlay *many_low(void) { return many(0, PC_OVERLAY_LAYER_TIMER); }
static const PcOverlay *many_high(void) { return many(1, PC_OVERLAY_LAYER_OPTIONS); }

/* the picture holds the low list's first `low` items, then the high list's first `high` */
static void holds(const PcOverlay *o, int low, int high) {
    REQUIRE(o != NULL && o->count == low + high);
    for (int i = 0; i < o->count; i++) {
        REQUIRE(o->item[i].look.color.r == (i >= low) && o->item[i].look.color.g == (i >= low ? i - low : i));
    }
}

/* --- pictures --- */

static PcVideo *video;

static const PcOverlay *present(void) {
    static u8 picture[320 * 240 * 3];
    const PcOverlay *o = pc_overlay_compose();
    char err[256];

    memset(picture, 40, sizeof(picture));
    textures = fits = 0;
    pc_video_set_overlay(video, o);
    REQUIRE(pc_video_present(video, picture, 320, 240, err, sizeof(err)) == 0);
    return o;
}

static int shows(int x, int y, PcOverlayColor c) {
    const u8 *p = window + (y * W + x) * 3;

    return p[0] == c.r && p[1] == c.g && p[2] == c.b;
}

static int own_box(int slot) { return shows(slot * 96 + 24, 24, color[slot]); }

static void clear(void) {
    for (int i = 0; i < PC_OVERLAY_LAYER_COUNT; i++) pc_overlay_layer_set((PcOverlayLayer)i, NULL);
}

int main(void) {
    static u8 advances[0x84], plain[sizeof(window)], pair[sizeof(window)];
    static const u16 cluts[1] = {(u16)(508 << 6 | 960 >> 4)};
    static const u8 colours[6] = {1, 2, 3, 4, 5, 6}, edges[16] = {0};
    const PcOverlayColor back = {40, 40, 40, 255};
    PcUserConfig config;
    SDL_Window **windows;
    char err[256];
    int a, b, pairs = 0;

    pc_user_config_init(&config);
    REQUIRE((video = pc_video_open_player(2, 0, &config, 0, err, sizeof(err))) != NULL);
    REQUIRE((windows = SDL_GetWindows(NULL)) != NULL && SDL_SetWindowSize(windows[0], W, H) && SDL_SyncWindow(windows[0]));
    SDL_free(windows);
    pc_video_pump(video);

    /* no layer: no list for the presenter, no look at the font */
    pc_overlay_layers_font(&(PcOverlayGameFont){NULL, advances, cluts, colours, edges}, read_page);
    REQUIRE(present() == NULL && present() == NULL && textures == 1 && fits == 0);
    memcpy(plain, window, sizeof(plain));
    pc_overlay_layer_set(PC_OVERLAY_LAYER_TIMER, nothing);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_OPTIONS, nothing);
    REQUIRE(present() == NULL && textures == 1 && fits == 0 && font_reads == 0 && requests == 0 && memcmp(plain, window, sizeof(plain)) == 0);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_SKIP, empty);
    REQUIRE(present() == NULL && textures == 1 && fits == 0 && memcmp(plain, window, sizeof(plain)) == 0);

    /* every pair, whichever was put in first: both are drawn, the upper one on top */
    for (a = 0; a < FEATURES; a++) {
        for (b = a + 1; b < FEATURES; b++) {
            for (int turn = 0; turn < 2; turn++) {
                clear();
                pc_overlay_layer_set((PcOverlayLayer)(turn ? b : a), feature[turn ? b : a]);
                pc_overlay_layer_set((PcOverlayLayer)(turn ? a : b), feature[turn ? a : b]);
                REQUIRE(present()->count == 4 && shows(W / 2, H / 2, color[b]) && own_box(a) && own_box(b));
                for (int c = 0; c < FEATURES; c++) REQUIRE(c == a || c == b || shows(c * 96 + 24, 24, back));
                REQUIRE(turn == 0 || memcmp(pair, window, sizeof(pair)) == 0);
                memcpy(pair, window, sizeof(pair));
            }
            /* the slots left over, with a feature that has nothing to draw */
            for (int c = 0; c < FEATURES; c++) {
                if (c != a && c != b) pc_overlay_layer_set((PcOverlayLayer)c, c == PC_OVERLAY_LAYER_SKIP ? empty : nothing);
            }
            REQUIRE(present()->count == 4 && memcmp(pair, window, sizeof(pair)) == 0);
            /* the upper one goes: the lower one is seen */
            pc_overlay_layer_set((PcOverlayLayer)b, NULL);
            REQUIRE(present()->count == 2 && shows(W / 2, H / 2, color[a]) && !own_box(b));
            pairs++;
        }
    }
    printf("pairs %d\n", pairs);

    /* the test card alone, the others not even asked */
    for (a = 0; a < PC_OVERLAY_LAYER_COUNT; a++) pc_overlay_layer_set((PcOverlayLayer)a, feature[a]);
    memset(asked, 0, sizeof(asked));
    REQUIRE(present()->count == 2 && shows(W / 2, H / 2, color[PC_OVERLAY_LAYER_TEST_CARD]));
    for (a = 0; a < FEATURES; a++) REQUIRE(asked[a] == 0 && shows(a * 96 + 24, 24, back));
    pc_overlay_layer_set(PC_OVERLAY_LAYER_TEST_CARD, NULL);
    REQUIRE(present()->count == 2 * FEATURES && shows(W / 2, H / 2, color[PC_OVERLAY_LAYER_QUIT]) && own_box(0) && own_box(1) && own_box(2));

    /* a black picture asks for no VRAM: the font held is used; the next picture that shows something reads it again */
    a = requests;
    pc_overlay_layers_hold(1);
    REQUIRE(present()->count == 2 * FEATURES && present()->count == 2 * FEATURES && requests == a && own_box(0));
    pc_overlay_layers_hold(0);
    REQUIRE(present()->count == 2 * FEATURES && requests == a + FEATURES);

    /* the limits: exactly full is no loss */
    clear();
    pc_overlay_layer_set(PC_OVERLAY_LAYER_TIMER, many_low);
    pc_overlay_layer_set(PC_OVERLAY_LAYER_OPTIONS, many_high);
    boxes[0] = 24;
    boxes[1] = PC_OVERLAY_MAX_ITEMS - 24;
    holds(present(), 24, PC_OVERLAY_MAX_ITEMS - 24);
    fprintf(stderr, "now too much\n");
    boxes[0] = 30;
    holds(present(), 24, PC_OVERLAY_MAX_ITEMS - 24);
    boxes[1] = PC_OVERLAY_MAX_ITEMS;
    holds(present(), 0, PC_OVERLAY_MAX_ITEMS);
    boxes[0] = boxes[1] = 0; /* 63 letters a line, 16 lines in 1024 */
    lines[0] = lines[1] = 10;
    holds(present(), 6, 10);
    lines[1] = 20;
    holds(present(), 0, 16);
    /* what is under a cut layer is left out whole, also when it would fit */
    lines[0] = 0;
    boxes[0] = 1;
    holds(present(), 0, 16);
    clear();
    REQUIRE(present() == NULL && memcmp(plain, window, sizeof(plain)) == 0);

    pc_video_close(video);
    puts("pc-overlay-layers: PASS");
    return 0;
}
