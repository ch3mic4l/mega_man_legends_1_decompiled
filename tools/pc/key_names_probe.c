/* Included by pc_glyphs.c. Rows come from the US script decoder, sprites from the installed hook. */
#include <stdlib.h>
#include "features/options/options_menu.h"

int pc_render_scale_option(void) { return 1; }

/* The heading's inner edges and title come from the game's own Options screen. */
static void headings(void) {
    static PcOverlayFont font;
    static PcOverlay list;
    const PcOptionsLayout layout = {{28, 32, 264, 12, 5}, {28, 62, 264, 108, 5}, {28, 188, 264, 24, 5}};
    const PcOptionsIcons icons = {.keys = pc_key_names()};
    PcOverlayRect title = {0};
    pc_overlay_font_read(&font, &(PcOverlayGameFont){gpu_soft_vram(), Moji_glyph_advances, Moji_colour_cluts,
                                                    Moji_window_colours, Moji_window_gradients});
    assert(font.from_game);
    pc_options_menu_open();
    /* Visit pages 1, 2, 3, then 0 so the drawn "Options" item on page 1 gives its rect for every page. */
    pc_options_menu_pass(PC_PAD_R2, PC_PAD_R2);
    for (int page = 0; page < 4; page++) {
        int taken[50][320] = {{0}}, texts = 0, left = 0, right = 0, titles = 0;
        pc_overlay_clear(&list, &font);
        pc_options_menu_draw(&list, &layout, &icons);
        if (!page) {
            for (int i = 0; i < list.count; i++) {
                const PcOverlayItem *it = list.item + i;
                if (it->look.kind == PC_OVERLAY_TEXT && !strcmp(it->look.text, "Options")) {
                    pc_overlay_item_rect(it, &(PcOverlayRect){0, 0, 320, 240}, &title);
                    break;
                }
            }
            assert(title.w > 0 && title.h == 12 && title.x == 132 && title.y == 32 && title.x + title.w <= 292);
        }
        for (int i = 0; i < list.count; i++) {
            const PcOverlayItem *it = list.item + i;
            if (it->look.kind != PC_OVERLAY_TEXT) continue;
            PcOverlayRect rect;
            pc_overlay_item_rect(it, &(PcOverlayRect){0, 0, 320, 240}, &rect);
            if (rect.y >= 50) continue;
            if (!strcmp(it->look.text, "Options")) {
                assert(rect.x == title.x && rect.y == title.y && rect.w == title.w && rect.h == title.h);
                titles++;
                continue;
            }
            assert(rect.y >= 0 && rect.y + rect.h <= 50 && rect.x >= 28 && rect.w > 0 && rect.x + rect.w <= 292);
            for (int y = rect.y; y < rect.y + rect.h; y++)
                for (int x = rect.x; x < rect.x + rect.w; x++) {
                    assert(y < title.y || y >= title.y + title.h || x < title.x || x >= title.x + title.w);
                    assert(!taken[y][x]);
                    taken[y][x] = 1;
                }
            const Glyph *key = icons.keys + (rect.x == 28 ? 5 : 7);
            if (!strcmp(it->look.text, key->name) || !strcmp(it->look.text, key->compact)) {
                left += rect.x == 28;
                right += rect.x + rect.w == 292;
            }
            texts++;
        }
        assert(titles == (page < 3 ? 1 : 0) && texts == 4 && left && right);
        pc_options_menu_pass(PC_PAD_R2, PC_PAD_R2);
    }
}

static struct {
    MojiSlot box;
    int n;
    u8 script[256], offset[255];
    SPRT original[255];
} rows[39];
static int nrows;

