/* A white 8x8 quad moves 32 pixels on black. At depth H one
 * unit is one pixel, so the middle picture begins at pixel 32. */
#include <assert.h>
#include <time.h>
#include "gpu_vk.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "common.h"
#include "runtime.h"
#include "pc_hooks.h"
#include "gpu_select.h"
#include "gpu_classic.h"
#include "gpu_soft.h"
#include "vk_backend.h"
#include "framelist.h"
#include "record.h"
#include "../src/pc/features/interp/between.h"
#include "../src/pc/features/interp/keys.h"
#include "../src/pc/features/steady_models.h"

signed char Game_stage[1], D_800C1B61[1], Effect_sprite_queue_count[4], Shadow_queue_count[4];
static unsigned char player[2 * 0x5F4];
static u32 quad[2][5], body[2][5];      /* body: a second face of the same object, 16 lines lower (fade) */
static const char *scenario;
static double own[4];       /* what the listener was told of the four corners' own movement */
static void told_pass(PcInterpReason verdict, const PcInterpPass *pass) { (void)verdict, (void)pass; }
static void told_point(unsigned index, const PcBetweenPoint *p) { assert(index < 4); own[index] = p->shown ? p->own : -1; }
static PcBetweenStep step;  /* ... and of its one part, for --steps-parts */
static unsigned steps;
static void told_step(const PcBetweenStep *p) { step = *p; steps++; }
#define CASE(s) (!strcmp(scenario, s))
/* The player goes 16 in the world, and its part takes a pose at its limit or one beyond: refused, it goes the 16 with the player. */
#define POSED (CASE("offset-limit") || CASE("offset-over") || CASE("turn-limit") || CASE("turn-over") || CASE("stood-carried"))
/* The player's row has a limit from rest: a longer step must be like the one of the pass before. That step and this one: */
static const struct { const char *name; int before, step; } led[] = {
    {"steady-limit", 180, 180}, {"steady-over", 181, 181}, {"steady-like", 85, 170}, {"steady-unlike", 84, 170}, {"steady-back", -100, 100}
};
static int led_before, led_step;
/* MML_VK_DEPTH=1: the same scenes with the depth picture. It may change no
 * colour, live or private, and no private draw may touch the live depth. */
static int depth_on;
static int load;       /* bench-pairs: this many quads more in every list */
static int drawn_left[2], drawn_deep[2] = {1, 1};     /* random: this bank's place, and its depth over 256 */

static void build(unsigned bank) {
    u32 *p = quad[bank];
    u32 ctrl[32] = {[0]=4096, [2]=4096, [4]=4096, [26]=256};
    int left = (bank ^ CASE("reverse")) ? 48 : 16;
    int deep = CASE("deep") && bank ? 2 : 1;
    if (CASE("random")) {
        left = drawn_left[bank];
        deep = drawn_deep[bank];
    }
    /* stood-*: the camera alone moves the picture by 32; the object's own way (jumped, unknown kind, new) is not to be used */
    if (!strncmp(scenario, "stood-", 6)) ctrl[5] = 32*bank;
    /* 80/00: no model of the game has it, so it has no limits, and is shown where it stands now */
    if (CASE("stood-kind") || !strncmp(scenario, "own-", 4)) player[1] = 0x80;
    if (CASE("own-squash")) left = 16;
    if (CASE("own-camera") && bank) {       /* the camera a quarter round, the object stands */
        ctrl[0] = ctrl[4] = 0;
        ctrl[1] = ctrl[2] = 4096;
        ctrl[3] = 0xf000;
    }
    g_scratch[0] = bank;
    memcpy(g_scratch + 8, ctrl, 32);
    pc_hook_interp_camera();
    if (CASE("track")) pc_hook_interp_event(43);
    if (CASE("follow") || CASE("resume")) {
        pc_hook_interp_sample(bank ? 129 : 0, 0, 0);
        if (bank || CASE("follow")) pc_hook_interp_event(105);
    }
    if (CASE("placed") && bank) pc_hook_interp_event(0);
    if (CASE("overflow") && bank) pc_hook_interp_target(1, 0, INT32_MAX, 0, 0, 1, 0);
    if (CASE("aim")) {
        pc_hook_interp_event(37);
        if (bank) pc_hook_interp_event(46);
    }
    if ((!bank && CASE("appear")) || (bank && CASE("vanish"))) return;
    /* deep: twice as far, the camera moved so that the left edge stays put */
    int from = CASE("clipped") && !bank ? 2000 : left;
    ctrl[5] = from * deep;
    ctrl[7] = 256 * (deep - 1);
    if (CASE("own-squash") && !bank) ctrl[0] = 2048;       /* half as wide: only its right corners move, by 4 */
    short root = bank && (CASE("jump") || CASE("stood-jump") || CASE("stood-scale")) ? 500 : left;
    short origin = left;
    if (bank && (CASE("root-limit") || CASE("root-over")))
        root = origin = 16 + 54 + CASE("root-over");
    if (bank && led_step) root = origin = 16 + led_step;
    if (bank && POSED) root = origin = 32;
    if (bank && (CASE("offset-limit") || CASE("offset-over") || CASE("stood-carried")))
        origin = root + 89 + !CASE("offset-limit");
    if (bank && (CASE("turn-limit") || CASE("turn-over"))) {    /* round the line of sight, by 89.5 degrees and by 90 */
        int c = CASE("turn-limit") ? 36 : 0;
        ctrl[0] = (u32)c | 0xf000u << 16;
        ctrl[1] = 4096u << 16;
        ctrl[2] = (u32)c;
    }
    if (led_before) root = origin = 16 - led_before;
    memcpy(player + 20, &root, 2);
    memcpy(player + 936, &origin, 2);
    if (CASE("stood-scale")) g_scratch[0x74] = 1;      /* drawn at another scale than the camera's: its place in the world is not known */
    if (bank && (CASE("reuse") || CASE("stood-new"))) pc_hook_key_take(player, 0);
    pc_hook_key_draw(PC_KEY_PLAYER, player, bank && CASE("part"), 0, bank && CASE("model") ? 43 : 42, ctrl);
    if (pc_between_recording) assert(pc_interp_key_current());
    p[0] = 0x28f8f8f8;
    for (int i = 0; i < 4; ++i) {
        int vx = from*deep + (i & 1)*8, vy = 8 + (i >> 1)*8, x = vx/deep, y = vy/deep;
        /* check: 0.9 of a pixel that only the exact corners know */
        int64_t view[] = {vx*4096 + (CASE("check") ? 3686 : 0), vy*4096, 256*deep*4096}, input[] = {(i & 1)*8, vy, 256};
        p[i+1] = (y << 16) | (x > 1023 ? 1023 : x);
        if (pc_precise_enabled) pc_hook_precise_project(view, 65536/deep, vx, vy, ctrl, p[i+1], input, 1);
        if (pc_precise_enabled) pc_hook_precise_store(14, p+i+1, p[i+1]);
    }
    body[bank][0] = p[0];
    for (int i = 0; CASE("fade") && i < 4; ++i) {
        int vx = from + (i & 1)*8, vy = 24 + (i >> 1)*8;
        int64_t view[] = {vx*4096, vy*4096, 256*4096}, input[] = {(i & 1)*8, vy, 256};
        body[bank][i+1] = (u32)vy << 16 | (u32)vx;
        pc_hook_precise_project(view, 65536, vx, vy, ctrl, body[bank][i+1], input, 1);
        pc_hook_precise_store(14, &body[bank][i+1], body[bank][i+1]);
    }
    pc_hook_key_end();
    if (CASE("stood-scale")) g_scratch[0x74] = 0;
}

static void flip(PcInterpPass pass) {
    pc_between_frame(pass);
    pc_hook_key_frame(0);
    gpu_select_gp1(0x05000000u);
}

