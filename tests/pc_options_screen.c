/* Linked into the real game by tests/test_options_screen.py, which wraps the pads_update hook. Prints a `screen` line whenever the game's screen,
 * the page or the cursor changes, a `picture` line with a sum of the game's own picture (without the overlay) on a page that has stood for a while,
 * an `under` line with the lightest grey the overlay covers there, a `style` line with the windows' colours, and at the exit the state the two runs of a comparison must share.
 * OPTIONS_SETTINGS=FILE: a `kept` line in the pass in which the Options screen closed, after the program's own handler (which saves there): when
 * the settings file was last written, and its lines as they are at that moment (`|` for a line's end); `unreadable` for a file that cannot be read.
 * OPTIONS_SHOTS=DIR keeps a picture of each page as the player sees it, with the overlay blended over it (game pictures: never commit them).
 * OPTIONS_TRACE=FILE (the test also wraps the frame hook): one line for EVERY pass of the frame loop, written at its top, whatever is on the screen:
 *
 *     PASS RAM PADS CALLS GAME PLAYER
 *
 * RAM is a sum of the game's whole memory (the arena, ps1ram first, and the scratchpad) at the top of the pass, PADS one of the same memory just
 * after each run of the pads_update handlers since the last top (CALLS of them; the Options screen closes and saves in one of these), GAME and
 * PLAYER sums of Game_work and of the player's work at the top. OPTIONS_POKE=KIND:PASS is the comparison's control. `held`: the last byte of
 * ps1ram is really another one in the game's memory from the top of that pass to the top of the next, where it is put back; `ram`, `pads`,
 * `game`, `player`: a byte is another one only while that one sum of that pass is made. */
#include "display.h"
#include "gpu_soft.h"
#include "gpu_classic.h"
#include "hooks.h"
#include "mojislot.h"
#include "runtime.h"
#include "taskrec.h"
#include "../src/pc/features/options/options_menu.h"
#include "../src/pc/features/options/options_screen.h"

#include <stdint.h>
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

typedef uint64_t u64;

static FILE *trace;
static u32 top, pads_calls, poke_pass;
static u64 pads_sum;
static const char *poke_kind = "";
static int held; /* the `held` byte is changed in the game's memory now */

/* As in tests/pc_options_twin.c: each step is a bijection of its lane, so one changed word always changes the sum. */
static u64 sum(u64 seed, const void *data, size_t n) {
    u64 h[4] = {seed ^ 1, seed ^ 2, seed ^ 3, seed ^ 4}, w[4];
    const u8 *p = data;

    if (n % sizeof(w) != 0) abort();
    for (; n != 0; n -= sizeof(w), p += sizeof(w)) {
        memcpy(w, p, sizeof(w));
        for (int i = 0; i < 4; i++) {
            h[i] = (h[i] ^ w[i]) * 0x9E3779B97F4A7C15ull;
            h[i] ^= h[i] >> 29;
        }
    }
    for (int i = 1; i < 4; i++) h[0] = (h[0] ^ h[i]) * 0x9E3779B97F4A7C15ull, h[0] ^= h[0] >> 29;
    return h[0];
}

static int poked(const char *kind, u32 pass) {
    return pass == poke_pass && strcmp(kind, poke_kind) == 0;
}

static u64 memory(u64 seed, int poke) {
    u64 h;

    ps1ram[PS1_RAM_SIZE - 2] ^= (u8)poke;
    h = sum(sum(seed, ps1ram, (size_t)(g_arena_end - ps1ram)), g_scratch, PS1_SCRATCH_SIZE);
    ps1ram[PS1_RAM_SIZE - 2] ^= (u8)poke;
    return h;
}

static u32 part(u8 *p, size_t n, int poke) {
    u32 h;

    p[n - 1] ^= (u8)poke;
    h = fnv(p, n);
    p[n - 1] ^= (u8)poke;
    return h;
}

static void trace_start(void) {
    const char *path = getenv("OPTIONS_TRACE"), *poke = getenv("OPTIONS_POKE");
    static char kind[16];

    if (path == NULL) {
        if (poke != NULL) abort(); /* a control without a trace would show nothing */
        return;
    }
    trace = fopen(path, "w");
    if (trace == NULL) abort();
    if (poke != NULL) {
        if (sscanf(poke, "%15[a-z]:%u", kind, &poke_pass) != 2 || poke_pass == 0) abort();
        if (strcmp(kind, "held") != 0 && strcmp(kind, "ram") != 0 && strcmp(kind, "pads") != 0 && strcmp(kind, "game") != 0 && strcmp(kind, "player") != 0) abort();
        poke_kind = kind;
    }
}

void __real_pc_hook_frame(void);
void __wrap_pc_hook_frame(void) {
    static int started;

    if (!started) {
        started = 1;
        trace_start();
    }
    if (held) { /* the pass with the other byte is over */
        ps1ram[PS1_RAM_SIZE - 1] ^= 1;
        held = 0;
    }
    __real_pc_hook_frame(); /* does not come back at the last top */
    top++;
    if (trace == NULL) return;
    if (poked("held", top)) {
        ps1ram[PS1_RAM_SIZE - 1] ^= 1;
        held = 1;
    }
    fprintf(trace, "%u %016llx %016llx %u %08x %08x\n", top, (unsigned long long)memory(0, poked("ram", top)), (unsigned long long)pads_sum, pads_calls,
            part(Game_work, 0x210, poked("game", top)), part(Player_work, 0x5F4, poked("player", top)));
    if (ferror(trace)) abort();
    pads_calls = 0;
    pads_sum = 0;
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
    if (trace != NULL) {
        pads_calls++;
        pads_sum = memory(pads_sum, poked("pads", top + 1));
    }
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
