/* N10: the game's own Backdrop_draw_layers under a turning camera, through the ordering table, the kept list and the private picture.
 *
 * What an in-between picture must be is not taken from backdrop.c. This file follows each layer's place without ever wrapping it (from
 * the camera angles and the layer's step, by the formula of the game's asm: src/pc/functest/Backdrop_draw_layers.c), takes the point on
 * the way, and lets the game draw a layer that stands still there. That picture and the private one must be the same in every pixel. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "pc_hooks.h"
#include "gamedb.h"
#include "psyq/libgpu.h"
#include "gpu_select.h"
#include "gpu_vk.h"
#include "vk_backend.h"
#include "../src/pc/features/interp/between.h"
#include "../src/pc/features/interp/backdrop.h"

void Backdrop_draw_layers(void);
void Backdrop_load_layers(u32 *tables);
extern s8 D_800C356C[];
extern u8 D_800BBA90[];
extern u32 D_80098934[];
extern s32 Backdrop_frame_count[], Backdrop_parallax_drift[], Camera_position_block[], Camera_position_snapshot[], Camera_follow_position_y[];
extern s32 Frame_skip_scene_draw[];

#define LISTS 0x00150000u       /* free RAM: the layer lists, the display buffer and two primitive banks */
#define BUFFER 0x00158000u
#define PRIMS 0x00160000u
#define LAYERS 5
#define PASSES 24
#define AT(off) (ps1ram + (off))
#define ADDRESS(off) PS1_A(AT(off))

typedef struct {
    int drifts, cols, rows, step_x, start_x, start_y, slot, see_through, page;
} Kind;

/* two layers that follow the camera (the second is lower than the screen is high, so both ends of it show), one that drifts, one that
 * stands still, and one of the largest size the game has. The first lies behind all others, which have clear and see-through texels:
 * every layer shows */
static const Kind kinds[LAYERS] = {
    {0, 16, 8, 0, 100, 40, 3, 0, 8}, {0, 12, 6, 0, -900, 7, 2, 1, 24}, {1, 11, 9, 1200, 5, 250, 2, 1, 24}, {0, 10, 8, 0, 0, 0, 0, 0, 24},
    {0, 80, 64, 0, 1000, 120, 1, 1, 24}
};

typedef struct {
    int yaw, pitch;             /* never wrapped */
    unsigned shown;             /* layers drawn */
    int cut, table;             /* a camera placed outright; which tiles layer 0 has */
    int slide, still;           /* what a script adds to layer 2's height before it is drawn (16.16); layer 3's place, as the title's */
} Pose;
static Pose pose[PASSES];
static int64_t scroll[PASSES][LAYERS][2];       /* never wrapped, 16.16 */
static int drift_y = -700;
static double t;
static const char *scenario;
#define CASE(s) (!strcmp(scenario, s))

static void put16(u32 *at, int v) {
    u16 half = (u16)v;
    memcpy(AT(*at), &half, 2);
    *at += 2;
}

/* one layer's halfword list as the stages have it, then its tiles */
static u32 list_of(int n, int table) {
    const Kind *k = &kinds[n];
    u32 start = LISTS + 0x100 + (u32)(n + (n ? 1 : table)) * 0x800, at = start;      /* the largest is the last */
    const int head[] = {3 | k->drifts << 8, k->cols, k->rows, 0x500 | k->page | 2 << 7, 0, k->step_x, k->start_x, k->start_y,
                        0x8080, 0x80 | k->slot << 8, k->see_through | 1 << 8, 0, 0, 0, 0, 0};
    for (unsigned i = 0; i < sizeof head / sizeof *head; ++i) put16(&at, head[i]);
    for (int i = 0; i < k->cols * k->rows; ++i) {
        u32 tile = (u32)(i % k->cols * 5 + i / k->cols * 11 + n * 3 + table * 7) % 64;
        u32 word = tile % 8 * 32 | tile / 8 * 32 << 8;
        memcpy(AT(at), &word, 4);
        at += 4;
    }
    return ADDRESS(start);
}