static void draw(unsigned bank) {
    const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000};
    const u32 clear[] = {0x02000000, 0, 0x01000200};
    gpu_select_gp0(env, 6);
    gpu_select_gp0(clear, 3);
    GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);
    assert(sink);
    gpu_set_prim_sink(sink, NULL);
    static const u32 hud[] = {0x28f8f8f8, 0x00100050, 0x00100058, 0x00180050, 0x00180058};
    sink(hud, 5, NULL);
    if (CASE("batch")) {
        for (unsigned i = 0; i < 128; ++i) sink(hud, 5, NULL);
    }
    for (int i = 0; i < load; ++i) {      /* 24 x 16 each, over the whole picture */
        const u32 at = (u32)(i*7 % 296) | (u32)(24 + i*13 % 190) << 16;
        const u32 one[] = {0x28402010u + (u32)i % 64, at, at + 24, at + (16u << 16), at + 24 + (16u << 16)};
        sink(one, 5, NULL);
    }
    if (CASE("env")) {
        /* Independent live reference. Move the scissor across successive
         * quads and leave a different offset in force at the end. */
        for (unsigned i = 0; i < 8; ++i) {
            u32 changes[] = {0xe3000000u + 80 + i*12, 0xe4000000u + (24 << 10) + 84 + i*12,
                             0xe5000000u + i*12, 0xe6000000u + (i & 3)};
            gpu_select_gp0(changes, 4);
            sink(hud, 5, NULL);
        }
    }
    if (CASE("wrap")) {
        /* The Cardon ground's sum: y 1023 under the offset 256 wraps to
         * -769, the other two stay at 956. The edges cross the picture. */
        const u32 low = 0xe5000000u + (256u << 11), none = 0xe5000000u;
        static const u32 ground[] = {0x2000ff00, 0x03ff00c8, 0x02bc00b4, 0x02bc0104};
        gpu_select_gp0(&low, 1);
        sink(ground, 4, NULL);
        gpu_select_gp0(&none, 1);
    }
    if (CASE("wrap-random")) {
        /* Corners and offsets over their whole 11 bits: most sums wrap. */
        for (unsigned i = 0; i < 48; ++i) {
            u32 offset = 0xe5000000u | (rand() & 0x7ff) | (u32)(rand() & 0x7ff) << 11;
            u32 x = rand() & 0x7ff, y = rand() & 0x7ff, tri[4] = {rand() % 4 ? 0x20000000u : 0x22000000u};
            tri[0] |= 0x404040u | (rand() & 0xffffff);
            for (unsigned k = 1; k < 4; ++k)
                tri[k] = ((x + rand() % 600) & 0x7ff) | ((y + rand() % 400) & 0x7ff) << 16;
            gpu_select_gp0(&offset, 1);
            sink(tri, 4, NULL);
        }
        const u32 none = 0xe5000000u;
        gpu_select_gp0(&none, 1);
    }
    if (bank && CASE("overflow-list")) {
        for (unsigned i = 0; i < FRAMELIST_MAX_ENTRIES; ++i) sink(hud, 5, NULL);
        assert(!framelist_info(0)->replayable);
    }
    if (quad[bank][0]) sink(quad[bank], 5, NULL);
}

/* All subsets in shuffled order. Each textured triangle changes page,
 * then a fill asks for the pre-triangle page again. */
static void check_changes(void) {
    FrameListEntry e = {.env={0xe1000400,0xe2000000,0xe3000000,0xe407ffff,0xe5000000,0xe6000000}};
    u32 sent[6] = {0}, out[6], words[9] = {0};
    assert(framelist_env_delta(sent, &e, words, out) == 6);
    assert(!memcmp(out, e.env, sizeof(out)));
    for (unsigned i = 0; i < 64; ++i) {
        unsigned mask = (37*i + 17) & 63;
        u32 expected[6], n = 0;
        for (unsigned j = 0; j < 6; ++j) {
            if (mask & (1u << j)) {
                e.env[j] ^= 1;
                expected[n++] = e.env[j];
            }
        }
        e.kind = FRAMELIST_DRAW;
        e.code = i & 1 ? 0x34 : 0x24;
        words[4] = words[5] = 0;
        words[i & 1 ? 5 : 4] = 0x09fe0000;
        assert(framelist_env_delta(sent, &e, words, out) == n);
        assert(!memcmp(out, expected, n*sizeof(u32)));
        assert(sent[0] == 0xe1000dfe);
        e.kind = FRAMELIST_FILL;
        e.code = 2;
        assert(framelist_env_delta(sent, &e, words, out) == 1 && out[0] == e.env[0]);
    }
}

static double milliseconds(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC, &t));
    return 1000.0*t.tv_sec + t.tv_nsec/1e6;
}

/* End each block, never each replay, with the same one-pixel fence.
 * Include both the live draw and the private work in the elapsed time. */
static void bench(unsigned scale, int enabled) {
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    u16 pixel;
    if (enabled) {
        assert(pc_between_enable(0.5));
        pc_hook_key_reset(1, player);
    }
    flip(pass);
    double start = 0;
    for (unsigned i = 0; i <= 36; ++i) {
        build(i & 1);
        GpuVkStats before, after;
        gpu_vk_stats(&before);
        flip(pass);
        gpu_vk_stats(&after);
        assert(before.submits == after.submits);
        if (i >= 4) assert(gpu_select_between_ready() == enabled);
        /* Time 32 draw-to-flip intervals, excluding the warmup flip. */
        if (i == 4) {
            assert(gpu_vk_read_vram(0, 0, 1, 1, &pixel));
            start = milliseconds();
        }
        if (i != 36) draw(i & 1);
    }
    assert(gpu_vk_read_vram(0, 0, 1, 1, &pixel));
    printf("N4 synthetic scale=%u enabled=%d passes=32 ms/pass=%.5f\n", scale, enabled, (milliseconds()-start)/32);
}

static u32 copies;
static u32 wanted(void) { return copies; }

static void play_on(void) {
    assert(pc_between_play(true));
    gpu_select_between_ahead(wanted);
    pc_hook_key_reset(1, player);
    pc_steady_models_pass(1, 0);
}

static void play_off(void) {
    gpu_select_between_ahead(NULL);
    assert(pc_between_play(false));
}

/* The window's path: the pictures between the last pass and this one are drawn right after this one, before its flip. At t the
 * quad stands t of its way, everything else as in the live picture, which stays as it is, as does the live depth. */
static void ahead(unsigned scale, u32 *live, u32 *result, size_t bytes, float *live_depth, float *depth) {
    const size_t row = (size_t)1024*scale;
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    u32 *want = malloc(bytes);
    unsigned drawn = 0;
    assert(want);
    play_on();
    for (unsigned i = 0; i < 14; ++i) {
        const unsigned bank = i & 1, n = 1 + i % 3, at = bank ? 48 : 16, from = bank ? 16 : 48;
        build(bank);
        copies = n;
        flip(pass);
        draw(bank);
        if (i < 2) continue;        /* no pass before it yet */
        assert(vkback_picture_pixels(live, 0));
        assert(gpu_vk_read_depth(0, 0, 1024*scale, 512*scale, live_depth) == depth_on);
        for (unsigned k = 1; k <= n; ++k) {
            const double t = k / 4.0;       /* whole pixels of the 32 */
            const unsigned place = from + (unsigned)lround(t * ((double)at - from));
            assert(pc_between_replay(t));
            assert(gpu_vk_between_pixels(result));
            memcpy(want, live, bytes);
            for (unsigned y = 8*scale; y < 16*scale; ++y)
                for (unsigned x = 0; x < 8*scale; ++x) want[y*row + at*scale + x] = live[0];
            for (unsigned y = 8*scale; y < 16*scale; ++y)
                for (unsigned x = 0; x < 8*scale; ++x) want[y*row + place*scale + x] = live[y*row + at*scale + x];
            assert(!memcmp(result, want, bytes));       /* the quad at t of its way */
            assert(gpu_select_between_step(k) && !gpu_select_between_step(k + 1));
            drawn++;
        }
        assert(!pc_between_replay(0.5));                /* no copy left */
        assert(vkback_picture_pixels(result, 0) && !memcmp(result, live, bytes));
        if (depth_on) {
            assert(gpu_vk_read_depth(0, 0, 1024*scale, 512*scale, depth));
            assert(!memcmp(depth, live_depth, bytes));
        }
    }
    play_off();
    assert(!gpu_select_between_step(1) && !pc_between_replay(0.5));
    printf("ahead: %u pictures at their time, scale %u\n", drawn, scale);
    free(want);
}

