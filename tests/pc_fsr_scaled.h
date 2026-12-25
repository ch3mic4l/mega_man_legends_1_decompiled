#include "../src/pc/gpu/gpu_select.h"

/* Direct samples, through the same area handoff as frontend.c. The RGB fallback is
 * deliberately black for the AMD case, so using it cannot satisfy the comparison. */
static const u8 *sample(PcVideo *v, u32 scale, u32 *w, u32 *h) {
    const PcVideoArea at = {16, 8, 0};
    const u8 *out;

    if (scale) pc_video_set_area(v, &at);
    present(v, 8, 6);
    out = pc_video_shown(v, w, h);
    CHECK(out && *w && *h && vkpresent_test_current() && pc_video_direct(v) == scale,
          "source %u wanted %u", pc_video_direct(v), scale);
    return out;
}

static void mode(GpuSelectMode want) {
    CHECK(gpu_select_set_mode(want, 1, err, sizeof(err)) == 0 && gpu_select_mode() == want, "%s", err);
}

static void scale_to(u32 n) {
    CHECK(gpu_select_set_scale(n, err, sizeof(err)) == 0, "%s", err);
}

static void upscale(int on) {
    CHECK(pc_option_set(PC_OPT_UPSCALER, on) == 0 && pc_option(PC_OPT_UPSCALER) == on, "upscaler %d", on);
}

static void direct_vectors(PcVideo *v) {
    FILE *file = fopen("direct.out", "wb");
    u16 words[48];
    u32 n, i, c, w, h;
    const u8 *out;

    CHECK(file, "output");
    for (i = 0; i < 48; i++) {
        words[i] = 0;
        for (c = 0; c < 3; c++) words[i] |= ((i%8 * 7 + i/8 * 11 + c * 13) & 31) << (5*c);
    }
    CHECK(SDL_SetWindowSize(window(), 37, 29) && SDL_SyncWindow(window()), "%s", SDL_GetError());
    for (n = 1; n <= 8; n++) {
        scale_to(n);
        CHECK(gpu_select_write_rect(16, 8, 8, 6, words), "upload");
        for (int on = 0; on <= 1; on++) {
            upscale(on);
            out = sample(v, n, &w, &h);
            CHECK(w == 37 && h == 29 && fwrite(out, 4, w*h, file) == w*h, "scale %u %ux%u", n, w, h);
        }
    }
    CHECK(!fclose(file), "direct output");
}

static void overlay_pair(PcVideo *v) {
    static PcOverlay overlay;
    const PcOverlayPlace place = {PC_OVERLAY_CENTRE, 0, 0};
    const PcOverlayColor red = {255, 0, 0, 255};
    const u16 black[48] = {0};
    u32 w, h, i, n;
    u8 *copy;
    const u8 *out;

    pc_overlay_clear(&overlay, NULL);
    pc_overlay_box(&overlay, place, 0.23f, 0.013f, 0, red);
    pc_overlay_box(&overlay, place, 0.013f, 0.23f, 0, red);
    CHECK(overlay.count == 2, "cross");
    CHECK(SDL_SetWindowSize(window(), 511, 357) && SDL_SyncWindow(window()), "%s", SDL_GetError());
    pc_video_set_overlay(v, &overlay);
    for (n = 1; n <= 8; n *= 2) {
        scale_to(n);
        CHECK(gpu_select_write_rect(16, 8, 8, 6, black), "black");
        upscale(0);
        out = sample(v, n, &w, &h);
        CHECK(w == 511 && h == 357, "size");
        copy = malloc(w*h*4);
        CHECK(copy, "copy");
        memcpy(copy, out, w*h*4);
        for (i = 0; i < w*h && !copy[4*i]; i++) {}
        CHECK(i < w*h, "empty cross");
        upscale(1);
        out = sample(v, n, &w, &h);
        CHECK(w == 511 && h == 357 && !memcmp(copy, out, w*h*4), "filtered overlay scale %u", n);
        free(copy);
    }
    pc_video_set_overlay(v, NULL);
}

/* Five operations in shuffled order twice per seed. Every transition gets a
 * different flat picture. Use 8 of 31 (66 of 255) so the approximate RCAS reciprocal still rounds
 * back to the same byte at the black border. */