static void load(int table) {
    u32 lists[11] = {0};
    for (int n = 0; n < LAYERS; ++n) lists[n] = list_of(n, table);
    memcpy(AT(LISTS), lists, sizeof lists);
    D_800C356C[0] = 0;
    Backdrop_load_layers((u32 *)AT(LISTS));
    memcpy(D_800BBA90 + 2 * 0x38 + 0x22, &(s16){(s16)drift_y}, 2);
}

/* two pages of 64 tiles, no two texels of a tile alike; the second page has clear and see-through ones */
static void textures(void) {
    static u32 data[3 + 256 * 256 / 2];
    for (int page = 0; page < 2; ++page) {
        u16 *p = (u16 *)(data + 3);
        data[0] = 0xA0000000u;
        data[1] = 512u | (u32)page * 256u << 16;
        data[2] = 256u | 256u << 16;
        for (int y = 0; y < 256; ++y)
            for (int x = 0; x < 256; ++x) {
                int tile = y / 32 * 8 + x / 32;
                u16 c = (u16)((tile * 7 + tile / 32) % 32 | (x % 32) << 5 | (y % 32) << 10);
                if (page && (x / 4 + y / 4) % 3 == 0) c = 0;
                else c |= (u16)((page && (x + y) % 2) << 15 | (c == 0));
                *p++ = c;
            }
        gpu_select_gp0(data, 3 + 256 * 256 / 2);
    }
}

static void build(int i) {
    static const u32 view[8] = {4096, 0, 4096, 0, 4096, 0, 0, 0};
    u32 bank = i & 1, cursor = ADDRESS(PRIMS + bank * 0x10000);
    GameDB *db = (GameDB *)AT(BUFFER + bank * 0x200);

    g_scratch[0] = (u8)bank;
    memcpy(g_scratch + 8, view, sizeof view);
    memcpy(g_scratch + 0x70, &cursor, 4);
    ClearOTagR(db->ot, 8);
    D_80098934[0] = PS1_A(db);
    ((s16 *)Camera_position_block)[0x20 / 2] = (s16)(pose[i].pitch & 0xFFF);
    ((s16 *)Camera_position_block)[0x22 / 2] = (s16)(pose[i].yaw & 0xFFF);
    pc_hook_interp_camera();
    if (i && pose[i].table != pose[i - 1].table) {
        u32 tiles = list_of(0, pose[i].table) + 32;
        memcpy(D_800BBA90 + 0x34, &tiles, 4);
    }
    for (int n = 0; n < LAYERS; ++n) {
        u8 *flags = D_800BBA90 + n * 0x38;
        *flags = (u8)((*flags & ~3) | (n != 3) | (pose[i].shown >> n & 1) << 1);
        const Kind *k = &kinds[n];
        if (n == 3) {
            memcpy(flags + 0xC, &(s16){(s16)pose[i].still}, 2);
            scroll[i][n][0] = (int64_t)pose[i].still * 65536;
        } else if (k->drifts) {
            scroll[i][n][0] = (i ? scroll[i - 1][n][0] : (int64_t)k->start_x << 16) + k->step_x * 256;
            scroll[i][n][1] = (i ? scroll[i - 1][n][1] : (int64_t)k->start_y << 16) + drift_y * 256 + pose[i].slide;
            s32 height;         /* the word at +8 */
            memcpy(&height, flags + 8, 4);
            height += pose[i].slide;
            memcpy(flags + 8, &height, 4);
        } else {
            int up = pose[i].pitch * 0xF0 / 13 - Camera_follow_position_y[0];
            scroll[i][n][0] = (int64_t)(pose[i].yaw + k->start_x) * 8 * 32 * k->cols * 2;
            scroll[i][n][1] = ((int64_t)k->start_y << 16) - (int64_t)up * 2048;
        }
    }
    Backdrop_draw_layers();
}

static void flip(int cut) {
    PcInterpPass pass = {.full_clear = true, .vblanks = 2, .camera_reset = cut};
    pc_between_frame(pass);
    pc_hook_key_frame(0);
    gpu_select_gp1(0x05000000u);
}