/* THE PICTURE'S EDGE. A far blue tile and a near white one of the map; the camera moves 32 units to the side and back. In the pass
 * at -32 the white one lies wholly left of the picture, so the game does not send it: half way it still covers x 0..16 of y 8..16,
 * before the blue tile (0..42) and under the red gauge (0..4). */
static u32 tiles[2][2][5];
static void world_quad(u32 *p, int x0, int width, int top, int height, int z, int camera, u32 colour) {
    u32 ctrl[32] = {[0]=4096, [2]=4096, [4]=4096, [5]=(u32)camera, [26]=256};
    const s8 face[12] = {0, (s8)height, 0, (s8)width, (s8)height, 0, 0, 0, 0, (s8)width, 0, 0};
    const s16 origin[3] = {(s16)x0, (s16)(top + height), (s16)z};
    memcpy(g_scratch + 0x140, origin, sizeof origin);
    p[0] = colour;
    pc_hook_interp_tile(face, face, NULL, 0, 0, 0, 1);
    for (int i = 0; i < 4; ++i) {
        if (i == 3) pc_hook_interp_tile(face, face, NULL, 0, 0, 3, 1);
        int wx = x0 + (i & 1)*width, wy = top + (i >> 1)*height, x = (int)floor((wx + camera)*256.0/z), y = wy*256/z;
        int64_t view[] = {4096LL*(wx + camera), 4096LL*wy, 4096LL*z}, input[] = {wx, wy, z};
        const double n = 65536*256.0/z;
        p[i+1] = (u32)y << 16 | (u32)(x & 0xffff);
        pc_hook_precise_project(view, (u32)n, wx + camera, wy, ctrl, p[i+1], input, 1);
        pc_hook_precise_store(14, p+i+1, p[i+1]);
    }
}

static void edge_scene(unsigned bank, bool inside) {
    u32 ctrl[32] = {[0]=4096, [2]=4096, [4]=4096, [26]=256};
    const int camera = bank ? inside ? -8 : -32 : 0;
    ctrl[5] = (u32)camera;
    g_scratch[0] = bank;
    memcpy(g_scratch + 8, ctrl, 32);
    pc_hook_interp_camera();
    world_quad(tiles[bank][0], -20, 120, 16, 16, 512, camera, 0x28f80000);
    if (!bank) world_quad(tiles[bank][1], 0, 32, 8, 8, 256, camera, 0x28f8f8f8);
}

static void edge_draw(unsigned bank) {
    const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000}, clear[] = {0x02000000, 0, 0x01000200};
    static const u32 gauge[] = {0x280000f8, 0x00080000, 0x00080004, 0x00100000, 0x00100004};
    gpu_select_gp0(env, 6);
    gpu_select_gp0(clear, 3);
    GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);
    gpu_set_prim_sink(sink, NULL);
    sink(tiles[bank][0], 5, NULL);
    if (!bank) sink(tiles[bank][1], 5, NULL);
    sink(gauge, 5, NULL);
}

static void edges(unsigned scale, bool inside, u32 *live, u32 *result) {
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    play_on();
    copies = 1;
    for (unsigned i = 0; i < 8; ++i) {
        const unsigned bank = i & 1;
        edge_scene(bank, inside);
        flip(pass);
        edge_draw(bank);
        assert(vkback_picture_pixels(live, 0));
        if (i < 2) continue;        /* no pass before it yet */
        assert(pc_between_replay(0.5));
        assert(gpu_vk_between_pixels(result));
        const u32 *row = result + (size_t)12*scale*1024*scale, *now = live + (size_t)12*scale*1024*scale;
        /* x 33: right of the white tile (up to 32) and inside the blue one (up to 34) in both passes */
        const u32 red = now[2*scale], blue = now[33*scale], white = row[8*scale];
        assert(red && blue && red != blue && row[2*scale] == red);
        if (bank) assert(now[8*scale] == blue);
        if (inside && bank) assert(white == blue);          /* it is gone for another reason: not drawn */
        else assert(white && white != blue && white != red && row[14*scale] == white);
        if (!inside) assert(row[20*scale] == blue && row[40*scale] == blue && !row[44*scale]);
    }
    play_off();
}

/* A CUT-UP FACE. A B / C D of the map, sent as Tile_split_quad sends it: four quads through the middles of the sides, and behind them
 * the triangles for the gaps this very picture has (NCLIP above 0). Its right and lower neighbours are whole and drawn over it. The
 * camera shifts at random. In no picture, finished or half way, may the blue ground show along the two shared sides; the face is
 * see-through, so a triangle that lies on its own quads makes a fourth colour. */
enum { CUT_WORDS = 4*9 + 4*7 + 2*5 };
static bool cut_map;     /* the map's own four quads and gap triangles, each projected as a face of its own */
static u32 cut_words[2][CUT_WORDS];
static unsigned cut_count[2], cut_fillers;
static int cut_camera[2][2];
static const int CUT[4][3] = {{-60, 10, 500}, {60, 10, 620}, {-60, 50, 260}, {60, 50, 380}};

static void cut_project(const int at[3], const int camera[2], const u32 ctrl[32], u32 *slot, bool store) {
    const int vz = at[2] + (int)ctrl[7];
    const int vx = at[0] + camera[0], vy = at[1] + camera[1];
    const u32 n = 65536u*256u/(unsigned)vz;
    int64_t view[] = {4096LL*vx, 4096LL*vy, 4096LL*vz}, input[] = {at[0], at[1], at[2]};
    *slot = (u32)(((int64_t)n*vy >> 16) << 16) | (u32)(((int64_t)n*vx >> 16) & 0xffff);
    pc_hook_precise_project(view, n, vx, vy, ctrl, *slot, input, 1);
    if (store) pc_hook_precise_store(14, slot, *slot);
}

static void cut_point(const int at[3], const int camera[2], const u32 ctrl[32], u32 *slot) {
    cut_project(at, camera, ctrl, slot, true);
}

/* Tile_draw's order: three points, NCLIP, and only a face that passes it is stored. */
static bool cut_face(const u8 *corner, unsigned n, const int camera[2], const u32 ctrl[32], u32 *slot) {
    static s8 face[8][12];
    static unsigned turn;
    static const s16 origin[3] = {0, 50, 500};
    s8 *bytes = face[turn++ % 8];
    int at[4][3];
    for (unsigned c = 0; c < n; ++c) {
        static const u8 ends[9][2] = {{0, 0}, {1, 1}, {2, 2}, {3, 3}, {0, 1}, {0, 2}, {3, 1}, {0, 3}, {3, 2}};
        for (int k = 0; k < 3; ++k) {
            at[c][k] = (CUT[ends[corner[c]][0]][k] + CUT[ends[corner[c]][1]][k]) / 2;
            bytes[3*c + k] = (s8)((k == 1 ? origin[k] - at[c][k] : at[c][k] - origin[k]) / 4);
        }
    }
    memcpy(g_scratch + 0x140, origin, sizeof origin);
    pc_hook_interp_tile(bytes, bytes, NULL, 0, 2, 0, 1);
    s32 x[3], y[3];
    for (unsigned c = 0; c < 3; ++c) {
        cut_project(at[c], camera, ctrl, &slot[c], false);
        x[c] = (s16)slot[c];
        y[c] = (s32)slot[c] >> 16;
    }
    if (n == 3 && x[0]*(y[1]-y[2]) + x[1]*(y[2]-y[0]) + x[2]*(y[0]-y[1]) <= 0) return false;
    for (unsigned c = 0; c < 3; ++c) pc_hook_precise_store(12 + c, &slot[c], slot[c]);
    if (n == 4) {
        pc_hook_interp_tile(bytes, bytes, NULL, 0, 2, 3, 1);
        cut_point(at[3], camera, ctrl, &slot[3]);
    }
    return true;
}

