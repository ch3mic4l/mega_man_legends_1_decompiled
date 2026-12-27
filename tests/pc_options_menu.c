/* Driver of tests/test_options_menu.py: the real page model over the real option table and a made-up font. Arguments are steps: `BUTTON` or
 * `BUTTON*N` (held for N passes, then let go), `open`, `draw`; `set:KEY=VALUE` is in force from the start, wherever it stands, and so is `scale:N`, the renderer's scale. Each button step prints every sound it made, then the state. */
#include "../src/pc/features/options/options_menu.h"
#include "../src/pc/features/aim/crosshair.h"
#include "../src/pc/features/render_scale.h"
#include "../src/pc/features/smooth_edges.h"
#include "pad.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const struct { const char *name; u16 bit; } buttons[] = {
    {"up", PC_PAD_UP}, {"down", PC_PAD_DOWN}, {"left", PC_PAD_LEFT}, {"right", PC_PAD_RIGHT}, {"l1", PC_PAD_L1}, {"r1", PC_PAD_R1},
    {"l2", PC_PAD_L2}, {"r2", PC_PAD_R2}, {"cross", PC_PAD_CROSS}, {"circle", PC_PAD_CIRCLE}, {"square", PC_PAD_SQUARE},
    {"triangle", PC_PAD_TRIANGLE}, {"start", PC_PAD_START}, {"l2r2", PC_PAD_L2 | PC_PAD_R2}};

static int scale = 1;

int pc_render_scale_option(void) {
    return scale;
}

static void changed(PcOptionId id) {
    printf("changed %s\n", pc_option_row(id)->key);
}

static void state(void) {
    int row = pc_options_menu_row();
    char value[64] = "-";

    if (row >= 0 && pc_option_name((PcOptionId)row, pc_option_stored((PcOptionId)row), value, sizeof(value)) != 0) strcpy(value, "-");
    printf("state %d %s %s\n", pc_options_menu_page(), row < 0 ? "-" : pc_option_row((PcOptionId)row)->key, value);
}

static void press(const char *arg) {
    const char *star = strchr(arg, '*');
    size_t n = star != NULL ? (size_t)(star - arg) : strlen(arg);
    int passes = star != NULL ? atoi(star + 1) : 1;

    for (size_t i = 0; i < sizeof(buttons) / sizeof(*buttons); i++) {
        if (strlen(buttons[i].name) != n || strncmp(buttons[i].name, arg, n) != 0) continue;
        for (int pass = 0; pass < passes; pass++) {
            PcOptionsCue cue = pc_options_menu_pass(buttons[i].bit, pass == 0 ? buttons[i].bit : 0);

            if (cue != PC_OPTIONS_CUE_NONE) printf("cue %d %s\n", pass, cue == PC_OPTIONS_CUE_MOVE ? "move" : "change");
        }
        pc_options_menu_pass(0, 0);
        state();
        return;
    }
    fprintf(stderr, "bad step %s\n", arg);
    exit(2);
}

static void draw(void) {
    static PcOverlayFont font;
    static PcOverlay list;
    static u8 pixels[48 * 12 * 4];
    const PcOptionsLayout layout = {{28, 32, 264, 12, 5}, {28, 62, 264, 108, 5}, {28, 188, 264, 24, 5}};
    const PcOptionsIcons icons = {.cursor = {pixels, 12, 12, 1}, .l2 = {pixels + 4, 12, 12, 1}, .r2 = {pixels + 8, 12, 12, 1}, .shapes = {pixels, 48, 12, 1}, .keys = NULL};

    font.version = 1;
    memset(font.advance, 6, sizeof(font.advance));
    memset(font.ink, 5, sizeof(font.ink));
    pc_overlay_clear(&list, &font);
    pc_options_menu_draw(&list, &layout, &icons);
    for (int i = 0; i < list.count; i++) {
        const PcOverlayItem *it = &list.item[i];
        float w = it->look.kind == PC_OVERLAY_TEXT ? pc_overlay_text_width(&font, it->look.h, it->look.text) : it->look.w;

        printf("item %d %.1f %.1f %.1f %.1f %d %s\n", (int)it->look.kind, (it->place.x - w / 2) * 240 + 160, (it->place.y - it->look.h / 2) * 240 + 120,
               w * 240, it->look.h * 240, it->look.color.r,
               it->look.kind == PC_OVERLAY_TEXT ? it->look.text : it->look.picture.rgba == icons.cursor.rgba && it->look.w * 240 < 20 ? "cursor"
               : it->look.picture.rgba == icons.l2.rgba ? "L2" : it->look.picture.rgba == icons.r2.rgba ? "R2" : "-");
    }
}