static void draw(int i) {
    const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe403bd3f, 0xe5000000, 0xe6000000}, clear[] = {0x02400000, 0, 0x00f00140};
    /* pixels sent between the sky and a square over them: both must keep their place in the order */
    const u32 patch[] = {0xA0000000u, 100 | 90 << 16, 8 | 1 << 16, 0x001f001f, 0x001f001f, 0x001f001f, 0x001f001f}, square[] = {0x6000ff00, 104 | 88 << 16, 8 | 8 << 16};
    gpu_select_gp0(env, 6);
    gpu_select_gp0(clear, 3);
    DrawOTag(&((GameDB *)AT(BUFFER + (i & 1) * 0x200))->ot[7]);
    DrawSync(0);
    gpu_select_gp0(patch, 7);
    gpu_select_gp0(square, 3);
}

static void crop(u32 *out, const u32 *picture, unsigned scale) {
    for (unsigned y = 0; y < 240 * scale; ++y) memcpy(out + (size_t)y * 320 * scale, picture + (size_t)y * 1024 * scale, 320 * scale * 4);
}

/* where layer n must be in the picture between passes i - 1 and i, in whole pixels of the layer */
static int place(int i, int n, int axis) {
    const Kind *k = &kinds[n];
    int size = (axis ? k->rows : k->cols) * 32, known = pose[i].shown >> n & 1 && pose[i - 1].shown >> n & 1 &&
               (n || pose[i].table == pose[i - 1].table);
    if (n == 2 && abs(pose[i].slide) > 2 * 65536) known = 0;        /* put there, not slid */
    if (n == 3 && (abs(pose[i].still - pose[i - 1].still) > 2 || pose[i].still < 0 || pose[i - 1].still < 0)) known = 0;
    if (n == 3 && axis == 0 && pose[i].still < 0) return pose[i].still;     /* the game leaves its strip bare there */
    double at = known ? (double)scroll[i - 1][n][axis] + (double)(scroll[i][n][axis] - scroll[i - 1][n][axis]) * t : (double)scroll[i][n][axis];
    int v = (int)floor(at / 65536) % size;
    return v < 0 ? v + size : v;
}

static int near(int low, int high) {
    return low + rand() % (high - low + 1);
}

static void script(int seed) {
    int turn = CASE("slow-right") ? 6 : CASE("slow-left") ? -6 : CASE("fast-right") ? 701 : CASE("fast-left") ? -701 : 0;
    int look = CASE("look-up") ? 31 : CASE("look-down") ? -31 : 0;
    srand((unsigned)seed);
    for (int i = 0; i < PASSES; ++i) {
        Pose *p = &pose[i];
        *p = i ? pose[i - 1] : (Pose){.yaw = 4096 - 9 * abs(turn) % 4096, .shown = 31};
        p->cut = p->slide = 0;
        if (i) p->yaw += turn;
        if (i) p->pitch += look;
        if (CASE("fast-look") && i) p->pitch = i % 3 ? p->pitch + 610 : -600;     /* 350 pixels: more than either layer is high */
        if (CASE("still")) p->yaw = 77;
        if (CASE("cut") && i == 9) p->yaw += 1300, p->cut = 1;
        if (CASE("hide")) p->yaw += 40, p->shown = i % 7 == 3 ? 13 : i % 5 == 2 ? 30 : 31;
        if (CASE("tiles")) p->yaw += 40, p->table = i / 5 % 2;
        if (CASE("slide")) p->slide = -0x15555, p->still = 5 - i / 3 * 2;     /* the opening flight's and the title's; to -9 */
        if (CASE("jump")) p->slide = i == 9 ? 60 << 16 : i == 13 ? -(3 << 16) : i == 17 ? 2 << 16 : 0, p->still = i < 6 ? 40 : i < 12 ? 43 : 41;
        if (CASE("random") && i) {
            p->slide = rand() % 3 ? 0 : rand() % 4 ? near(-131072, 131072) : near(3, 200) * 65536;
            p->still = rand() % 6 ? p->still + near(-2, 2) : near(-11, 200);
            if (p->still < -11) p->still = -11;
            int fast = rand() % 3 == 0;
            p->yaw += fast ? near(-1400, 1400) : near(-40, 40);
            p->pitch += rand() % 2 ? near(-20, 20) : 0;
            if (rand() % 4 == 0) p->pitch = near(-700, 700);
            if (rand() % 5 == 0) p->shown = (unsigned)rand() % 32;
            if (rand() % 6 == 0) p->table ^= 1;
            p->cut = rand() % 9 == 0;
        }
    }
    if (CASE("random")) drift_y = near(-3000, 3000);
}