static void read_rows(void) {
    int sites = 0;
    u8 header[4];
    size_t length;
    while ((length = fread(header, 1, 4, stdin)) == 4) {
        assert(nrows < 39);
        rows[nrows].box.x = header[0] | header[1] << 8;
        rows[nrows].box.wcells = header[2];
        rows[nrows].n = header[3];
        int size = fgetc(stdin);
        assert(size > 0 && size < 255);
        assert(fread(rows[nrows].script, 1, size, stdin) == (size_t)size);
        rows[nrows].script[size] = 0x84;
        for (int i = 0; i < header[3]; i++) {
            u8 data[3];
            assert(fread(data, 1, 3, stdin) == 3);
            assert(data[2] < size && (!i || data[2] > rows[nrows].offset[i-1]));
            rows[nrows].offset[i] = data[2];
            int c = rows[nrows].script[data[2]];
            assert(c < 132);
            if (c >= 84 && c < 92) sites++;
            rows[nrows].original[i] = (SPRT){.x0 = data[0] | data[1] << 8, .u0 = c % 21 * 12,
                                             .v0 = c / 21 * 12, .w = 12, .h = 12};
        }
        nrows++;
    }
    assert(!length && nrows == 35 && sites == 39 && feof(stdin));
}

static u8 script[256];

void *ps1_to_host(u32 addr) {
    assert(addr && addr <= sizeof(script));
    return script + addr - 1;
}

/* The draw cursor still points to this character when Moji_run_windows
 * invokes the hook. Pass identical state through the disabled twin. */
static void prefix(int r, int n, SPRT *out, u32 seed) {
    MojiSlot box = rows[r].box;
    box.speed = seed & 255;
    box.cnt = seed >> 8;
    box.flags = seed;
    box.pad.w = seed ^ 0x7192u;
    box.w6C = rows[r].offset[n-1] + 2;
    memcpy(script, rows[r].script, sizeof(script));
    memcpy(out, rows[r].original, n * sizeof(*out));
    for (int i = 0; i <= n; i++) {
        box.draw = i == n ? box.w6C : 1 + rows[r].offset[i];
        if (i < n) box.cx = out[i].x0 + Moji_glyph_advances[script[box.draw-1]];
        MojiSlot twin = box;
        draw(&box, i == n ? NULL : out + i);
        if (memcmp(&box, &twin, sizeof(box))) {
            fprintf(stderr, "row %d prefix %d pass %d seed %u changed window state\n", r, n, i, seed);
            abort();
        }
    }
    assert(!memcmp(script, rows[r].script, sizeof(script)));
}

/* Every face pixel must survive column collisions in narrow text. */
static void stems(const u16 *ram) {
    int collisions = 0;
    for (int c = 0; c < 132; c++) {
        if (c % 21 == 20 || (c >= 84 && c < 92)) continue;
        for (int y = 0; y < 12; y++)
            for (int x = 0; x < 12; x++) {
                int u = c % 21 * 12 + x, v = c / 21 * 12 + y;
                int src = base[(256 + v) * 1024 + 960 + u / 4] >> (u % 4 * 4) & 3;
                if (src != 1) continue;
                if (!(x % 3)) collisions++;
                u = c % 30 * 8 + x * 2 / 3;
                v = 180 + c / 30 * 12 + y;
                assert((ram[(256 + v) * 1024 + 960 + u / 4] >> (u % 4 * 4) & 15) == 1);
            }
    }
    assert(collisions);
}