static void cut_scene(unsigned bank) {
    static u32 grid[2][9], beside[2][8];
    static const u8 quads[4][4] = {{0, 4, 5, 7}, {4, 1, 7, 6}, {5, 7, 2, 8}, {7, 6, 8, 3}};
    static const u8 sides[4][3] = {{1, 4, 0}, {0, 5, 2}, {3, 6, 1}, {2, 8, 3}};
    const int *camera = cut_camera[bank];
    u32 ctrl[32] = {[0]=4096, [2]=4096, [4]=4096, [26]=256};
    ctrl[5] = (u32)camera[0];
    ctrl[6] = (u32)camera[1];
    g_scratch[0] = bank;
    memcpy(g_scratch + 8, ctrl, 32);
    pc_hook_interp_camera();
    const s8 face[12] = {-15, 10, 0, 15, 10, 30, -15, 0, -60, 15, 0, -30};
    const s16 origin[3] = {0, 50, 500};
    u32 *p = cut_words[bank];
    if (cut_map) {
        static u32 own[2][8][4];
        for (int k = 0; k < 8; ++k) {
            const unsigned n = k < 4 ? 4 : 3;
            u32 *slot = own[bank][k];
            if (!cut_face(k < 4 ? quads[k] : sides[k - 4], n, camera, ctrl, slot)) continue;
            p[0] = k < 4 ? 0x2e808080 : 0x26808080;
            for (unsigned c = 0; c < n; ++c) {
                p[1 + 2*c] = slot[c];
                pc_hook_precise_copy(&p[1 + 2*c], &slot[c]);
                p[2 + 2*c] = c == 1 ? 0x010a0000 : 0;
            }
            p += 1 + 2*n;
            cut_fillers += n == 3;
        }
        goto neighbours;
    }
    memcpy(g_scratch + 0x140, origin, sizeof origin);
    pc_hook_interp_tile(face, face, NULL, 0, 2, 0, 1);
    for (int i = 0; i < 3; ++i) cut_point(CUT[i], camera, ctrl, &grid[bank][i]);
    pc_hook_interp_tile(face, face, NULL, 0, 2, 3, 1);
    cut_point(CUT[3], camera, ctrl, &grid[bank][3]);
    static const u8 ends[6][2] = {{0, 1}, {0, 2}, {3, 1}, {0, 3}, {3, 2}, {3, 1}}, slot[5] = {4, 5, 6, 7, 8};
    u32 repeat;
    pc_hook_interp_split();
    for (int i = 0; i < 6; ++i) {
        int at[3];
        for (int k = 0; k < 3; ++k) at[k] = (CUT[ends[i][0]][k] + CUT[ends[i][1]][k]) / 2;
        cut_point(at, camera, ctrl, i < 5 ? &grid[bank][slot[i]] : &repeat);
    }
    for (int q = 0; q < 4; ++q, p += 9) {
        p[0] = 0x2e808080;
        for (int c = 0; c < 4; ++c) {
            p[1 + 2*c] = grid[bank][quads[q][c]];
            pc_hook_precise_copy(&p[1 + 2*c], &grid[bank][quads[q][c]]);
            p[2 + 2*c] = c == 1 ? 0x010a0000 : 0;
        }
    }
    for (int k = 0; k < 4; ++k) {
        s32 x[3], y[3];
        for (int c = 0; c < 3; ++c) {
            x[c] = (s16)grid[bank][sides[k][c]];
            y[c] = (s32)grid[bank][sides[k][c]] >> 16;
        }
        if (x[0]*(y[1]-y[2]) + x[1]*(y[2]-y[0]) + x[2]*(y[0]-y[1]) <= 0) continue;
        p[0] = 0x26808080;
        for (int c = 0; c < 3; ++c) {
            p[1 + 2*c] = grid[bank][sides[k][c]];
            pc_hook_precise_copy(&p[1 + 2*c], &grid[bank][sides[k][c]]);
            p[2 + 2*c] = c == 1 ? 0x010a0000 : 0;
        }
        p += 7;
        cut_fillers++;
    }
neighbours:;
    static const int far[4][3] = {{160, 10, 620}, {160, 50, 380}, {-60, 110, 260}, {60, 110, 380}};
    static const s8 whole[2][12] = {{15, 10, 30, 40, 10, 30, 15, 0, -30, 40, 0, -30}, {-15, 15, -60, 15, 15, -30, -15, 0, -60, 15, 0, -30}};
    static const s16 low[3] = {0, 110, 500};
    const int *corner[2][4] = {{CUT[1], far[0], CUT[3], far[1]}, {CUT[2], CUT[3], far[2], far[3]}};
    for (int k = 0; k < 2; ++k, p += 5) {
        memcpy(g_scratch + 0x140, k ? low : origin, sizeof origin);
        p[0] = 0x2800f800;
        for (int c = 0; c < 4; ++c) {
            if (c % 3 == 0) pc_hook_interp_tile(whole[k], whole[k], NULL, 0, 2, (unsigned)c, 1);
            cut_point(corner[k][c], camera, ctrl, &beside[bank][4*k + c]);
            p[1 + c] = beside[bank][4*k + c];
            pc_hook_precise_copy(&p[1 + c], &beside[bank][4*k + c]);
        }
    }
    cut_count[bank] = (unsigned)(p - cut_words[bank]);
}

static void cut_draw(unsigned bank) {
    const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000}, clear[] = {0x02f80000, 0, 0x01000200};
    gpu_select_gp0(env, 6);
    gpu_select_gp0(clear, 3);
    GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);
    gpu_set_prim_sink(sink, NULL);
    for (const u32 *p = cut_words[bank], *end = p + cut_count[bank]; p < end; ) {
        const unsigned n = p[0] >> 24 == 0x2e ? 9 : p[0] >> 24 == 0x26 ? 7 : 5;
        sink(p, n, NULL);
        p += n;
    }
}

/* `at`: the camera of the picture, between two passes too (the depths do not change, so a place moves evenly). */
static struct { unsigned holes, strange, worst; } cut_total[2];     /* finished, half way */
static void cut_check(const u32 *picture, unsigned scale, const double at[2], bool half) {
    const u32 blue = picture[2*scale];
    double place[4][2];
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 2; ++k) place[i][k] = (CUT[i][k] + at[k]) * 256 / CUT[i][2];
    const unsigned cx = (unsigned)((place[0][0] + place[3][0]) / 2 * scale), cy = (unsigned)((place[0][1] + place[3][1]) / 2 * scale);
    const u32 red = picture[(size_t)cy*1024*scale + cx], green = picture[(size_t)(place[3][1] - 6)*scale*1024*scale + (size_t)(place[3][0] + 12)*scale];
    unsigned holes = 0, strange = 0;
    for (int side = 0; side < 2; ++side)
        for (int i = 10; i <= 90; ++i) {
            const double *p = place[side ? 1 : 2], *q = place[3];
            const int x = (int)((p[0] + (q[0]-p[0])*i/100) * scale), y = (int)((p[1] + (q[1]-p[1])*i/100) * scale);
            for (int d = 0; d < 9; ++d) holes += picture[(size_t)(y + d/3 - 1)*1024*scale + (size_t)(x + d%3 - 1)] == blue;
        }
    for (size_t y = 0; y < 240*(size_t)scale; ++y)
        for (size_t x = 0; x < 320*(size_t)scale; ++x) {
            const u32 is = picture[y*1024*scale + x];
            if (is == blue || is == red || is == green) continue;
            if (getenv("N4_STEADY")) {
                fprintf(stderr, "cut-up: %s colour %08x at %zu,%zu (red %08x)\n", half ? "half-way" : "finished", is, x, y, red);
            }
            strange++;
        }
    assert(blue != red && red != green && blue != green);
    cut_total[half].holes += holes;
    cut_total[half].strange += strange;
    if (holes + strange > cut_total[half].worst) cut_total[half].worst = holes + strange;
    if (getenv("N4_STEADY")) return;
    if (holes || strange) fprintf(stderr, "cut-up face: %s: %u holes, %u strange\n", half ? "half way" : "finished", holes, strange);
    assert(!holes);
    assert(!strange);
}

