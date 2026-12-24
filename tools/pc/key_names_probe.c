/* Included by pc_glyphs.c. Rows come from the US script decoder, sprites from the installed hook. */
#include <stdlib.h>

static struct {
    MojiSlot box;
    int n;
    SPRT original[255];
} rows[39];
static int nrows;

static void read_rows(void) {
    int sites = 0;
    u8 header[4];
    while (fread(header, 1, 4, stdin) == 4) {
        assert(nrows < 39);
        rows[nrows].box.x = header[0] | header[1] << 8;
        rows[nrows].box.wcells = header[2];
        rows[nrows].n = header[3];
        for (int i = 0; i < header[3]; i++) {
            u8 data[3];
            assert(fread(data, 1, 3, stdin) == 3);
            int c = data[2];
            if (c >= 84 && c < 92) sites++;
            rows[nrows].original[i] = (SPRT){.x0 = data[0] | data[1] << 8, .u0 = c % 21 * 12,
                                             .v0 = c / 21 * 12, .w = 12, .h = 12};
        }
        nrows++;
    }
    assert(sites == 39 && feof(stdin));
}

static void check_rows(const char *binding, FILE *sheet) {
    const u16 *ram = gpu_soft_vram();
    pc_glyph_refresh();
    assert(pc_key_names());
    for (int r = 0; r < nrows; r++) {
        MojiSlot *box = &rows[r].box;
        SPRT sprites[255];
        int end = box->x + box->wcells * 12;
        memcpy(sprites, rows[r].original, sizeof(sprites));
        for (int i = 0; i < rows[r].n; i++) draw(box, sprites + i);
        draw(box, NULL);
        for (int phase = sheet ? 0 : 1; phase <= 1; phase++) {
            u8 pixels[12][320] = {{0}};
            for (int i = 0; i < rows[r].n; i++) {
                SPRT *old = rows[r].original + i, *s = phase ? sprites + i : old;
                int button = old->v0 == 48 && old->u0 < 96;
                int ink = 0;
                if (button && phase) {
                    if (s->v0 != 84 + old->u0 || s->x0 < box->x || s->x0 + s->w > end ||
                        (i + 1 < rows[r].n && s->x0 + s->w > sprites[i + 1].x0)) {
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
    }
    if (sheet) assert(!fclose(sheet));
    pc_input_scheme(0);
    pc_pad_sdl_handle_event(key);
    pc_glyph_refresh();
}

static void all_bindings(void) {
    static const u32 bits[] = {PC_PAD_CIRCLE, PC_PAD_TRIANGLE, PC_PAD_CROSS, PC_PAD_SQUARE,
                               PC_PAD_L1, PC_PAD_L2, PC_PAD_R1, PC_PAD_R2};
    static const char *const mouse[] = {"left","middle","right","x1","x2","wheel_up","wheel_down"};
    SDL_Event event = {.type = SDL_EVENT_KEY_DOWN};
    event.key.scancode = SDL_SCANCODE_Z;
    event.key.down = true;
    pc_pad_sdl_handle_event(&event);
    int tested = 0;
    for (int k = 1; k < SDL_SCANCODE_COUNT; k++) {
        const char *name = SDL_GetScancodeName((SDL_Scancode)k);
        if (!*name || k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F11) continue;
        for (int i = 0; i < 8; i++) assert(!pc_pad_sdl_bind(0, bits[i], name));
        check_rows(name, NULL);
        tested++;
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
        check_rows(name, NULL);
    }
    fprintf(stderr, "key names: %d keyboard, 34 mouse, %d rows, 39 sites\n", tested, nrows);
    assert(tested > 150);
}
