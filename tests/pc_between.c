/* A white 8x8 quad moves 32 pixels on black. At depth H one
 * unit is one pixel, so the middle picture begins at pixel 32. */
#include <assert.h>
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
    int left = bank ? 48 : 16;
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
    memcpy(player + 20, &root, 2);
    memcpy(player + 936, &left, 2);
    pc_hook_key_draw(PC_KEY_PLAYER, player, 0, 0, bank && CASE("model") ? 43 : 42, ctrl);
    assert(pc_interp_key_current());
    p[0] = 0x28f8f8f8;
    for (int i = 0; i < 4; ++i) {
        int x = left + (i & 1)*8, y = 8 + (i >> 1)*8;
        int64_t view[] = {x*4096, y*4096, 256*4096}, input[] = {x-left, y, 256};
        p[i+1] = (y << 16) | x;
        pc_hook_precise_project(view, 65536, x, y, ctrl, p[i+1], input, 1);
        pc_hook_precise_store(14, p+i+1, p[i+1]);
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
    if (quad[bank][0]) sink(quad[bank], 5, NULL);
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
    assert(pc_between_enable(CASE("end") ? 1 : CASE("start") ? 0 : 0.5));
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
    flip(pass);
    draw(1);
    assert(vkback_picture_pixels(live, 0));
    flip(pass);
    assert(vkback_picture_pixels(result, 0) && !memcmp(result, live, bytes));
    if (CASE("skip") || CASE("camera") || CASE("placed") || CASE("follow") ||
        CASE("overflow") || CASE("resume") || CASE("aim")) {
        assert(!gpu_select_between_ready());
        return 0;
    }
    assert(gpu_select_between_pixels(result));
    if (CASE("half") || CASE("track")) {
        for (unsigned y = 8*scale; y < 16*scale; ++y) {
            u32 *row = live + y*1024*scale;
            assert(row[48*scale] && !row[32*scale]);
            memcpy(row+32*scale, row+48*scale, 8*scale*sizeof(u32));
            memset(row+48*scale, 0, 8*scale*sizeof(u32));
        }
    }
    assert(!memcmp(result, CASE("start") ? prior : live, bytes));
    return 0;
}
