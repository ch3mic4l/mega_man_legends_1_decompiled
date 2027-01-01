/* Real GP0 packets, real SDL mappings. Only the original art sampler writes stdout. */
#include "features/glyphs.h"
#include "features/glyph_art.h"
#include "features/options/option_table.h"
#include "features/input/input_sdl.h"
#include "pad_sdl.h"
#include "gpu_soft.h"
#include "features/key_names.h"
#include "mojislot.h"
#include "psyq/libgpu.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

PcPadSource pc_pad_set_source(PcPadSource source) { (void)source; return NULL; }

/* Substitute only the hardware type of the selected pad. */
static SDL_GamepadType model;
static int use_pad;
PcDevice __real_pc_pad_sdl_device(SDL_GamepadType *type);
PcDevice __wrap_pc_pad_sdl_device(SDL_GamepadType *type) {
    PcDevice device = __real_pc_pad_sdl_device(type);
    *type = model;
    return use_pad ? PC_DEVICE_PAD : device;
}

/* What the High resolution renderer is told to draw in the cells' place. */
static GpuVkPicture told[GPU_VK_PICTURES];
static u32 told_n;
static GpuVkPaint told_paint;
void __wrap_vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint);
void __wrap_vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint) {
    assert(count <= GPU_VK_PICTURES);
    memcpy(told, list, count * sizeof(*list));
    told_n = count;
    told_paint = paint;
}

static u16 base[512 * 1024];
static u32 kai[16][512], other[16][512];

static void upload(int tile, const u32 *data) {
    u32 hdr[] = {0xa0000000u, (960 + tile % 2 * 32) | ((256 + tile / 2 * 32) << 16), 32 | (32 << 16)};
    gpu_soft_gp0(hdr, 3);
    gpu_soft_gp0(data, 256);
    gpu_soft_gp0(data + 256, 256);
}

static void load(u32 data[][512]) {
    int i;
    for (i = 0; i < 16; i++) upload(i, data[i]);
}

/* `strips` names beside the eight cells, which are always there and in order, or nothing at all (-1) */
static void sharp(int strips) {
    int i;
    assert((int)told_n == (strips < 0 ? 0 : 8 + strips));
    for (i = 0; i < (int)told_n && i < 8; i++) assert(told[i].u == 12 * i && told[i].v == 48 && told[i].w == 12);
    for (; i < (int)told_n; i++) assert(told[i].v >= 84 && told[i].v <= 168 && told[i].v % 12 == 0 && told[i].w > 2 && told[i].u + told[i].w <= 240);
}

/* the sharp picture told for cell i is the art of this label at any scale, and not that of another */
static void sharp_is(int i, const char *name, GlyphStyle style) {
    static u32 got[12 * 12 * 16], want[12 * 12 * 16];
    Glyph g = {.style = style, .original = i};
    strcpy(g.label, name);
    told_paint((u32)i, 4, got);
    pc_glyph_sharp(&g, NULL, 12, 4, want);
    assert(!memcmp(got, want, sizeof(got)));
    strcpy(g.label, "Q");
    g.style = GLYPH_CAP;
    pc_glyph_sharp(&g, NULL, 12, 4, want);
    assert(memcmp(got, want, sizeof(got)));
}

static void picture(int i, const char *name, GlyphStyle style) {
    Glyph g = {.style = style};
    u16 art[12][3];
    int y;
    strcpy(g.label, name);
    pc_glyph_art(&g, art);
    for (y = 0; y < 12; y++)
        assert(!memcmp(gpu_soft_vram() + (304 + y) * 1024 + 960 + 3 * i, art[y], 6));
}

static void sheet(void) {
    static const char *const rows[][8] = {
        {"B","Y","A","X","LB","LT","RB","RT"},
        {"A","X","B","Y","L","ZL","R","ZR"},
        {"St","Se","Mn","Vw","+","-","L3","R3"},
        {"X","S","Z","A","Q","1","W","2"},
        {"^",">","v","<","Sp","En","M1","W^"},
        {"M2","Wv","KE","LS","RS","Tb","LC","RC"},
        {"Bk","LA","RA","De","Hm","Ed","In","PU"},
        {"PD","CL","M3","M4","M5","M6","M7","M8"},
        {"M9","10","11","12","13","14","15","16"},
        {"17","18","19","20","21","22","23","24"},
        {"25","26","27","28","29","30","31","32"},
        {"F1","F2","F3","F4","F5","F6","F7","F8"},
        {"F9","10","11","12","K0","K1","K2","K3"},
        {"K4","K5","K6","K7","K8","K9","0","3"},
        {"4","5","6","7","8","9","B","C"},
        {"D","E","F","G","H","I","J","K"},
        {"M","N","O","P","T","U","V","Y"},
        {"=","[","]",";","'",",",".","/"},
        {"\\","`","?","-","L","R","+","W"}
    };
    int r, i;
    for (r = 0; r < (int)SDL_arraysize(rows); r++) {
        for (i = 0; i < 8; i++) {
            Glyph g = {.style = r < 2 && i < 4 ? GLYPH_FACE : GLYPH_CAP};
            u16 art[12][3];
            if (r * 8 + i >= 65 && r * 8 + i <= 87) g.style = GLYPH_MOUSE_NUMBER;
            strcpy(g.label, rows[r][i]);
            pc_glyph_art(&g, art);
            assert(fwrite(art, sizeof(art), 1, stdout) == 1);
        }
    }
}