static void switches(PcVideo *v, u32 seed) {
    u32 state = seed, scale = 1, w, h, last = 0;
    int vk = 1, full = 0, on = 0;
    u16 words[48];

    scale_to(scale);
    upscale(on);
    for (int round = 0; round < 2; round++) {
        int op[5] = {0,1,2,3,4};
        for (int left = 5; left; left--) {
            state = state * 1664525u + 1013904223u;
            int pick = (state >> 12) % left, which = op[pick];
            u32 color = (last + 1 + state%2) % 3;
            const u8 *out;

            op[pick] = op[left-1];
            switch (which) {
            case 0: vk ^= 1; mode(vk ? GPU_SELECT_VULKAN : GPU_SELECT_SOFT); break;
            case 1: scale = 1 + (scale + (state>>8)%7) % 8; scale_to(scale); break;
            case 2: on ^= 1; upscale(on); break;
            case 3: CHECK(SDL_SetWindowSize(window(), 240 + state%333, 192 + state%193), "resize"); break;
            case 4:
                full ^= 1;
                CHECK(pc_video_set_fullscreen(v, full, err, sizeof(err)) == 0, "%s", err);
                break;
            }
            CHECK(SDL_SyncWindow(window()), "%s", SDL_GetError());
            CHECK(!!(SDL_GetWindowFlags(window()) & SDL_WINDOW_FULLSCREEN) == full, "seed %u full %d", seed, full);
            for (int i = 0; i < 48; i++) {
                words[i] = 8u << (5*color);
                memset(pic+i*3, 0, 3);
                pic[i*3+color] = 66;
            }
            CHECK(gpu_select_write_rect(16, 8, 8, 6, words), "upload");
            out = sample(v, vk ? scale : 0, &w, &h);
            for (u32 i = 0; i < w*h; i++) {
                CHECK(!memcmp(out+4*i, pic, 3), "stale seed %u step %d pixel %u RGB %u %u %u wanted channel %u",
                      seed, round*5+6-left, i, out[4*i], out[4*i+1], out[4*i+2], color);
            }
            last = color;
        }
    }
}

static void case_scaled(void) {
    PcVideo *v;

    pc_option_start();
    gpu_select_reset();
    mode(GPU_SELECT_VULKAN);
    pc_video_prefer_vulkan(1);
    pc_video_keep_shown(1);
    v = open_window(PC_USER_FIT_STRETCH, PC_USER_FILTER_NEAREST);
    direct_vectors(v);
    overlay_pair(v);
    for (u32 i = 0; i < 20; i++) switches(v, 20701+i);
    mode(GPU_SELECT_SOFT);
    pc_video_close(v);
    puts("direct scales 1..8, overlay, seeds 20701..20720 PASS");
}

/* The same scaled VRAM and swapchain in both cases, with no capture or game pacing. */
static void case_cost(void) {
    static u16 words[320*240];
    const PcVideoArea at = {0, 0, 0};
    PcVideo *v;

    pc_option_start();
    gpu_select_reset();
    mode(GPU_SELECT_VULKAN);
    scale_to(4);
    pc_video_prefer_vulkan(1);
    v = open_window(PC_USER_FIT_STRETCH, PC_USER_FILTER_NEAREST);
    CHECK(SDL_SetWindowSize(window(), 1920, 1440) && SDL_SyncWindow(window()), "%s", SDL_GetError());
    for (u32 i = 0; i < 320*240; i++) words[i] = (u16)(i*17011u);
    CHECK(gpu_select_write_rect(0, 0, 320, 240, words), "cost upload");
    for (int run = 0; run < 6; run++) {
        Uint64 begin = 0;
        upscale(run%2);
        for (int i = -5; i < 40; i++) {
            if (!i) begin = SDL_GetTicksNS();
            pc_video_set_area(v, &at);
            present(v, 320, 240);
            CHECK(pc_video_direct(v) == 4, "fallback");
        }
        printf("cost %d %.6f ms/frame\n", run%2, (SDL_GetTicksNS()-begin)/4e7);
    }
    mode(GPU_SELECT_SOFT);
    pc_video_close(v);
}