static void cut_up(unsigned scale, unsigned seed, u32 *live, u32 *result) {
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    static const u32 texel[] = {0xa0000000, 0x00000280, 0x00020002, 0x801f801f, 0x801f801f};
    srand(seed);
    gpu_select_gp0(texel, 5);
    play_on();
    copies = 1;
    for (unsigned i = 0; i < 60; ++i) {
        const unsigned bank = i & 1;
        cut_camera[bank][0] = 150 + rand() % 40;
        cut_camera[bank][1] = 40 + rand() % 16;
        cut_scene(bank);
        flip(pass);
        cut_draw(bank);
        assert(vkback_picture_pixels(live, 0));
        const double now[2] = {cut_camera[bank][0], cut_camera[bank][1]};
        if (i >= 2) cut_check(live, scale, now, false);
        if (i < 2) continue;
        const double t = (1 + rand() % 7) / 8.0;
        assert(pc_between_replay(t));
        assert(gpu_vk_between_pixels(result));
        const double way[2] = {(1-t)*cut_camera[!bank][0] + t*now[0], (1-t)*cut_camera[!bank][1] + t*now[1]};
        cut_check(result, scale, way, true);
    }
    pc_between_report();
    play_off();
    assert(cut_fillers);
    for (int half = 0; half < 2; ++half)
        fprintf(stderr, "cut-up: %s holes=%u strange=%u worst=%u\n", half ? "half-way" : "finished", cut_total[half].holes,
                cut_total[half].strange, cut_total[half].worst);
    if (!getenv("N4_STEADY")) return;       /* cut_check() has asked for none at all */
    /* With steady corners a side of the cut-up face is straight but for fractions of a pixel, and the card rounds each corner to
     * 1/256: single pixels stay open or are drawn twice (the face is see-through here, so that shows), in the finished pictures
     * too. The 58 pictures half way may have a quarter of the finished ones' open pixels, and 12 drawn twice. */
    assert(4*cut_total[1].holes <= cut_total[0].holes);
    assert(cut_total[1].strange <= 12);
}

/* THE WALL IN FRONT OF THE PLAYER: a map model face, whole or cut up, see-through in a finished picture where its corners reach over
 * the middle and all of it is nearer than the player (the game's rule, Model_draw_entry_mode1), and half way by its place there. Camera
 * and player change their depth from pass to pass, so either question can have its yes only between two passes. At random the face is
 * one that is asked only near the camera (0x181) or never, or a scripted scene runs (scratchpad 0x7C is 0). Every pixel is the ground
 * or the wall as it must be. */
static const int WALL[4][3] = {{-32, 0, 256}, {32, 0, 272}, {-32, 40, 256}, {32, 40, 272}};
static struct { int camera[3], player; bool asked, close, scene, clear; } wall[2];

/* 1: over the middle, 0: not, -1: within a pixel of the limit */
static int wall_over(const double at[3]) {
    double low[2] = {1e9, 1e9}, high[2] = {-1e9, -1e9};
    static const double from[2] = {151, 121}, to[2] = {170, 160};
    int over = 1;
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 2; ++k) {
            const double p = (WALL[i][k] + at[k]) * 256 / (WALL[i][2] + at[2]);
            low[k] = fmin(low[k], p);
            high[k] = fmax(high[k], p);
        }
    for (int k = 0; k < 2; ++k) {
        if (fabs(high[k] - from[k]) < 1.5 || fabs(low[k] - to[k]) < 1.5) return -1;
        over &= high[k] >= from[k] && low[k] < to[k];
    }
    return over;
}

/* The same answers: is a wall whose corners are 256 and 272 deep before the camera moved by z nearer than the player, and near enough? */
static int wall_front(double z, double player, bool close) {
    if (fabs(272 + z - player) < 0.5 || (close && fabs(256 + z - 385) < 0.5)) return -1;
    return 272 + z < player && !(close && 256 + z >= 385);
}

static unsigned wall_scene(unsigned bank, bool cut, u32 *p) {
    static u32 grid[2][9];
    static const s8 face[12] = {-8, 10, 0, 8, 10, 4, -8, 0, 0, 8, 0, 4};
    static const s8 beside[12] = {-8, 10, 0, 8, 10, 4, -8, 0, 0, 8, 0, 4};
    static const s16 origin[3] = {0, 40, 256};
    static const u8 quads[4][4] = {{0, 4, 5, 7}, {4, 1, 7, 6}, {5, 7, 2, 8}, {7, 6, 8, 3}};
    static const u8 ends[6][2] = {{0, 1}, {0, 2}, {3, 1}, {0, 3}, {3, 2}, {3, 1}};
    const int *camera = wall[bank].camera;
    u32 ctrl[32] = {[0]=4096, [2]=4096, [4]=4096, [5]=(u32)camera[0], [6]=(u32)camera[1], [7]=(u32)camera[2], [26]=256}, repeat;
    g_scratch[0] = bank;
    memcpy(g_scratch + 8, ctrl, 32);
    memcpy(g_scratch + 0x140, origin, sizeof origin);
    g_scratch[0x7F] = wall[bank].scene ? 0 : 2;
    memcpy(g_scratch + 0x1C0, &wall[bank].player, 4);
    pc_hook_interp_camera();
    /* another face of the map, outside the picture, that is asked in every pass: the wall itself need not be */
    for (unsigned c = 0; c < 4; ++c) {
        if (c % 3 == 0) pc_hook_interp_tile(beside, beside, NULL, 0, 2, c, 1);
        cut_project((const int[3]){WALL[c][0] - 4000, WALL[c][1], WALL[c][2]}, camera, ctrl, &repeat, false);
    }
    pc_hook_interp_veil(1, 0);
    for (unsigned c = 0; c < 4; ++c) {
        if (c % 3 == 0) pc_hook_interp_tile(face, face, NULL, 0, 2, c, 1);
        cut_point(WALL[c], camera, ctrl, &grid[bank][c]);
    }
    pc_hook_interp_veil(wall[bank].asked, wall[bank].close);
    if (cut) pc_hook_interp_split();
    for (int i = 0; cut && i < 6; ++i) {
        int at[3];
        for (int k = 0; k < 3; ++k) at[k] = (WALL[ends[i][0]][k] + WALL[ends[i][1]][k]) / 2;
        cut_point(at, camera, ctrl, i < 5 ? &grid[bank][4 + i] : &repeat);
    }
    s32 low[2] = {INT32_MAX, INT32_MAX}, high[2] = {INT32_MIN, INT32_MIN};
    for (int c = 0; c < 4; ++c) {
        const s32 at[2] = {(s16)grid[bank][c], (s32)grid[bank][c] >> 16};
        for (int k = 0; k < 2; ++k) {
            if (at[k] < low[k]) low[k] = at[k];
            if (at[k] > high[k]) high[k] = at[k];
        }
    }
    wall[bank].clear = wall[bank].asked && !wall[bank].scene && 272 + camera[2] < wall[bank].player && !(wall[bank].close && 256 + camera[2] >= 385) &&
                        high[0] >= 0x97 && low[0] < 0xAA && high[1] >= 0x79 && low[1] < 0xA0;
    for (int q = 0; q < (cut ? 4 : 1); ++q, p += 9) {
        p[0] = 0x2c808080 | (wall[bank].clear ? 0x02000000 : 0);
        for (int c = 0; c < 4; ++c) {
            u32 *from = &grid[bank][cut ? quads[q][c] : c];
            p[1 + 2*c] = *from;
            pc_hook_precise_copy(&p[1 + 2*c], from);
            p[2 + 2*c] = c == 1 ? 0x010a0000 : 0;
        }
    }
    return cut ? 4 : 1;
}

/* Every pixel is the ground or `want`; the wall is there. */
static void wall_check(const u32 *picture, unsigned scale, u32 want) {
    size_t seen = 0, other = 0;
    for (size_t y = 0; y < 240*(size_t)scale; ++y)
        for (size_t x = 0; x < 320*(size_t)scale; ++x) {
            const u32 is = picture[y*1024*scale + x];
            seen += is == want;
            other += is != want && is != picture[319*scale];
        }
    if (!seen || other) fprintf(stderr, "wall: %zu pixels as they must be, %zu others\n", seen, other);
    assert(!other);
    assert(seen > 500*(size_t)scale*scale);
}