/* What the Skip prompt shows for OK. Cross is Space and the left button here; the last event was the mouse's. */
static void ok_input(void) {
    static const struct { int option; const char *label; } faces[] = {{1, "B"}, {2, "A"}, {3, "A"}};
    SDL_Event event = {.type = SDL_EVENT_KEY_DOWN};
    Glyph g;
    u16 words[12][3];
    int input, i, y;

    assert(pc_glyph_ok(&input, &g) == PC_BIND_MOUSE && input == SDL_BUTTON_LEFT);
    assert(!pc_input_bind_mouse(PC_INPUT_OK_BIT, "right") && pc_glyph_ok(&input, &g) == PC_BIND_MOUSE && input == SDL_BUTTON_RIGHT);
    assert(!pc_input_bind_mouse(PC_INPUT_OK_BIT, "wheel_up") && pc_glyph_ok(&input, &g) == PC_BIND_KEYBOARD && input == SDL_SCANCODE_SPACE);
    assert(!pc_input_bind_mouse(PC_INPUT_OK_BIT, "none") && pc_glyph_ok(&input, &g) == PC_BIND_KEYBOARD && input == SDL_SCANCODE_SPACE);
    assert(!pc_input_bind_mouse(PC_INPUT_OK_BIT, "left"));
    event.key.scancode = SDL_SCANCODE_LSHIFT;
    event.key.down = true;
    pc_pad_sdl_handle_event(&event);
    assert(pc_glyph_ok(&input, &g) == PC_BIND_KEYBOARD && input == SDL_SCANCODE_SPACE);     /* Cross's until OK has its own */
    assert(!pc_pad_sdl_bind(0, PC_INPUT_OK_BIT, "Return") && pc_glyph_ok(&input, &g) == PC_BIND_KEYBOARD && input == SDL_SCANCODE_RETURN);
    use_pad = 1;
    model = SDL_GAMEPAD_TYPE_STANDARD;
    assert(!pc_option_set(PC_OPT_BUTTON_PICTURES, 0));
    assert(pc_glyph_ok(&input, &g) == PC_BIND_GAMEPAD && g.style == GLYPH_ORIGINAL && g.original == 0);      /* Cross is on east here */
    assert(!pc_pad_sdl_bind(1, PC_INPUT_OK_BIT, "a") && pc_glyph_ok(&input, &g) == PC_BIND_GAMEPAD && g.original == 2);
    pc_glyph_pixels(&g, words);
    for (y = 0; y < 12; y++) assert(!memcmp(words[y], base + (304 + y) * 1024 + 966, 6));
    assert(!pc_pad_sdl_bind(1, PC_INPUT_OK_BIT, "b") && pc_glyph_ok(&input, &g) == PC_BIND_GAMEPAD && g.original == 0);
    for (i = 0; i < 3; i++) {
        assert(!pc_option_set(PC_OPT_BUTTON_PICTURES, faces[i].option));
        model = i == 2 ? SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO : SDL_GAMEPAD_TYPE_STANDARD;
        pc_glyph_refresh();                             /* the page has other pictures now; the prompt's does not come from there */
        assert(pc_glyph_ok(&input, &g) == PC_BIND_GAMEPAD && g.style == GLYPH_FACE && strcmp(g.label, faces[i].label) == 0);
    }
    g = (Glyph){.style = GLYPH_ORIGINAL, .original = 2};
    pc_glyph_pixels(&g, words);
    for (y = 0; y < 12; y++) assert(!memcmp(words[y], base + (304 + y) * 1024 + 966, 6));
    use_pad = 0;
}

u8 Moji_glyph_advances[132], Moji_window_colours[6], Moji_window_gradients[16];
u16 Moji_colour_cluts[16];
static void (*draw)(void *, void *);
void pc_hooks_set_key_name(void (*fn)(void *, void *)) { draw = fn; }


