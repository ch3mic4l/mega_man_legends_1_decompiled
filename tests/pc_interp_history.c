#include "../features/interp/history.h"
#include "runtime.h"
#include "pc_hooks.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef N2_GAME
#include "clock.h"
#include "gamedb.h"
extern GameDB Display_buffers[];
extern u8 Game_work[], D_800C4C48[], Frame_skip_put_env;
extern s32 Frame_prim_bank[], Frame_skip_scene_draw[], Frame_skip_draw_otag[], Camera_position_block[];
extern s16 Camera_view_angles[];
void __real_pc_hook_frame(void);

static unsigned bucket[65536], link_index[PC_HISTORY_POINTS];

static unsigned hash(const PcSample *s) {
    unsigned h = (unsigned)s->face ^ (unsigned)s->model ^ s->corner;
    for (int i = 0; i < 3; i++) h = h*16777619u ^ (unsigned)s->world[i];
    return h % 65536;
}

static bool same(const PcSample *a, const PcSample *b) {
    return a->face == b->face && a->model == b->model && a->corner == b->corner &&
           !memcmp(a->world, b->world, sizeof a->world);
}

static void measure(unsigned frame, const PcHistory *h) {
    const PcHistory *a = pc_history_old();
    unsigned total = 0, found = 0, exact = 0, line = 0;
    unsigned reasons[64] = {0};
    double worst = 0;
    bool moved = a && memcmp(&a->camera.view, &h->camera.view, sizeof h->camera.view);
    memset(bucket, 0, sizeof bucket);
    if (a) for (unsigned i = 0; i < a->count; i++) {
        const PcSample *s = &a->sample[i];
        if (!s->model || !s->stored) continue;
        unsigned k = hash(s);
        link_index[i] = bucket[k];
        bucket[k] = i+1;
    }
    for (unsigned i = 0; i < h->count; i++) {
        const PcSample *s = &h->sample[i];
        if (!s->model || !s->stored) continue;
        total++;
        unsigned j = bucket[hash(s)];
        while (j && !same(s, &a->sample[j-1])) j = link_index[j-1];
        const PcSample *prior = j ? &a->sample[j-1] : NULL;
        PcHistoryResult r = pc_history_resolve(i, j ? j-1 : SIZE_MAX, PC_UNKNOWN_FORM);
        if (r.reason) { reasons[r.reason]++; continue; }
        PcInterpMotion m = r.motion;
        if (m.why == PC_REJECTED) { reasons[10+m.verdict]++; continue; }
        if (m.why != PC_RESOLVED) { reasons[40+m.why]++; continue; }
        assert(m.rule == PC_INTERP_WORLD);
        if (!prior) { reasons[0]++; continue; } /* resolved, unverified */
        found++;
        double d = hypot(m.from.x-prior->point.x, m.from.y-prior->point.y);
        assert(isfinite(d));
        if (!line || d > worst) { worst = d; line = s->line; }
        if (!d && m.from.screen == prior->point.screen) exact++;
    }
    printf("N2 %u %u %u %u %u %u %u %u %u %u %u %.12g %u", frame, h->pass.stage,
           D_800C4C48[0] != 0, moved, h->count, h->matrices, h->lost, h->store_misses,
           total, found, exact, worst, line);
    for (unsigned k = 0; k < 64; k++) if (reasons[k]) printf(" %u=%u", k, reasons[k]);
    puts("");
}

void __wrap_pc_hook_frame(void) {
    static unsigned frame, last;
    static int compare;
    unsigned ticks = pc_clock_vblanks();
    if (!frame) {
        compare = getenv("N2_COMPARE") != NULL;
        if (!pc_history_enable(true)) abort();
        printf("history bytes %zu\n", sizeof(PcHistory));
    } else {
        GameDB *db = &Display_buffers[g_scratch[0] & 1];
        PcInterpPass p = {
            .stage = Game_work[0x50], .area = Game_work[0x51],
            .skip_scene_draw = *Frame_skip_scene_draw, .skip_draw_otag = *Frame_skip_draw_otag,
            .skip_put_env = Frame_skip_put_env, .prim_bank = *Frame_prim_bank, .menu = Game_work[0] != 3,
            .display_24bit = db->disp.isrgb24, .full_clear = db->draw.isbg &&
                db->draw.clip.w == 320 && db->draw.clip.h == 240,
            .eye = {Camera_position_block[0], Camera_position_block[1], Camera_position_block[2]},
            .yaw = Camera_view_angles[1], .pitch = Camera_view_angles[0], .vblanks = ticks-last
        };
        const PcHistory *h = pc_history_finish(p);
        if (compare) measure(frame, h);
#ifdef N7_GAME
        n7_observe(frame, h, D_800C4C48[0] != 0);
#endif
    }
    last = ticks;
    frame++;
    pc_history_begin();
    __real_pc_hook_frame();
}
#else
u8 g_scratch[PS1_SCRATCH_SIZE];
static PcInterpPass play = {.full_clear = true, .vblanks = 2};
static uint32_t ctrl[32] = {[0]=4096, [2]=4096, [4]=4096, [26]=256};