static void walls(unsigned scale, unsigned seed, bool cut, u32 *live, u32 *result) {
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    static const u32 texel[] = {0xa0000000, 0x00000280, 0x00020002, 0x801f801f, 0x801f801f};
    static const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000}, clear[] = {0x02f80000, 0, 0x01000200};
    static u32 packet[2][4*9];
    u32 colour[2] = {0, 0};     /* solid, see-through: of the finished pictures */
    unsigned alone = 0, solid = 0, refused = 0, depth = 0;
    srand(seed);
    gpu_select_gp0(texel, 5);
    play_on();
    copies = 1;
    for (unsigned i = 0; i < 480; ++i) {
        const unsigned bank = i & 1;
        wall[bank].camera[0] = i < 2 ? 170 : 40 + rand() % 220;
        wall[bank].camera[1] = i < 2 ? 120 : 40 + rand() % 150;
        wall[bank].camera[2] = i < 2 ? 0 : rand() % 150;
        wall[bank].player = i < 2 ? 300 : 200 + rand() % 260;
        wall[bank].asked = i == 0 || (i > 1 && rand() % 8);
        wall[bank].close = i > 1 && rand() % 3 == 0;
        wall[bank].scene = i > 1 && rand() % 6 == 0;
        if (i / 40 % 4 == 3) {      /* a stretch round the depth where a wall is no longer near the camera, over the player */
            wall[bank].camera[0] = 180 + rand() % 80;
            wall[bank].camera[1] = 150 + rand() % 40;
            wall[bank].camera[2] = 100 + rand() % 50;
            wall[bank].player = 420 + rand() % 40;
            wall[bank].close = true;
        }
        const unsigned n = wall_scene(bank, cut, packet[bank]);
        flip(pass);
        gpu_select_gp0(env, 6);
        gpu_select_gp0(clear, 3);
        GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);
        gpu_set_prim_sink(sink, NULL);
        for (unsigned q = 0; q < n; ++q) sink(packet[bank] + 9*q, 9, NULL);
        assert(vkback_picture_pixels(live, 0));
        if (i < 2) colour[!i] = live[(size_t)130*scale*1024*scale + (size_t)160*scale];
        if (i == 1) assert(colour[0] && colour[1] && colour[0] != colour[1] && colour[0] != live[319*scale] && colour[1] != live[319*scale]);
        if (i < 2) continue;
        wall_check(live, scale, colour[wall[bank].clear]);
        const double t = (1 + rand() % 7) / 8.0;
        double way[3];
        for (int k = 0; k < 3; ++k) way[k] = (1-t)*wall[!bank].camera[k] + t*wall[bank].camera[k];
        const bool asked = wall[bank].asked && !wall[bank].scene;
        /* a scripted scene asks for no face and does not say where the player was: he is taken to be where he is now */
        const int before = !wall[!bank].scene ? wall[!bank].player : wall[bank].player;
        const int in_front = wall_front(way[2], (1-t)*before + t*wall[bank].player, wall[bank].close);
        const int over = !in_front ? 0 : in_front < 0 ? -1 : wall_over(way);
        assert(pc_between_replay(t));
        assert(gpu_vk_between_pixels(result));
        if (over < 0 && asked && !wall[bank].clear) continue;
        const bool want = wall[bank].clear || (asked && over == 1);
        wall_check(result, scale, colour[want]);
        alone += want && !wall[bank].clear && !wall[!bank].clear;
        solid += asked && !want;
        refused += !asked && over == 1;
        depth += asked && want && !wall_front(wall[bank].camera[2], wall[bank].player, wall[bank].close);
    }
    play_off();
    fprintf(stderr, "wall: see-through only half way=%u solid=%u never or in a scene=%u behind the player in the newest pass=%u\n", alone, solid, refused, depth);
    assert(alone && solid && refused && depth);
}

/* AN OBJECT THAT TURNS SOLID: each of its two faces is see-through or solid at random in each pass, the lower one is not always sent, and
 * sometimes another object is in the same place of memory (which has no pass before). Half way a face is see-through if it is so in the
 * newest picture, or if all the faces that the pass before sent of the same object were. */
static void fade(unsigned scale, unsigned seed, u32 *live, u32 *result) {
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    static const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000}, clear[] = {0x02f80000, 0, 0x01000200};
    u32 colour[2] = {0, 0};     /* solid, see-through: of the finished pictures */
    bool was = false, glass = false;
    unsigned kept = 0, solid = 0, other = 0, mixed = 0, alone = 0;
    srand(seed);
    play_on();
    copies = 1;
    bool one = false;
    for (unsigned i = 0; i < 400; ++i) {
        const unsigned bank = i & 1, at = bank ? 48 : 16, from = bank ? 16 : 48;
        const bool fresh = i > 1 && rand() % 4 == 0, sent[2] = {true, i < 2 || rand() % 3 != 0};
        bool see[2];
        for (int f = 0; f < 2; ++f) see[f] = i < 2 ? i == 1 : rand() % 2 == 0;
        if (fresh) pc_hook_key_take(player, 0);
        build(bank);
        u32 *const face[2] = {quad[bank], body[bank]};
        flip(pass);
        gpu_select_gp0(env, 6);
        gpu_select_gp0(clear, 3);
        GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);
        gpu_set_prim_sink(sink, NULL);
        for (int f = 0; f < 2; ++f) {
            face[f][0] |= see[f] ? 0x02000000u : 0;
            if (sent[f]) sink(face[f], 5, NULL);
        }
        assert(vkback_picture_pixels(live, 0));
        const size_t line = (size_t)12*scale*1024*scale;
        const u32 ground = live[line + 200*scale];
        if (i < 2) colour[i] = live[line + (at + 4)*scale];
        if (i == 1) assert(colour[0] != colour[1] && colour[0] != ground && colour[1] != ground);
        if (i > 1) {
            const double t = (1 + rand() % 3) / 4.0;
            const unsigned place = fresh ? at : from + (unsigned)lround(t * ((double)at - from));
            assert(pc_between_replay(t));
            assert(gpu_vk_between_pixels(result));
            for (int f = 0; f < 2; ++f) {
                const bool want = see[f] || (was && !fresh);
                const size_t row = (size_t)(12 + 16*f)*scale*1024*scale;
                for (size_t x = 0; x < 320*(size_t)scale; ++x) {
                    const bool in = sent[f] && x >= place*(size_t)scale && x < (place + 8)*(size_t)scale;
                    assert(result[row + x] == (in ? colour[want] : ground));
                }
                kept += sent[f] && want && !see[f];
                solid += sent[f] && !want;
                other += sent[f] && was && fresh && !see[f];
                mixed += sent[f] && glass && !fresh && !see[f];
                alone += sent[f] && was && one && !fresh && !see[f];
            }
        }
        was = see[0] && (see[1] || !sent[1]);
        glass = sent[1] && see[0] != see[1];
        one = !sent[1];
    }
    play_off();
    fprintf(stderr, "fade: see-through from the pass before=%u (one face sent %u) solid=%u another object=%u glass and body=%u\n",
            kept, alone, solid, other, mixed);
    assert(kept && solid && other && mixed && alone);
}

static int by_size(const void *a, const void *b) {
    const double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

/* What one in-between picture of the window's path costs, drawing and recording: blocks without and with it by turns (off on on
 * off), so that a clock that rises or falls meets both alike. The time is the median of the pairs' differences. */
static void bench_pairs(unsigned scale) {
    enum { PAIRS = 60, PASSES = 32 };
    static double took[2][PAIRS], differ[PAIRS];
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    u16 pixel;
    copies = 1;
    for (unsigned b = 0; b < 2*PAIRS; ++b) {
        const unsigned pair = b / 2, on = (b ^ pair) & 1;
        double start = 0;
        if (on) play_on();
        for (unsigned i = 0; i < PASSES + 4; ++i) {
            if (i == 4) {
                assert(gpu_vk_read_vram(0, 0, 1, 1, &pixel));
                start = milliseconds();
            }
            build(i & 1);
            flip(pass);
            draw(i & 1);
            if (on && i >= 2) assert(pc_between_replay(0.5));
        }
        assert(gpu_vk_read_vram(0, 0, 1, 1, &pixel));
        took[on][pair] = (milliseconds() - start) / PASSES;
        if (on) play_off();
    }
    for (unsigned i = 0; i < PAIRS; ++i) differ[i] = took[1][i] - took[0][i];
    qsort(differ, PAIRS, sizeof *differ, by_size);
    qsort(took[0], PAIRS, sizeof(double), by_size);
    qsort(took[1], PAIRS, sizeof(double), by_size);
    printf("in-between picture: scale=%u quads=%d pairs=%d passes=%d ms off=%.4f on=%.4f picture=%.4f (10%% %.4f, 90%% %.4f)\n", scale, load, PAIRS,
           PASSES, took[0][PAIRS/2], took[1][PAIRS/2], differ[PAIRS/2], differ[PAIRS/10], differ[PAIRS*9/10]);
}

static float depth_at(const float *depth, unsigned scale, unsigned x, unsigned y) {
    return depth[(size_t)y*scale*1024*scale + x*scale];
}

/* Depth and colour outside the cleared picture: only a copy brings them
 * into the private images, and only a clear can lose them. */
static void mark(void) {
    const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000};
    const u32 packet[] = {0x200000ff, 0x01400258, 0x01400278, 0x01600258};      /* (600,320) (632,320) (600,352) */
    const GpuVkCorner at[] = {{600, 320, 64, 1}, {632, 320, 64, 1}, {600, 352, 64, 1}};
    gpu_select_gp0(env, 6);
    gpu_vk_exact(3, at);
    assert(gpu_vk_gp0(packet, 4) == 1);
}