static void cross_name(const char *expected, int initial) {
    MojiSlot box = {.x = 10, .wcells = 20};
    SPRT cross = {.x0 = 20, .u0 = 24, .v0 = 48, .w = 12, .h = 12};
    SPRT next = {.x0 = 32, .u0 = 0, .v0 = 12, .w = 12, .h = 12};
    draw(&box, &cross);
    draw(&box, &next);
    draw(&box, NULL);
    if (!expected) {
        assert(!pc_key_names() && cross.u0 == 24 && cross.v0 == 48 && cross.w == 12 && next.x0 == 32);
        return;
    }
    fprintf(stderr, "checking %s with button advance %d\n", expected, Moji_glyph_advances[86]);
    assert(pc_key_names() && !strcmp(pc_key_names()[2].name, expected));
    assert(cross.v0 >= 84 && cross.h == 12 && cross.x0 == 20 && cross.x0 + cross.w == next.x0);
    assert(next.x0 + next.w <= 250);
    /* Independently sample the leading capital from the untouched KAIFONT page. */
    int seen = 0;
    for (int y = 0; y < 12; y++) {
        for (int x = 0; x < Moji_glyph_advances[initial]; x++) {
            int u = initial % 21 * 12 + x, v = initial / 21 * 12 + y;
            int ink = base[(256 + v) * 1024 + 960 + u / 4] >> (u % 4 * 4) & 15;
            u = cross.u0 + 1 + x;
            int actual = gpu_soft_vram()[(256 + cross.v0 + y) * 1024 + 960 + u / 4] >> (u % 4 * 4) & 15;
            assert(ink == actual);
            seen |= ink;
        }
    }
    assert(seen);
}

#include "../tools/pc/key_names_probe.c"

