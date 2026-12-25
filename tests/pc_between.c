/* A white 8x8 quad moves 32 pixels on black. At depth H one
 * unit is one pixel, so the middle picture begins at pixel 32. */
#include <assert.h>
#include <time.h>
#include "gpu_vk.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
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

signed char Game_stage[1], D_800C1B61[1], Effect_sprite_queue_count[4], Shadow_queue_count[4];
static unsigned char player[2 * 0x5F4];
static u32 quad[2][5];
static const char *scenario;
#define CASE(s) (!strcmp(scenario, s))

static void build(unsigned bank) {
    u32 *p = quad[bank];
    u32 ctrl[32] = {[0]=4096, [2]=4096, [4]=4096, [26]=256};
    int left = (bank ^ CASE("reverse")) ? 48 : 16;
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
    ctrl[5] = left;
    short root = bank && CASE("jump") ? 500 : left;
    short origin = left;
    if (bank && (CASE("root-limit") || CASE("root-over")))
        root = origin = 16 + 216 + CASE("root-over");
    if (bank && (CASE("offset-limit") || CASE("offset-over")))
        origin = root + 192 + CASE("offset-over");
    memcpy(player + 20, &root, 2);
    memcpy(player + 936, &origin, 2);
    if (bank && CASE("reuse")) pc_hook_key_take(player, 0);
    pc_hook_key_draw(PC_KEY_PLAYER, player, bank && CASE("part"), 0, bank && CASE("model") ? 43 : 42, ctrl);
    if (pc_between_recording) assert(pc_interp_key_current());
    p[0] = 0x28f8f8f8;
    for (int i = 0; i < 4; ++i) {
        int x = left + (i & 1)*8, y = 8 + (i >> 1)*8;
        int64_t view[] = {x*4096, y*4096, 256*4096}, input[] = {x-left, y, 256};
        p[i+1] = (y << 16) | x;
        if (pc_precise_enabled) pc_hook_precise_project(view, 65536, x, y, ctrl, p[i+1], input, 1);
        if (pc_precise_enabled) pc_hook_precise_store(14, p+i+1, p[i+1]);
    }
    pc_hook_key_end();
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

int main(int argc, char **argv) {
    assert(argc == 3);
    scenario = argv[1];
    unsigned scale = atoi(argv[2]);
    size_t bytes = 1024 * 512 * scale * scale * sizeof(u32);
    u32 *prior = malloc(bytes), *live = malloc(bytes), *result = malloc(bytes);
    char why[256] = "";
    gpu_select_reset();
    gpu_select_install();
    assert(!gpu_select_set_mode(GPU_SELECT_VULKAN, 100000, why, sizeof why));
    assert(!gpu_select_set_scale(scale, why, sizeof why));
    if (CASE("changes")) {
        check_changes();
        return 0;
    }
    if (CASE("bench-on") || CASE("bench-off")) {
        bench(scale, CASE("bench-on"));
        return 0;
    }
    assert(pc_between_enable((CASE("end") || CASE("batch") || CASE("env")) ? 1 : CASE("start") ? 0 : 0.5));
    pc_hook_key_reset(1, player);
    PcInterpPass pass = {.full_clear=true, .vblanks=2};
    flip(pass);
    build(0);
    flip(pass);
    draw(0);
    assert(vkback_picture_pixels(prior, 0));
    build(1);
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
    if (!CASE("empty")) draw(1);
    assert(vkback_picture_pixels(live, 0));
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
    if (CASE("skip") || CASE("camera") || CASE("placed") || CASE("follow") ||
        CASE("overflow") || CASE("resume") || CASE("aim") || CASE("extra") ||
        CASE("empty") || CASE("overflow-list") || CASE("scale") || CASE("missing") || CASE("half-turn")) {
        assert(!gpu_select_between_ready());
        return 0;
    }
    assert(gpu_select_between_pixels(result, 0));
    if (CASE("half") || CASE("track") || CASE("reverse") || CASE("root-limit") || CASE("offset-limit")) {
        unsigned x = CASE("reverse") ? 16 : 48;
        for (unsigned y = 8*scale; y < 16*scale; ++y) {
            u32 *row = live + y*1024*scale;
            assert(row[x*scale] && !row[32*scale]);
            memcpy(row+32*scale, row+x*scale, 8*scale*sizeof(u32));
            memset(row+x*scale, 0, 8*scale*sizeof(u32));
        }
    }
    assert(!memcmp(result, CASE("start") ? prior : live, bytes));
    return 0;
}
