/* Linked into the real game by tests/test_options_screen.py, which wraps the pads_update hook. Prints a `screen` line whenever the game's screen,
 * the page or the cursor changes, a `picture` line with a sum of the game's own picture (without the overlay) on a page that has stood for a while,
 * an `under` line with the lightest grey the overlay covers there, a `style` line with the windows' colours, and at the exit the state the two runs of a comparison must share.
 * OPTIONS_SETTINGS=FILE: a `kept` line in the pass in which the Options screen closed, after the program's own handler (which saves there): when
 * the settings file was last written, and its lines as they are at that moment (`|` for a line's end); `unreadable` for a file that cannot be read.
 * OPTIONS_SHOTS=DIR keeps a picture of each page as the player sees it, with the overlay blended over it (game pictures: never commit them). */
#include "display.h"
#include "gpu_soft.h"
#include "gpu_classic.h"
#include "hooks.h"
#include "mojislot.h"
#include "taskrec.h"
#include "../src/pc/features/options/options_menu.h"
#include "../src/pc/features/options/options_screen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define SCALE 3
#define START_STATE 4   /* Game_work[0] in the START menu */
#define TITLE_OPTIONS 6 /* the title task's state on its Options screen */

extern u8 ps1ram[], Game_work[], Player_work[];
extern MojiSlot Moji_work[];
extern u32 Start_menu_step[], Pad_layout_message[];

static u32 fnv(const u8 *p, size_t n) {
    u32 h = 2166136261u;

    while (n-- != 0) h = (h ^ *p++) * 16777619u;
    return h;
}

static void hex(const char *name, const u8 *p, size_t n) {
    printf("%s ", name);
    for (size_t i = 0; i < n; i++) printf("%02x", p[i]);
    printf("\n");
}

static void blend(u8 *rgb, int w, int h, const PcOverlayItem *item) {
    PcOverlayInside in;
    PcOverlayRect r;
    u8 *px;

    pc_overlay_item_rect(item, &(PcOverlayRect){0, 0, w, h}, &r);
    if (pc_overlay_item_inside(&item->look, h, r.w, r.h, &in)) { /* as mix_inside in overlay_sdl.c */
        for (int y = r.y + in.area.y; y < r.y + in.area.y + in.area.h; y++) {
            for (int x = r.x + in.area.x; x < r.x + in.area.x + in.area.w; x++) {
                u8 one[4];

                if (y < 0 || y >= h || x < 0 || x >= w) continue;
                memcpy(one, rgb + (y * w + x) * 3, 3);
                pc_overlay_inside_mix(&in, one, 1);
                memcpy(rgb + (y * w + x) * 3, one, 3);
            }
        }
    }
    px = malloc((size_t)r.w * (size_t)r.h * 4);
    pc_overlay_item_draw(&item->look, h, r.w, r.h, px);
    for (int y = 0; y < r.h; y++) {
        for (int x = 0; x < r.w; x++) {
            const u8 *s = px + (y * r.w + x) * 4;

            if (r.y + y < 0 || r.y + y >= h || r.x + x < 0 || r.x + x >= w) continue;
            for (int c = 0; c < 3; c++) {
                u8 *d = rgb + ((r.y + y) * w + r.x + x) * 3 + c;

                *d = (u8)(*d * (255 - s[3]) / 255 + s[c]);
            }
        }
    }
    free(px);
}

/* The game's own picture on show. */
static const u8 *picture(PcDisplayArea *a) {
    static u8 rgb[PC_DISPLAY_RGB_MAX];

    pc_display_area(a);
    pc_display_rgb(gpu_soft_vram(), a, rgb, sizeof(rgb));
    return rgb;
}

/* The brightest grey of the game's own picture under what the overlay draws: its letters are far lighter than a window's inside. */
static int under(const u8 *rgb, const PcDisplayArea *a) {
    const PcOverlay *o = pc_options_screen_overlay();
    int most = 0, w = (int)a->w, h = (int)a->h;

    for (int i = 0; o != NULL && i < o->count; i++) {
        PcOverlayRect r;

        pc_overlay_item_rect(&o->item[i], &(PcOverlayRect){0, 0, w, h}, &r);
        for (int y = r.y < 0 ? 0 : r.y; y < r.y + r.h && y < h; y++) {
            for (int x = r.x < 0 ? 0 : r.x; x < r.x + r.w && x < w; x++) {
                const u8 *p = rgb + (y * w + x) * 3;
                int grey = p[0] < p[1] ? p[0] : p[1];

                if (p[2] < grey) grey = p[2];
                if (grey > most) most = grey;
            }
        }
    }
    return most;
}

/* Both flat colours (added, taken away; 5 bits each) of the game's windows, from their packets, and of ours. */
static void styles(int page) {
    const PcOverlay *o = pc_options_screen_overlay();

    printf("style page=%d game=", page);
    for (int i = 0; i < 5; i++) {
        if (Moji_work[i].flags >> 31 == 0) continue;
        for (int k = 0; k < 6; k++) printf("%02x", PS1_P(const u8, Moji_work[i].prim[k / 3])[4 + k % 3] >> 3);
        printf(",");
    }
    printf(" ours=");
    for (int i = 0; o != NULL && i < o->count; i++) {
        PcOverlayInside in;

        if (!pc_overlay_item_inside(&o->item[i].look, 240, 100, 100, &in)) continue;
        printf("%02x%02x%02x%02x%02x%02x,", in.added.r >> 3, in.added.g >> 3, in.added.b >> 3, in.taken.r >> 3, in.taken.g >> 3, in.taken.b >> 3);
    }
    printf("\n");
}