int main(void) {
    static const char *const ybax[] = {"B","Y","A","X","LB","LT","RB","RT"};
    static const char *const xaby[] = {"A","X","B","Y","L","ZL","R","ZR"};
    static const char *const keys[] = {"X","S","Z","A","Q","1","W","2"};
    SDL_Event event = {0};
    const u16 *ram = gpu_soft_vram();
    u32 hash, font_hash;
    int i, y, changed = 0;
    u32 patch[] = {0xa0000000u, 960 | (304 << 16), 1 | (1 << 16), 1234};
    u32 fill[] = {0x02000000, 992 | (480 << 16), 16 | (1 << 16)};

    assert(fread(kai, sizeof(kai), 1, stdin) == 1);
    assert(fread(other, sizeof(other), 1, stdin) == 1);
    assert(fread(Moji_glyph_advances, 132, 1, stdin) == 1);
    assert(fread(Moji_colour_cluts, 32, 1, stdin) == 1);
    assert(fread(Moji_window_colours, 6, 1, stdin) == 1);
    assert(fread(Moji_window_gradients, 16, 1, stdin) == 1);
    gpu_soft_reset();
    load(other);
    font_hash = gpu_soft_vram_hash();
    load(kai);
    hash = gpu_soft_vram_hash();
    memcpy(base, ram, sizeof(base));
    assert(!pc_glyph_layout());
    assert(!pc_glyph_option("off"));
    gpu_soft_reset();
    load(kai);
    assert(gpu_soft_vram_hash() == hash);
    assert(!pc_glyph_option("YBAX"));
    assert(!memcmp(ram, base, sizeof(base))); /* no input */
    sharp(0);
    sharp_is(2, "", GLYPH_ORIGINAL);
    use_pad = 1;
    pc_glyph_refresh();
    picture(0, "B", GLYPH_FACE);
    sharp(0);
    sharp_is(0, "B", GLYPH_FACE);
    assert(!pc_glyph_option("off"));
    sharp(-1);
    pc_glyph_refresh();
    assert(!memcmp(ram, base, sizeof(base)));
    assert(!pc_option_set(PC_OPT_BUTTON_PICTURES, 1));
    pc_option_start();
    pc_glyph_install(1);
    assert(pc_glyph_layout() == GLYPH_OFF);
    assert(!memcmp(ram, base, sizeof(base)));
    assert(!pc_option_set(PC_OPT_BUTTON_PICTURES, 0));
    pc_glyph_install(0);
    assert(pc_glyph_layout() == GLYPH_SHAPES);
    assert(gpu_soft_vram_hash() == hash);
    for (int from = 0; from < 4; from++) {
        for (int to = 0; to < 4; to++) {
            assert(!pc_option_set(PC_OPT_BUTTON_PICTURES, from));
            assert(!pc_option_set(PC_OPT_BUTTON_PICTURES, to));
            if (to == 0 || to == 3) {
                assert(!memcmp(ram, base, sizeof(base))); /* unknown pad */
            } else {
                for (i = 0; i < 8; i++)
                    picture(i, to == 1 ? ybax[i] : xaby[i], i < 4 ? GLYPH_FACE : GLYPH_CAP);
            }
        }
    }
    assert(!pc_glyph_option("YBAX"));
    for (i = 0; i < 15; i++) upload(i, kai[i]);
    sharp(-1);
    assert(!memcmp(ram, base, sizeof(base)));
    upload(15, kai[15]);
    sharp(0);
    sharp_is(4, "LB", GLYPH_CAP);
    for (i = 0; i < 512 * 1024; i++) {
        if (ram[i] == base[i]) continue;
        assert(i / 1024 >= 304 && i / 1024 < 316 && i % 1024 >= 960 && i % 1024 < 984);
        changed |= 1 << ((i % 1024 - 960) / 3);
    }
    assert(changed == 255);
    for (i = 0; i < 8; i++) picture(i, ybax[i], i < 4 ? GLYPH_FACE : GLYPH_CAP);
    assert(!pc_glyph_option("XABY"));
    for (i = 0; i < 8; i++) picture(i, xaby[i], i < 4 ? GLYPH_FACE : GLYPH_CAP);
    assert(!pc_glyph_option("△○×□"));
    assert(!memcmp(ram, base, sizeof(base)));
    assert(!pc_pad_sdl_bind(1, PC_PAD_CROSS, "east"));
    pc_glyph_refresh();
    for (y = 304; y < 316; y++)
        assert(!memcmp(ram + y * 1024 + 966, base + y * 1024 + 960, 6));
    assert(!pc_glyph_option("auto"));
    for (y = 304; y < 316; y++)
        assert(!memcmp(ram + y * 1024 + 966, base + y * 1024 + 960, 6));
    model = SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO;
    pc_glyph_refresh();
    picture(2, "A", GLYPH_FACE);
    model = SDL_GAMEPAD_TYPE_PS5;
    pc_glyph_refresh();
    for (y = 304; y < 316; y++)
        assert(!memcmp(ram + y * 1024 + 966, base + y * 1024 + 960, 6));
    model = SDL_GAMEPAD_TYPE_XBOXONE;
    pc_glyph_refresh();
    picture(2, "B", GLYPH_FACE);
    load(other);
    pc_glyph_refresh();
    assert(gpu_soft_vram_hash() == font_hash);
    load(kai);
    picture(2, "B", GLYPH_FACE);
    sharp(0);
    gpu_soft_gp0(patch, 4);
    sharp(-1);
    pc_glyph_refresh();
    assert(ram[304 * 1024 + 960] == 1234);
    assert(!memcmp(ram + 304 * 1024 + 961, base + 304 * 1024 + 961, 23 * 2));
    load(other);
    pc_glyph_refresh();
    assert(gpu_soft_vram_hash() == font_hash);
    load(kai);
    picture(2, "B", GLYPH_FACE);
    gpu_soft_gp0(fill, 3);
    sharp(-1);
    pc_glyph_refresh();
    for (y = 304; y < 316; y++)
        assert(!memcmp(ram + y * 1024 + 960, base + y * 1024 + 960, 48));
    kai[14][0] ^= 1;
    load(kai);
    assert(!memcmp(ram + 304 * 1024 + 960, base + 304 * 1024 + 960, 48));
    kai[14][0] ^= 1;
    load(kai);
    pc_key_names_install();
    event.type = SDL_EVENT_KEY_DOWN;
    use_pad = 0;
    event.key.scancode = SDL_SCANCODE_Z;
    event.key.down = true;
    pc_pad_sdl_handle_event(&event);
    pc_glyph_refresh();
    for (i = 0; i < 8; i++) picture(i, keys[i], GLYPH_CAP);
    sharp(24);
    sharp_is(2, "Z", GLYPH_CAP);
    cross_name("Z", 47);
    defaults(&event);
    assert(!pc_pad_sdl_bind(0, PC_PAD_CROSS, "Space"));
    pc_glyph_refresh();
    picture(2, "Sp", GLYPH_CAP);
    cross_name("Space", 39);
    assert(!pc_input_bind_mouse(PC_PAD_CROSS, "left"));
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.down = true;
    pc_pad_sdl_handle_event(&event);
    pc_glyph_refresh();
    picture(2, "M1", GLYPH_CAP);
    for (i = 0; i < 4; i++) {
        assert(!pc_option_set(PC_OPT_BUTTON_PICTURES, i));
        picture(2, "M1", GLYPH_CAP);
        use_pad = 1;
        pc_glyph_refresh();
        cross_name(NULL, 0);
        sharp(0);
        if (i) picture(2, i == 2 ? "A" : "B", GLYPH_FACE);
        else assert(!memcmp(ram + 304 * 1024 + 966, base + 304 * 1024 + 960, 6));
        use_pad = 0;
        pc_glyph_refresh();
    }
    cross_name("Left click", 32);
    ok_input();
    all_bindings();
    assert(!pc_glyph_option("off"));
    sharp(-1);
    assert(!memcmp(ram, base, sizeof(base)));
    fprintf(stderr, "glyphs: off=%08x restored=%08x changed=%02x\n", hash, gpu_soft_vram_hash(), changed);
    sheet();
    return 0;
}