static u32 hash(u32 h, const u32 *p, size_t bytes) {
    for (size_t i = 0; i < bytes/4; ++i) h = (h ^ p[i])*16777619u;
    return h;
}

/* Random places, depths and rests. The caller compares the printed lines
 * of the same seed with the depth picture off and on. */
static void random_run(unsigned seed, unsigned scale, u32 *pixels, size_t bytes, float *a, float *b) {
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    unsigned size = 1024*scale, rows = 512*scale, ready = 0;
    srand(seed);
    for (unsigned i = 0; i < 20; ++i) {
        if (rand() % 4) {
            drawn_left[i & 1] = rand() % 180;
            drawn_deep[i & 1] = 1 + rand() % 2;
        } else {
            drawn_left[i & 1] = drawn_left[!(i & 1)];
            drawn_deep[i & 1] = drawn_deep[!(i & 1)];
        }
        build(i & 1);
        assert(gpu_vk_read_depth(0, 0, size, rows, a) == depth_on);
        flip(pass);
        assert(gpu_vk_read_depth(0, 0, size, rows, b) == depth_on);
        assert(!depth_on || !memcmp(a, b, bytes));
        u32 h = 0;
        int now = gpu_select_between_ready();
        ready += now;
        if (now) {
            assert(gpu_select_between_pixels(pixels, 0));
            h = hash(h, pixels, bytes);
        }
        assert(gpu_select_between_pixels(pixels, 1));
        printf("pass %u ready %d private %08x live %08x\n", i, now, h, hash(0, pixels, bytes));
        draw(i & 1);
    }
    assert(ready >= 12);
}

/* A checked list: the replay equals the direct draw, and the check leaves
 * the live colour and depth as they were. */
static void checked_list(u32 *before, u32 *after, size_t bytes, float *a, float *b, unsigned scale) {
    GpuSelectListCheck c;
    gpu_select_framelist(1, 1);
    pc_steady_models_pass(1, 0);
    mark();
    gpu_select_gp1(0x05000000u);
    build(1);
    draw(1);
    assert(vkback_picture_pixels(before, 0));
    assert(gpu_vk_read_depth(0, 0, 1024*scale, 512*scale, a) == depth_on);
    gpu_select_gp1(0x05000000u);
    gpu_select_framelist_checks(&c);
    assert(c.checked == 1 && !c.lost && !c.unsure && !c.not_replayable);
    assert(!c.differing);
    assert(vkback_picture_pixels(after, 0) && !memcmp(before, after, bytes));
    assert(gpu_vk_read_depth(0, 0, 1024*scale, 512*scale, b) == depth_on);
    if (depth_on) {
        assert(depth_at(a, scale, 52, 12) == 1.f/256 && depth_at(a, scale, 604, 324) == 1.f/64);
        assert(!memcmp(a, b, bytes));
    }
}

/* A session that compared a frame and went on with Vulkan: the list check
 * draws three semi-transparent triangles again, the report counts three. */
static void counted_once(void) {
    const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000};
    const u32 packet[] = {0x220000ff, 0x01400258, 0x01400278, 0x01600258};
    char why[256] = "", line[512];
    GpuSelectListCheck c;
    int found = 0;
    FILE *f = tmpfile();
    assert(f && !gpu_select_set_mode(GPU_SELECT_SHADOW, 1, why, sizeof why));
    gpu_select_gp1(0x05000000u);
    gpu_select_gp1(0x05000000u);
    assert(!gpu_select_set_mode(GPU_SELECT_VULKAN, 1, why, sizeof why));
    gpu_select_framelist(1, 1);
    gpu_select_gp1(0x05000000u);
    gpu_select_gp0(env, 6);
    for (int i = 0; i < 3; ++i) gpu_select_gp0(packet, 4);
    gpu_select_gp1(0x05000000u);
    gpu_select_framelist_checks(&c);
    assert(c.checked == 1 && !c.differing);
    gpu_select_report(f);
    rewind(f);
    while (fgets(line, sizeof line, f)) {
        if (!strstr(line, "semi-transparency mode 0")) continue;
        fputs(line, stderr);
        found += strstr(line, "seen in 3 commands") != NULL;
    }
    assert(found == 1);
}

