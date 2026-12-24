/* Driver of tests/test_options_menu.py: the real page model over the real option table and a made-up font. Arguments are steps: `BUTTON` or
 * `BUTTON*N` (held for N passes, then let go), `open`, `draw`; `set:KEY=VALUE` is in force from the start, wherever it stands, and so is `scale:N`, the renderer's scale. Each button step prints every sound it made, then the state. */
#include "../src/pc/features/options/options_menu.h"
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
    const PcOptionsIcons icons = {{pixels, 12, 12, 1}, {pixels + 4, 12, 12, 1}, {pixels + 8, 12, 12, 1}, {pixels, 48, 12, 1}};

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

int main(int argc, char **argv) {
    char err[256];
    char *none[] = {argv[0], NULL};
    int one = 1;

    pc_options_menu_on_change(changed);
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "scale:", 6) == 0) scale = atoi(argv[i] + 6);
        if (strncmp(argv[i], "set:", 4) == 0 && pc_option_command(argv[i] + 4, err, sizeof(err)) < 0) return fprintf(stderr, "%s\n", err), 2;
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
        } else if (strcmp(argv[i], "draw") == 0) {
            draw();
        } else {
            press(argv[i]);
        }
    }
    return 0;
}