/* Composite over transparent black. Report every pixel including the empty border. */
static void pixels(void) {
    PcOverlay list;
    PcOverlayRect shown = {0, 0, 320, 240};
    u8 canvas[25][25][4] = {0}, image[25 * 25 * 4];

    pc_overlay_clear(&list, NULL);
    pc_crosshair_mark(&list, (PcOverlayPlace){PC_OVERLAY_CENTRE, 0, 0});
    for (int i = 0; i < list.count; i++) {
        PcOverlayRect rect;
        pc_overlay_item_rect(&list.item[i], &shown, &rect);
        if (rect.x < 147 || rect.y < 107 || rect.x + rect.w > 172 || rect.y + rect.h > 132) exit(3);
        pc_overlay_item_draw(&list.item[i].look, 240, rect.w, rect.h, image);
        for (int y = 0; y < rect.h; y++) {
            for (int x = 0; x < rect.w; x++) {
                u8 *src = image + 4 * (y * rect.w + x);
                u8 *dst = canvas[rect.y + y - 107][rect.x + x - 147];
                for (int c = 0; c < 4; c++) dst[c] = src[c] + (dst[c] * (255 - src[3]) + 127) / 255;
            }
        }
    }
    printf("pixels ");
    for (size_t i = 0; i < sizeof(canvas); i++) printf("%02x", ((u8 *)canvas)[i]);
    puts("");
}

/* Compare actual positioned pixels. Keep an empty margin around the largest sight (207 at 2160). */
static void shape(int height, int width, int size, int alpha, u8 *canvas) {
    PcOverlay list;
    PcOverlayRect shown = {0, 0, width, height};
    static u8 image[211 * 211 * 4];
    int ink = 0, edge = 0;

    memset(canvas, 0, 211 * 211);
    pc_overlay_clear(&list, NULL);
    pc_overlay_cross(&list, (PcOverlayPlace){PC_OVERLAY_CENTRE, 0, 0}, size, (PcOverlayColor){255, 255, 255, alpha});
    if (list.count != (alpha == 255 ? 4 : 1)) exit(4);
    for (int i = 0; i < list.count; i++) {
        PcOverlayRect r;
        pc_overlay_item_rect(&list.item[i], &shown, &r);
        r.x += 105 - width / 2;
        r.y += 105 - height / 2;
        if (r.x < 0 || r.y < 0 || r.x + r.w > 211 || r.y + r.h > 211) exit(5);
        pc_overlay_item_draw(&list.item[i].look, height, r.w, r.h, image);
        for (int y = 0; y < r.h; y++) {
            for (int x = 0; x < r.w; x++) {
                const u8 *pixel = image + 4 * (y * r.w + x);
                if (!pixel[3]) continue;
                if (pixel[3] != alpha) exit(6);
                canvas[(r.y + y) * 211 + r.x + x] = pixel[0] ? 2 : 1;
            }
        }
    }
    for (int i = 0; i < 211 * 211; i++) {
        ink += canvas[i] == 2;
        edge += canvas[i] == 1;
    }
    if (!ink || !edge) exit(7);
}