int main(int argc, char **argv) {
    assert(argc == 3 || argc == 4);
    depth_on = getenv("MML_VK_DEPTH") && !strcmp(getenv("MML_VK_DEPTH"), "1");
    pc_steady_models_force(getenv("N4_STEADY") != NULL);
    scenario = argv[1];
    unsigned scale = atoi(argv[2]);
    size_t bytes = 1024 * 512 * scale * scale * sizeof(u32);
    u32 *prior = malloc(bytes), *live = malloc(bytes), *result = malloc(bytes);
    float *prior_depth = malloc(bytes), *live_depth = malloc(bytes), *depth = malloc(bytes);
    char why[256] = "";
    gpu_select_reset();
    gpu_select_install();
    assert(!gpu_select_set_mode(GPU_SELECT_VULKAN, 100000, why, sizeof why));
    assert(!gpu_select_set_scale(scale, why, sizeof why));
    fprintf(stderr, "pc_between: device %s\n", gpu_vk_device_name());       /* read by test_pc_between.py, play() */
    if (CASE("changes")) {
        check_changes();
        return 0;
    }
    if (CASE("bench-on") || CASE("bench-off")) {
        bench(scale, CASE("bench-on"));
        return 0;
    }
    if (CASE("ahead")) {
        ahead(scale, live, result, bytes, live_depth, depth);
        return 0;
    }
    if (CASE("edge") || CASE("edge-inside")) {
        edges(scale, CASE("edge-inside"), live, result);
        return 0;
    }
    if (CASE("cut-up") || CASE("cut-map")) {
        cut_map = CASE("cut-map");
        assert(argc == 4);
        cut_up(scale, (unsigned)atoi(argv[3]), live, result);
        return 0;
    }
    if (CASE("wall") || CASE("wall-cut")) {
        assert(argc == 4);
        walls(scale, (unsigned)atoi(argv[3]), CASE("wall-cut"), live, result);
        return 0;
    }
    if (CASE("fade")) {
        assert(argc == 4);
        fade(scale, (unsigned)atoi(argv[3]), live, result);
        return 0;
    }
    if (CASE("bench-pairs")) {
        load = argc == 4 ? atoi(argv[3]) : 0;
        bench_pairs(scale);
        return 0;
    }
    if (CASE("counted")) {
        counted_once();
        return 0;
    }
    if (CASE("check")) {
        checked_list(prior, live, bytes, prior_depth, live_depth, scale);
        return 0;
    }
    if (CASE("motion-first")) {
        /* The motion data first (pc_main.c asks pc_between_answers at its start when MML_VK_VELOCITY=1), then "Frame rate" 60
         * (frame_rate.c): no pictures in between are started beside it and the game goes on at 30. So a picture with the
         * upscaler's shift, depth, motion and mask (features/upscale/jitter.h; each needs the motion data) is never beside a
         * picture in between, and none is shown twice. The renderer's half: tests/vk_jitter.c, between(). */
        assert(pc_between_answers());
        assert(!pc_between_play(true));
        assert(pc_between_answers() && !pc_between_play(false));
        return 0;
    }
    assert(pc_between_enable((CASE("end") || CASE("batch") || CASE("env") || CASE("wrap") || CASE("wrap-random")) ? 1 : CASE("start") ? 0 : 0.5));
    static const PcBetweenListener listen = {told_pass, told_point, told_step};
    const bool told = CASE("stood-kind") || CASE("stood-jump") || !strncmp(scenario, "own-", 4);
    if (told) pc_between_listen(&listen);
    if (CASE("wrap-random")) {
        assert(argc == 4);
        srand(atoi(argv[3]));
    }
    pc_hook_key_reset(1, player);
    pc_steady_models_pass(1, 0);        /* with the depth picture or N4_STEADY: the corners' answers, as in the game */
    mark();
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    flip(pass);
    if (CASE("random")) {
        assert(argc == 4);
        random_run(atoi(argv[3]), scale, result, bytes, prior_depth, live_depth);
        return 0;
    }
    for (unsigned i = 0; i < sizeof led / sizeof *led; ++i)
        if (CASE(led[i].name)) {
            led_before = led[i].before;
            build(0);
            led_before = 0;
            led_step = led[i].step;
            flip(pass);
            draw(0);
        }
    build(0);
    flip(pass);
    draw(0);
    assert(vkback_picture_pixels(prior, 0));
    assert(gpu_vk_read_depth(0, 0, 1024*scale, 512*scale, prior_depth) == depth_on);
    build(1);
    /* the upscaler asks at the end of the pass that placed the camera (pc_main.c on_feature_pass), before the flip takes it over */
    assert(pc_between_camera_reset() == (CASE("placed") || CASE("follow") || CASE("overflow") || CASE("resume") || CASE("aim")));
    pass.skip_scene_draw = CASE("skip");
    pass.camera_reset = CASE("camera");
    if (CASE("half-turn")) pass.yaw = 2048;
    if (CASE("extra")) gpu_select_gp1(0x05000000u);
    if (CASE("scale")) {
        assert(!gpu_select_set_scale(2, why, sizeof why));
        assert(!gpu_select_set_scale(scale, why, sizeof why));
    }
    if (CASE("missing")) {
        pc_between_frame(pass);
        pc_hook_key_frame(0);
    } else flip(pass);
    if (CASE("own-way") || CASE("own-squash")) {
        /* world units: the whole object went 32 to the side; or it stood, and its right corners went 4 */
        int root = CASE("own-way") ? 32 : 0;
        double reach = CASE("own-way") ? 32 : 4;
        fprintf(stderr, "part: %u steps, root %d, reach %g\n", steps, step.root[0], step.reach);
        assert(steps == 1 && step.blended && step.group == 0x80);
        assert(step.root[0] == root && !step.root[1] && !step.root[2] && !step.offset[0] && !step.offset[1] && !step.offset[2]);
        assert(fabs(step.reach - reach) < 0.05);
        assert(fabs(step.turn - (CASE("own-way") ? 0 : 0.5)) < 1e-6);
    }
    if (CASE("own-camera")) {
        fprintf(stderr, "part: %u steps, turn %g\n", steps, step.turn);
        assert(steps == 1 && step.blended && fabs(step.turn) < 1e-6);
        return 0;
    }
    if (!CASE("empty")) draw(1);
    double way[4];      /* of this pass; judged after the picture, so a fault of the picture is named as one */
    memcpy(way, own, sizeof way);
    assert(vkback_picture_pixels(live, 0));
    assert(gpu_vk_read_depth(0, 0, 1024*scale, 512*scale, live_depth) == depth_on);
    if (CASE("loss")) {
        vkback_inject_failure("N4 synthetic loss");
        flip(pass);
        assert(!gpu_select_between_ready());
        return 0;
    }
    GpuVkStats before, after;
    gpu_vk_stats(&before);
    flip(pass);
    gpu_vk_stats(&after);
    if (CASE("batch")) {
        unsigned calls = after.between_draw_calls - before.between_draw_calls;
        fprintf(stderr, "private replay: 130 quads, %u draw calls at %ux\n", calls, scale);
        assert(calls == (scale == 1 ? 1u : 2u));
    }
    assert(vkback_picture_pixels(result, 0) && !memcmp(result, live, bytes));
    if (depth_on) {
        assert(gpu_vk_read_depth(0, 0, 1024*scale, 512*scale, depth));
        assert(!memcmp(depth, live_depth, bytes));      /* live depth after the private draw */
    }
    if (CASE("skip") || CASE("camera") || CASE("placed") || CASE("follow") ||
        CASE("overflow") || CASE("resume") || CASE("aim") || CASE("extra") ||
        CASE("empty") || CASE("overflow-list") || CASE("scale") || CASE("missing") || CASE("half-turn")) {
        assert(!gpu_select_between_ready());
        return 0;
    }
    assert(gpu_select_between_pixels(result, 0));
    assert(gpu_vk_between_depth(0, 0, 1024*scale, 512*scale, depth) == depth_on);
    /* at t = 1 the whole private depth is the live one; before the single places below, which a fault can move too */
    if (depth_on && (CASE("end") || CASE("batch") || CASE("env") || CASE("wrap") || CASE("wrap-random"))) assert(!memcmp(depth, live_depth, bytes));
    if (depth_on) {
        /* the mark came with the copy; a random polygon may lie over it, never over the quad drawn after them */
        if (CASE("wrap-random")) assert(depth_at(depth, scale, 52, 12) == 1.f/256);
        else assert(depth_at(depth, scale, 604, 324) == 1.f/64);
        assert(depth_at(depth, scale, 84, 20) == 0);            /* a quad without a record */
    }
    if (depth_on && CASE("half")) {
        assert(depth_at(depth, scale, 36, 12) == 1.f/256 && depth_at(depth, scale, 52, 12) == 0);
        assert(depth_at(live_depth, scale, 52, 12) == 1.f/256 && depth_at(live_depth, scale, 36, 12) == 0);
    }
    if (depth_on && CASE("start")) assert(!memcmp(depth, prior_depth, bytes));
    if (CASE("wrap")) assert(live[(size_t)128*scale*1024*scale + 210*scale]);
    if (CASE("deep")) {
        /* halfway from 256 to 512; 112/2 = 56 of view x at 384 is pixel 37 */
        if (depth_on) {
            assert(fabsf(depth_at(depth, scale, 40, 8) - 1.f/384) < 1e-7f && depth_at(depth, scale, 50, 6) == 0);
            assert(fabsf(depth_at(live_depth, scale, 50, 6) - 1.f/512) < 1e-7f);
        }
        assert(result[(size_t)8*scale*1024*scale + 40*scale] && !live[(size_t)8*scale*1024*scale + 40*scale]);
        return 0;
    }
    if (CASE("clipped")) {      /* the earlier place has no exact corner; the quad leaves (48,8) all the same */
        assert(live[(size_t)12*scale*1024*scale + 52*scale]);
        assert(!result[(size_t)12*scale*1024*scale + 52*scale]);
        return 0;
    }
    if (CASE("half") || CASE("track") || CASE("reverse") || CASE("root-limit") || CASE("steady-limit") || CASE("steady-like") || POSED ||
        CASE("stood-kind") || CASE("stood-jump") || CASE("stood-new")) {
        unsigned x = CASE("reverse") ? 16 : 48, to = CASE("offset-over") || CASE("turn-over") ? 40 : CASE("stood-carried") ? 24 : 32;
        for (unsigned y = 8*scale; y < 16*scale; ++y) {
            u32 *row = live + y*1024*scale;
            assert(row[x*scale] && !row[to*scale]);
            memcpy(row+to*scale, row+x*scale, 8*scale*sizeof(u32));
            memset(row+x*scale, 0, 8*scale*sizeof(u32));
        }
    }
    assert(!memcmp(result, CASE("start") ? prior : live, bytes));
    for (unsigned i = 0; told && i < 4; ++i) {
        double want = CASE("own-way") ? 32 : CASE("own-squash") && (i & 1) ? 4 : 0;
        fprintf(stderr, "corner %u: own movement %g, wanted %g\n", i, way[i], want);
        assert(fabs(way[i] - want) < 0.05);
    }
    if (CASE("wrap-random")) {
        size_t lit = 0;
        for (size_t y = 0; y < 240*(size_t)scale; ++y)
            for (size_t x = 0; x < 320*(size_t)scale; ++x) lit += live[y*1024*scale + x] != 0;
        printf("lit %zu\n", lit/scale/scale);
    }
    return 0;
}