static void start(int x) {
    pc_history_begin();
    ctrl[5] = x;
    memcpy(g_scratch+8, ctrl, 32);
    pc_hook_interp_camera();
}

static void point(int x) {
    int64_t input[] = {0,0,512}, view[] = {4096LL*x,0,4096LL*512};
    pc_hook_precise_project(view, 32768, x, 0, ctrl, x/2, input, 1);
}

/* A face of the map is drawn at x 0..64, then its inner points: the camera moves
 * by 8 between the passes, so each moves as a corner does, a pass before at (x+8)/2. */
static void face(int cell, int inner) {
    static const int8_t corner[12] = {0, 0, 0, 64, 0, 0, 0, 0, 0, 64, 0, 0};
    int16_t at[3] = {cell, 0, 512};
    int x[] = {cell, cell + 64, cell, cell + 64, cell + 32, cell, cell + 64, cell + 32, cell + 32, cell + 64};
    pc_hook_interp_tile(corner, corner, at, 0, 0, 0, 1);
    for (int i = 0; i < 4 + inner; i++) {
        if (i == 3) pc_hook_interp_tile(corner, corner, at, 0, 0, 3, 1);
        if (i == 4) pc_hook_interp_split();
        int64_t input[] = {(int16_t)x[i], 0, 512}, view[] = {4096LL * ((int16_t)x[i] + (int32_t)ctrl[5]), 0, 4096LL * 512};
        pc_hook_precise_project(view, 32768, x[i], 0, ctrl, (view[0] / 4096) / 2.0, input, 1);
    }
}

static void inner_points(void) {
    pc_history_begin();         /* forget the full pass */
    memset(ctrl + 24, 0, 8);
    g_scratch[0x74] = 0;
    start(8);
    face(0, 6);
    pc_history_finish(play);
    start(0);
    face(0, 6);                 /* 0..9: a cut-up face */
    point(32);                  /* 10: no point of the map */
    face(32760, 6);             /* 11..20: its right corners do not fit a halfword */
    face(0, 2);                 /* 21..26: the next face begins before all six came */
    face(0, 0);                 /* 27..30: a whole face */
    const PcHistory *h = pc_history_finish(play);
    assert(h->count == 31);
    for (unsigned i = 0; i < h->count; i++) {
        PcHistoryResult r = pc_history_resolve(i, SIZE_MAX, PC_UNKNOWN_FORM);
        if (i == 10) assert(r.reason == PC_HISTORY_FORM);
        else if (i == 11 || i == 13) assert(r.reason == PC_HISTORY_OK);
        else if (i > 10 && i < 21) assert(r.reason == PC_HISTORY_WRAP);
        else assert(r.reason == PC_HISTORY_OK && r.motion.rule == PC_INTERP_WORLD && r.motion.from.x == r.motion.to.x + 4);
    }
}

int main(void) {
    assert(pc_history_enable(true));
    start(2);
    point(2);
    pc_history_finish(play);
    assert(pc_history_resolve(0, 0, PC_SCALED_WORLD).motion.verdict == PC_INTERP_FIRST);
    start(4);
    point(4);
    ctrl[24] = 65536;
    point(4);
    const PcHistory *h = pc_history_finish(play);
    assert(h->count == 2 && h->matrices == 2 && h->sample[1].point.input[2] == 512);
    PcHistoryResult r = pc_history_resolve(1, 0, PC_SCALED_WORLD);
    assert(r.motion.rule == PC_INTERP_WORLD && r.motion.from.x == 1 && r.motion.to.x == 3);
    assert(pc_history_resolve(2, 0, PC_SCALED_WORLD).reason == PC_HISTORY_MISSING);
    assert(pc_history_resolve(1, 0, PC_SCREEN_RELATIVE).reason == PC_HISTORY_FORM);
    g_scratch[0x74] = 1;
    start(6);
    point(6);
    pc_history_finish(play);
    assert(pc_history_resolve(0, SIZE_MAX, PC_SCALED_WORLD).reason == PC_HISTORY_INTRINSICS);
    assert(pc_history_resolve(0, 0, PC_UNSCALED_WORLD).reason == PC_HISTORY_SCALE);
    start(8);
    pc_hook_interp_camera();
    point(8);
    pc_history_finish(play);
    assert(pc_history_resolve(0, 0, PC_SCALED_WORLD).reason == PC_HISTORY_VIEWS);
    start(10);
    for (unsigned i = 0; i <= PC_HISTORY_POINTS; i++) point(10);
    h = pc_history_finish(play);
    assert(h->count == PC_HISTORY_POINTS && h->lost == 1);
    start(12);
    for (unsigned i = 0; i <= PC_HISTORY_MATRICES; i++) { ctrl[24] = i; point(12); }
    h = pc_history_finish(play);
    assert(h->count == PC_HISTORY_MATRICES && h->lost == 1);
    assert(pc_history_resolve(0, SIZE_MAX, PC_SCALED_WORLD).reason == PC_HISTORY_LOST);
    inner_points();
    pc_history_enable(false);
    pc_hook_interp_camera();
    assert(!pc_history_finish(play) && !pc_history_old() && !pc_precise_enabled);
    printf("history bytes %zu\n", sizeof(PcHistory));
}
#endif
