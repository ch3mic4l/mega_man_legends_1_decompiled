/* Deterministic presentation-completion clock: uneven game/render work, delay overshoot and a display stall. No game data. */
#include "video.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Uint64 present_start, previous_start;
static Uint64 now = 1000000000ull, present_cost, delay_overshoot;
Uint64 __wrap_SDL_GetTicksNS(void) { return now; }
void __wrap_SDL_DelayNS(Uint64 ns) { now += ns + delay_overshoot; }
bool __real_SDL_RenderPresent(SDL_Renderer *renderer);
bool __wrap_SDL_RenderPresent(SDL_Renderer *renderer) {
    previous_start = present_start;
    present_start = now;
    bool ok = __real_SDL_RenderPresent(renderer);
    now += present_cost;
    return ok;
}

static void test_renderer_stall(PcVideo *video, const u8 *pic, char *err, size_t err_size) {
    Uint64 last = pc_video_timing(video).present_ns;

    /* Measure completion-to-completion gaps after a one-off renderer stall on the odd frame. */
    for (unsigned i = 0; i < 3; i++) {
        now += (i & 1) ? 8000000 : 1000000;
        present_cost = (i == 1) ? 8000000 : 400000;
        assert(pc_video_present(video, pic, 1, 1, err, err_size) == 0);
        PcVideoTiming timing = pc_video_timing(video);
        Uint64 gap = timing.present_ns - last;
        if (i == 2) {
            printf("after 8 ms render: %.3f ms, reanchors=%u\n", gap / 1e6, timing.reanchors);
            fflush(stdout);
        }
        assert(gap >= 15000000);
        last = timing.present_ns;
    }
}

int main(int argc, char **argv) {
    char err[256];
    const u8 pic[3] = {32, 64, 96};
    PcVideo *video;
    PcVideoTiming t;
    Uint64 first, last;

    SDL_setenv_unsafe("SDL_VIDEO_DRIVER", "dummy", 1);
    SDL_setenv_unsafe("SDL_RENDER_DRIVER", "software", 1);
    video = pc_video_open(1, 1, err, sizeof(err));
    if (!video) { fprintf(stderr, "%s\n", err); return 2; }
    pc_video_measure(video);
    assert(pc_video_present(video, pic, 1, 1, err, sizeof(err)) == 0);
    delay_overshoot = 100000;
    if (argc == 2 && strcmp(argv[1], "--renderer-stall") == 0) {
        test_renderer_stall(video, pic, err, sizeof(err));
        pc_video_close(video);
        puts("pc-pacing: PASS (renderer stall)");
        return 0;
    }
    first = last = pc_video_timing(video).present_ns;
    for (unsigned i = 0; i < 8400; i++) {
        now += (i & 1) ? 8000000 : 1000000;
        present_cost = (i & 1) ? 700000 : 400000;
        assert(pc_video_present(video, pic, 1, 1, err, sizeof(err)) == 0);
        t = pc_video_timing(video);
        assert(present_start - previous_start >= 15000000);
        last = t.present_ns;
    }
    /* 8,400 intervals must take 140 s within 0.1%, despite presentation cost and sleep overshoot. */
    assert(last - first >= 139860000000ull && last - first <= 140140000000ull);
    assert(t.reanchors == 0);
    printf("uneven: %.6f Hz, reanchors=%u\n", 8400e9 / (double)(last - first), t.reanchors);
    /* A compositor that takes 3 ms must not bind the 15 ms floor. */
    present_cost = 3000000;
    assert(pc_video_present(video, pic, 1, 1, err, sizeof(err)) == 0);
    first = pc_video_timing(video).present_ns;
    for (unsigned i = 0; i < 8400; i++) {
        now += (i & 1) ? 8000000 : 1000000;
        assert(pc_video_present(video, pic, 1, 1, err, sizeof(err)) == 0);
        assert(present_start - previous_start >= 15000000);
    }
    t = pc_video_timing(video);
    last = t.present_ns;
    printf("slow present: %.6f Hz, reanchors=%u\n", 8400e9 / (double)(last - first), t.reanchors);
    fflush(stdout);
    assert(last - first >= 139860000000ull && last - first <= 140140000000ull);
    assert(t.reanchors == 0);
    present_cost = 288000000;
    assert(pc_video_present(video, pic, 1, 1, err, sizeof(err)) == 0);
    t = pc_video_timing(video);
    assert(t.reanchors == 1);
    last = t.present_ns;
    present_cost = 400000;
    for (unsigned i = 0; i < 16; i++) {
        assert(pc_video_present(video, pic, 1, 1, err, sizeof(err)) == 0);
        t = pc_video_timing(video);
        assert(present_start - previous_start >= 15000000);
        assert(t.reanchors == 1);
        last = t.present_ns;
    }
    pc_video_set_late(video, 40000000);
    assert(pc_video_present(video, pic, 1, 1, err, sizeof(err)) == 0);
    t = pc_video_timing(video);
    assert(t.present_ns - last >= 55000000 && t.reanchors == 2);
    pc_video_close(video);
    puts("pc-pacing: PASS (8400 intervals, uneven work, oversleep, display stall, late hook)");
    return 0;
}