/* A 20 by 10 box, inset 12 and 6 pixels from each anchor on a translated picture. */
static void anchors(void) {
    const PcOverlayRect shown = {7, 9, 320, 240};
    const int expected[][2] = {{19, 15}, {295, 15}, {19, 233}, {295, 233}, {169, 130}};
    for (int i = 0; i < 5; i++) {
        PcOverlay list;
        PcOverlayRect r;
        pc_overlay_clear(&list, NULL);
        if (pc_overlay_box(&list, (PcOverlayPlace){i, 12.0f / 240, 6.0f / 240},
                           20.0f / 240, 10.0f / 240, 0, (PcOverlayColor){255, 255, 255, 255}) < 0) exit(9);
        pc_overlay_item_rect(&list.item[0], &shown, &r);
        if (r.x != expected[i][0] || r.y != expected[i][1]) {
            fprintf(stderr, "anchor %d at %d,%d, expected %d,%d\n", i, r.x, r.y, expected[i][0], expected[i][1]);
            exit(9);
        }
    }
    puts("anchors 5");
}

static void shapes(int height) {
    static u8 opaque[211 * 211], faded[211 * 211];
    for (int width = height; width <= height + 1; width++) {
        for (int size = 1; size <= 10; size++) {
            shape(height, width, size, 255, opaque);
            for (int percent = 90; percent >= 10; percent -= 10) {
                shape(height, width, size, (percent * 255 + 50) / 100, faded);
                for (int i = 0; i < 211 * 211; i++) {
                    if (opaque[i] != faded[i]) {
                        fprintf(stderr, "height %d width %d size %d opacity %d pixel %d,%d: %d vs %d\n",
                                height, width, size, percent, i % 211 - 105, i / 211 - 105, opaque[i], faded[i]);
                        exit(8);
                    }
                }
            }
        }
    }
    printf("shapes %d\n", height);
}

static const char *no_renderer(int value) {
    (void)value;
    return "Not included in this build";
}

struct VkDev { int fail; };
static const char *available(struct VkDev *dev, UpscaleVersion version, int inputs, char *name) {
    if (!inputs) abort();
    if (dev->fail == (int)version) return "failed";
    strcpy(name, version == UPSCALE_23 ? "2.3.4" : "3.1.6");
    return NULL;
}

int main(int argc, char **argv) {
    char err[256];
    char *none[] = {argv[0], NULL};
    int one = 1;

    pc_options_menu_on_change(changed);
    struct VkDev device = {-1};
    if (PC_FSR_JOINED) pc_option_probe(&device, available);
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "scale:", 6) == 0) scale = atoi(argv[i] + 6);
        if (strncmp(argv[i], "set:", 4) == 0 && pc_option_command(argv[i] + 4, err, sizeof(err)) < 0) return fprintf(stderr, "%s\n", err), 2;
    }
    if (argc > 1 && strcmp(argv[1], "player") == 0) {
        pc_option_player_start(1);
        argv++, argc--;
    }
    if (argc > 1 && strncmp(argv[1], "probe:", 6) == 0) {
        device.fail = atoi(argv[1] + 6);
        pc_option_probe(&device, available);
        argv++, argc--;
    }
    if (argc > 1 && strcmp(argv[1], "norenderer") == 0) { /* a program built without the renderer: its row's check, as renderer_opt.c's */
        pc_option_set_check(PC_OPT_RENDERER, no_renderer);
        argv++, argc--;
    }
    pc_smooth_edges_args(&one, none);   /* its row's own check */
    pc_option_start();
    pc_options_menu_open();
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "set:", 4) == 0 || strncmp(argv[i], "scale:", 6) == 0) {
            continue;
        } else if (strcmp(argv[i], "open") == 0) {
            pc_options_menu_open();
            state();
        } else if (strcmp(argv[i], "pixels") == 0) {
            pixels();
        } else if (strcmp(argv[i], "anchors") == 0) {
            anchors();
        } else if (strncmp(argv[i], "shapes:", 7) == 0) {
            shapes(atoi(argv[i] + 7));
        } else if (strcmp(argv[i], "draw") == 0) {
            draw();
        } else {
            press(argv[i]);
        }
    }
    return 0;
}