static void check_rows(const char *binding, FILE *sheet) {
    const u16 *ram = gpu_soft_vram();
    pc_glyph_refresh();
    assert(pc_key_names());
    headings();
    stems(ram);
    for (int r = 0; r < nrows; r++) {
        MojiSlot *box = &rows[r].box;
        SPRT sprites[255];
        int end = box->x + box->wcells * 12;
        static u32 seed = 0x47504f;
        int total = rows[r].n;
        SPRT part[255];
        prefix(r, total, sprites, 0);
        unsigned offset = seed % total;
        for (int k = 0; k < total; k++) {
            int n = 1 + ((offset + k) % total);
            seed = seed * 1664525u + 1013904223u;
            prefix(r, n, part, seed);
            for (int i = 0; i < n; i++) {
                if (memcmp(&part[i], &sprites[i], sizeof(SPRT))) {
                    fprintf(stderr, "%s row %d prefix %d/%d changed sprite %d seed %u\n", binding, r, n, total, i, seed);
                    abort();
                }
            }
        }
        for (int phase = sheet ? 0 : 2; phase <= 2; phase++) {
            int visible = phase == 1 ? (total + 1) / 2 : total;
            if (phase == 1) prefix(r, visible, part, 1);
            u8 pixels[12][320] = {{0}};
            u8 names[12][320] = {{0}};
            for (int i = 0; i < visible; i++) {
                SPRT *old = rows[r].original + i, *s = phase == 1 ? part + i : phase ? sprites + i : old;
                int button = old->v0 == 48 && old->u0 < 96;
                int ink = 0;
                if (button && phase) {
                    if (s->v0 != 84 + old->u0 || s->x0 < box->x + (r == 0 ? 60 : 0) || s->x0 + s->w > end ||
                        (i + 1 < visible && s->x0 + s->w > s[1].x0)) {
                        fprintf(stderr, "%s row %d name %d..%d outside %d..%d or overlaps next sprite\n",
                                binding, r, s->x0, s->x0 + s->w, box->x, end);
                        abort();
                    }
                }
                for (int y = 0; y < 12; y++) {
                    for (int x = 0; x < s->w; x++) {
                        int u = s->u0 + x, dx = s->x0 + x;
                        int shade = ram[(256 + s->v0 + y) * 1024 + 960 + u / 4] >> (u % 4 * 4) & 15;
                        if (!shade) continue;
                        if (dx < box->x || dx >= end || dx >= 320) {
                            fprintf(stderr, "%s row %d glyph %d pixel %d outside %d..%d\n", binding, r, i, dx, box->x, end);
                            abort();
                        }
                        if (phase && ((button && pixels[y][dx]) || names[y][dx])) {
                            fprintf(stderr, "%s row %d overlaps key at %d,%d\n", binding, r, dx, y);
                            abort();
                        }
                        names[y][dx] = button;
                        pixels[y][dx] = shade;
                        ink++;
                    }
                }
                if (button) assert(ink);
            }
            if (sheet) assert(fwrite(pixels, sizeof(pixels), 1, sheet) == 1);
        }
    }
}

static void defaults(SDL_Event *key) {
    const char *path = getenv("KEY_ROWS");
    FILE *sheet = path ? fopen(path, "wb") : NULL;
    assert(!path || sheet);
    read_rows();
    for (int modern = 0; modern <= 1; modern++) {
        pc_input_scheme(modern);
        pc_pad_sdl_handle_event(key);
        check_rows("keyboard", sheet);
        SDL_Event click = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN};
        click.button.button = SDL_BUTTON_RIGHT;
        click.button.down = true;
        pc_pad_sdl_handle_event(&click);
        check_rows("mouse", sheet);
        if (modern) {
            const Glyph *names = pc_key_names(), *pages = pc_glyph_page_keys(names);
            assert(!strcmp(names[5].name, "Right click") && !strcmp(names[7].name, "Right click"));
            assert(!strcmp(pages[5].name, "Q") && !strcmp(pages[7].name, "2"));
        }
    }
    if (sheet) assert(!fclose(sheet));
    pc_input_scheme(0);
    pc_pad_sdl_handle_event(key);
    pc_glyph_refresh();
}

/* Compare unscaled source cells with all three strips, including the
 * blank margins. An unavailable long form leaves its entire strip empty. */