static u32 two(void) { return 2; }

int main(int argc, char **argv) {
    int ahead = argc == 6 && !strcmp(argv[5], "ahead");     /* the window's path: drawn right behind the walk, twice at two times */
    assert(argc == 5 || ahead);          /* CASE SCALE T SEED [ahead] */
    scenario = argv[1];
    unsigned scale = (unsigned)atoi(argv[2]);
    t = atof(argv[3]);
    size_t bytes = (size_t)1024 * 512 * scale * scale * 4, small = (size_t)320 * 240 * scale * scale * 4;
    u32 *picture = malloc(bytes), *view = malloc(small), *live[PASSES] = {0}, *mid[PASSES] = {0};
    char why[256] = "";

    gpu_select_reset();
    gpu_select_install();
    assert(!gpu_select_set_mode(GPU_SELECT_VULKAN, 100000, why, sizeof why));
    assert(!gpu_select_set_scale(scale, why, sizeof why));
    fprintf(stderr, "pc_backdrop: device %s\n", gpu_vk_device_name());
    script(atoi(argv[4]));
    Camera_follow_position_y[0] = 321;
    load(0);
    textures();
    assert(ahead ? pc_between_play(true) : pc_between_enable(t));
    if (ahead) gpu_select_between_ahead(two);
    else pc_backdrop_log(1);
    flip(0);
    for (int i = 0; i < PASSES + 1; ++i) {
        if (i < PASSES) build(i);
        flip(i < PASSES && pose[i].cut);        /* ends the drawing of pass i - 1 */
        if (!ahead && i && gpu_select_between_ready()) {
            mid[i - 1] = malloc(small);
            assert(mid[i - 1] && gpu_select_between_pixels(picture, 0));
            crop(mid[i - 1], picture, scale);
        }
        if (i < PASSES) {
            draw(i);
            live[i] = malloc(small);
            assert(live[i] && vkback_picture_pixels(picture, 0));
            crop(live[i], picture, scale);
        }
        if (ahead && i && i < PASSES && pc_between_replay(1 - t)) {     /* another time first: it leaves nothing behind */
            mid[i] = malloc(small);
            assert(mid[i] && pc_between_replay(t) && gpu_vk_between_pixels(picture));
            crop(mid[i], picture, scale);
        }
    }
    unsigned compared = 0, moved = 0;
    for (int i = 1; i < PASSES; ++i) {
        assert((mid[i] == NULL) == pose[i].cut);         /* a cut has no picture in between, every other pass has one */
        if (!mid[i]) continue;
        for (int n = 0; n < LAYERS; ++n) {
            u8 *record = D_800BBA90 + n * 0x38;
            u32 tiles = list_of(n, n ? 0 : pose[i].table) + 32;
            record[0] = (u8)((record[0] & ~3) | (pose[i].shown >> n & 1) << 1);
            memcpy(record + 0x34, &tiles, 4);
            for (int axis = 0; axis < 2; ++axis) memcpy(record + 0xC + axis * 2, &(s16){(s16)place(i, n, axis)}, 2);
        }
        u32 cursor = ADDRESS(PRIMS);
        GameDB *db = (GameDB *)AT(BUFFER);
        memcpy(g_scratch + 0x70, &cursor, 4);
        ClearOTagR(db->ot, 8);
        D_80098934[0] = PS1_A(db);
        Backdrop_draw_layers();
        draw(0);
        assert(vkback_picture_pixels(picture, 0));
        crop(view, picture, scale);
        gpu_select_gp1(0x05000000u);
        for (size_t p = 0; p < small / 4; ++p)
            if (view[p] != mid[i][p]) {
                fprintf(stderr, "pass %d differs from the game at that place: pixel %zu %zu (%08x, not %08x)\n", i,
                        p % (320 * scale), p / (320 * scale), mid[i][p], view[p]);
                return 1;
            }
        compared++;
        moved += memcmp(mid[i], live[i], small) != 0 && memcmp(mid[i], live[i - 1], small) != 0;
    }
    pc_between_report();
    printf("backdrop: PASS %s compared=%u moved=%u\n", scenario, compared, moved);
    return 0;
}