static void shot(const char *name) {
    static u8 big[320 * SCALE * 240 * SCALE * 3];
    const u8 *small;
    const PcOverlay *o = pc_options_screen_overlay();
    PcDisplayArea a;
    char path[512];
    FILE *f;

    if (getenv("OPTIONS_SHOTS") == NULL) return;
    small = picture(&a);
    for (int y = 0; y < 240 * SCALE; y++) {
        for (int x = 0; x < 320 * SCALE; x++) {
            memcpy(big + (y * 320 * SCALE + x) * 3, small + (y * (int)a.h / (240 * SCALE) * (int)a.w + x * (int)a.w / (320 * SCALE)) * 3, 3);
        }
    }
    for (int i = 0; o != NULL && i < o->count; i++) blend(big, 320 * SCALE, 240 * SCALE, &o->item[i]);
    snprintf(path, sizeof(path), "%s/%s.ppm", getenv("OPTIONS_SHOTS"), name);
    f = fopen(path, "wb");
    fprintf(f, "P6\n%d %d\n255\n", 320 * SCALE, 240 * SCALE);
    fwrite(big, 3, 320 * SCALE * 240 * SCALE, f);
    fclose(f);
}

static void at_exit(void) {
    hex("game", Game_work, 0x210);
    hex("player", Player_work, 0x5F4);
    printf("ram %08x\n", fnv(ps1ram, 0x200000));
}

/* Reference for --no-options-pages. Draw an opaque black quad in place of
 * the game's subtract, then let its normal tint, frame and text draw. */
static void reference(const u32 *words, u32 count, void *user) {
    if (count == 5 && words[0] >> 24 == 0x2A && Moji_work[0].w48 == (s32)Pad_layout_message[0]) {
        for (int i = 0; i < 5; i++) {
            if (Moji_work[i].flags >> 31 && words == PS1_P(const u32, Moji_work[i].prim[1]) + 1) {
                u32 black[5] = {0x28000000, words[1], words[2], words[3], words[4]};
                gpu_soft_sink(black, count, user);
                return;
            }
        }
    }
    gpu_soft_sink(words, count, user);
}

static void kept_line(void) {
    const char *path = getenv("OPTIONS_SETTINGS");
    struct stat st;
    FILE *f;
    int c;

    if (path == NULL) return;
    printf("kept pass=%u ", pc_hooks_frames_completed() + 1);
    if (stat(path, &st) != 0 || (f = fopen(path, "rb")) == NULL) {
        printf("unreadable\n");
    } else {
        printf("written=%lld%09ld file=", (long long)st.st_mtim.tv_sec, (long)st.st_mtim.tv_nsec);
        while ((c = fgetc(f)) != EOF) putchar(c == '\n' ? '|' : c);
        fclose(f);
        putchar('\n');
    }
    fflush(stdout);
}

void __real_pc_hook_pads_update(void);
void __wrap_pc_hook_pads_update(void) {
    static int called, drawing, was[7] = {-1}, since, up;
    int shown = (Moji_work[0].flags >> 31) != 0 && Moji_work[0].w48 == (s32)Pad_layout_message[0];
    int now[7] = {Game_work[0], Title_task_rec.b.state, (int)Start_menu_step[0], shown, 0, 0, 0};
    char name[96];

    if (called++ == 0) atexit(at_exit);
    __real_pc_hook_pads_update();
    if (up && !pc_options_screen_up()) kept_line(); /* the handler closed the screen in this call */
    up = pc_options_screen_up();
    if (!drawing && (Game_work[0] == START_STATE || Title_task_rec.b.state == TITLE_OPTIONS)) { /* a run without a window draws nothing by itself */
        gpu_soft_install();
        if (getenv("OPTIONS_REFERENCE")) gpu_set_prim_sink(reference, NULL);
        drawing = 1;
    }
    now[4] = pc_options_menu_page();
    now[5] = pc_options_menu_row();
    since = memcmp(now, was, sizeof(now)) != 0 ? 0 : since + 1;
    if (since == 0 && (Game_work[0] == START_STATE || Title_task_rec.b.state == TITLE_OPTIONS || was[3] == 1)) {
        printf("screen pass=%u game=%d title=%d step=%08x shown=%d page=%d row=%d\n", pc_hooks_frames_completed() + 1, now[0], now[1], (u32)now[2], shown, now[4], now[5]);
        fflush(stdout);
    }
    if (shown && since == 25) {
        PcDisplayArea a;
        const u8 *rgb = picture(&a);

        printf("picture pass=%u page=%d sum=%08x\n", pc_hooks_frames_completed() + 1, now[4], fnv(rgb, (size_t)a.w * a.h * 3));
        printf("under page=%d items=%d grey=%d\n", now[4], pc_options_screen_overlay() != NULL ? pc_options_screen_overlay()->count : 0, under(rgb, &a));
        styles(now[4]);
    }
    if (shown && (since == 8 || since == 25)) {
        snprintf(name, sizeof(name), "%s-%d-%d-%d", now[0] == START_STATE ? "start" : "title", now[4], now[5], since);
        shot(name);
    }
    if (since == 30 && shown && getenv("OPTIONS_SHOTS") != NULL) {
        for (int i = 0; i < 5; i++) {
            const MojiSlot *s = &Moji_work[i];

            printf("slot %d flags=%08x x=%d y=%d cells=%d,%d margin=%d,%d quad=%d,%d..%d,%d\n", i, s->flags, (s16)s->x, (s16)s->y, s->wcells,
                   s->hcells, s->hB4, s->hB6, s->quad[0], s->quad[1], s->quad[6], s->quad[7]);
        }
    }
    if (!shown && since == 40 && now[0] == START_STATE) {
        snprintf(name, sizeof(name), "menu-%08x", (u32)now[2]);
        shot(name);
    }
    memcpy(was, now, sizeof(was));
}