static void legend(int index, FILE *sheet) {
    static char seen[278][32];
    static PcOverlayFont font;
    const Glyph *g = pc_key_names() + 2;
    const u16 *ram = gpu_soft_vram();
    const char *forms[] = {g->name, g->compact, g->tight};
    const int start[] = {0, 116, 192, 240};
    assert(index < 278 && *g->tight);
    for (int i = 0; i < index; i++) assert(strcmp(seen[i], g->tight));
    strcpy(seen[index], g->tight);
    pc_overlay_font_read(&font, &(PcOverlayGameFont){ram, Moji_glyph_advances, Moji_colour_cluts,
                                                    Moji_window_colours, Moji_window_gradients});
    for (int m = 0; m < 3; m++) {
        int room = start[m+1] - start[m], last = 0, pen = 1;
        u8 ref[12][400] = {{0}};
        for (const char *p = forms[m]; *p; p++) {
            int c = *p - ' ';
            assert(c >= 0 && c < 95);
            for (int y = 0; y < 12; y++)
                for (int x = 0; x < 12; x++) {
                    int ink = font.cell[c][y][x];
                    if (!ink) continue;
                    if (pen + x > last) last = pen + x;
                    u8 *pixel = &ref[y][pen+x];
                    if (!*pixel || *pixel > ink) *pixel = ink;
                }
            pen += font.advance[c];
        }
        if (m == 2 && last > room - 2) {
            fprintf(stderr, "%s tight %s width %d exceeds %d pixels\n", g->name, g->tight, last, room-2);
            abort();
        }
        assert(last);
        for (int y = 0; y < 12; y++) {
            for (int x = 0; x < room; x++) {
                int u = start[m] + x;
                int actual = ram[(256+84+24+y)*1024 + 960 + u/4] >> (u%4*4) & 15;
                assert(actual == (last <= room-2 ? ref[y][x] : 0));
                if (sheet && m == 2) assert(fputc(actual, sheet) != EOF);
            }
        }
    }
    if (sheet) fprintf(stderr, "legend %d %s -> %s\n", index+1, g->name, g->tight);
}

static void all_bindings(void) {
    static const u32 bits[] = {PC_PAD_CIRCLE, PC_PAD_TRIANGLE, PC_PAD_CROSS, PC_PAD_SQUARE,
                               PC_PAD_L1, PC_PAD_L2, PC_PAD_R1, PC_PAD_R2};
    static const char *const mouse[] = {"left","middle","right","x1","x2","wheel_up","wheel_down"};
    SDL_Event event = {.type = SDL_EVENT_KEY_DOWN};
    event.key.scancode = SDL_SCANCODE_Z;
    event.key.down = true;
    pc_pad_sdl_handle_event(&event);
    const char *path = getenv("KEY_LEGENDS");
    FILE *sheet = path ? fopen(path, "wb") : NULL;
    assert(!path || sheet);
    int tested = 0;
    /* SDL names both Return keys "Return". Make the second addressable
     * through the real string binder instead of testing the first twice. */
    assert(SDL_SetScancodeName(SDL_SCANCODE_RETURN2, "Return2"));
    for (int k = 1; k < SDL_SCANCODE_COUNT; k++) {
        const char *name = SDL_GetScancodeName((SDL_Scancode)k);
        if (!*name || k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F11) continue;
        for (int i = 0; i < 8; i++) assert(!pc_pad_sdl_bind(0, bits[i], name));
        pc_glyph_refresh();
        assert(pc_pad_sdl_source(0, PC_PAD_CROSS) == k);
        legend(tested++, sheet);
        check_rows(name, NULL);
    }
    /* Mixed shoulder keys whose page number sits on the first free pixel after "Options". */
    static const char *const pairs[][2] = {{"Tab", "Right Ctrl"}, {"AltErase", "PageDown"}};
    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++) {
        assert(!pc_pad_sdl_bind(0, PC_PAD_L2, pairs[i][0]));
        assert(!pc_pad_sdl_bind(0, PC_PAD_R2, pairs[i][1]));
        pc_glyph_refresh();
        headings();
    }
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.down = true;
    pc_pad_sdl_handle_event(&event);
    for (int i = 0; i < 34; i++) {
        char number[16];
        snprintf(number, sizeof(number), "button%d", i - 1);
        const char *name = i < 7 ? mouse[i] : number;
        for (int j = 0; j < 8; j++) assert(!pc_input_bind_mouse(bits[j], name));
        pc_glyph_refresh();
        legend(tested + i, sheet);
        check_rows(name, NULL);
    }
    if (sheet) assert(!fclose(sheet));
    fprintf(stderr, "key names: %d keyboard, 34 mouse, %d rows, 39 sites\n", tested, nrows);
    assert(tested == 244);  /* pinned SDL3, named scancodes except Escape and F11 */
}
