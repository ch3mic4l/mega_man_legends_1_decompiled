/* The velocity picture through the game's own entries (the projection and key hooks, pc_between_frame at the frame top,
 * the primitive sink DrawOTag uses), on synthetic scenes. Every expected vector is worked out here from the scene's own
 * numbers: where a corner was in the pass before (its world place under that pass's camera, or its object's place then)
 * minus where this pass put it. Depth 256 with H = 256: one world unit is one PS1 pixel, so the earlier places are whole.
 *   pc_motion CASE SCALE [SEED]      MML_VK_VELOCITY=1; N4_STEADY set: the same with exact (sub-pixel) corners */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "runtime.h"
#include "pc_hooks.h"
#include "gpu_vk.h"
#include "gpu_select.h"
#include "gpu_classic.h"
#include "gpu_soft.h"
#include "vk_backend.h"
#include "framelist.h"
#include "record.h"
#include "../src/pc/features/interp/between.h"
#include "../src/pc/features/interp/motion.h"
#include "../src/pc/features/interp/keys.h"
#include "../src/pc/features/steady_models.h"

signed char Game_stage[1], D_800C1B61[1], Effect_sprite_queue_count[4], Shadow_queue_count[4];
static unsigned char player[2 * 0x5F4];
static const char *scenario;
static int exact_on;
static unsigned long compared;
#define CASE(s) (!strcmp(scenario, s))
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)

/* what one pass of a scene shows */
typedef struct {
    int cam[2];         /* the camera's translation (view = world + cam) */
    int turn;           /* 1: the camera is turned about the y axis by COS, SIN (the last pass only) */
    int object;         /* the first keyed part is drawn */
    int at[2];          /* its place */
    int second;         /* the second keyed part is drawn, before the first when `swap` */
    int at2[2];
    int swap;
    int reset;          /* the game placed the camera outright: a cut */
    int twist;          /* the object is turned a hair where it stands */
    int strange;        /* the player's record names a kind without a measured limit */
    int wrapped;        /* the tile's model coordinates do not hold its world place: 1 all four corners, 2 the last only */
} Scene;

/* one corner as this pass drew it and as the pass before must have shown it */
typedef struct {
    double now[2];      /* H * view / depth, unrounded */
    int word[2];        /* the packet's whole pixel */
    double before[2];
} Corner;

typedef struct {
    u32 packet[10];     /* [0] unused tag place, [1] the command */
    Corner c[4];
    unsigned cls;       /* the class this polygon must get */
    int drawn;
} Quad;

enum { COS = 4090, SIN = 215, HUD, TILE, SPLIT, FIRST, SECOND, QUADS };
static Quad quads[2][QUADS];

static void pack_matrix(u32 ctrl[32], const int r[3][3], const int tr[3]) {
    memset(ctrl, 0, 32 * sizeof *ctrl);
    for (unsigned i = 0; i < 9; ++i) ctrl[i/2] |= (u32)(u16)r[i/3][i%3] << (16*(i%2));
    for (unsigned i = 0; i < 3; ++i) ctrl[5+i] = (u32)tr[i];
    ctrl[26] = 256;
}

/* The test's own RTPS: view = R*in/4096 + tr, the quotient 65536*H/depth, the place floor(quotient*IR/65536). */
static Corner project(const u32 ctrl[32], const int r[3][3], const int tr[3], const int in[3], u32 *xy) {
    int64_t view[3], input[3] = {in[0], in[1], in[2]};
    Corner c;
    for (int i = 0; i < 3; ++i) {
        view[i] = (int64_t)tr[i] * 4096;
        for (int j = 0; j < 3; ++j) view[i] += (int64_t)r[i][j] * in[j];
    }
    double depth = view[2] / 4096.0;
    int64_t scale = (int64_t)floor(65536.0 * 256 / floor(depth) + .5);
    int ir1 = (int)(view[0] >> 12), ir2 = (int)(view[1] >> 12);
    c.now[0] = 256 * (view[0] / 4096.0) / depth;
    c.now[1] = 256 * (view[1] / 4096.0) / depth;
    c.word[0] = (int)((scale * ir1) >> 16);
    c.word[1] = (int)((scale * ir2) >> 16);
    CHECK(c.word[0] >= 0 && c.word[0] < 320 && c.word[1] >= 0 && c.word[1] < 240);
    *xy = (u32)c.word[0] | (u32)c.word[1] << 16;
    pc_hook_precise_project(view, scale, ir1, ir2, ctrl, *xy, input, 1);
    pc_hook_precise_store(14, xy, *xy);
    return c;
}

static const int one[3][3] = {{4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}};

static void camera(const Scene *s, int r[3][3], int tr[3]) {
    memcpy(r, one, sizeof one);
    if (s->turn) {
        r[0][0] = r[2][2] = COS;
        r[0][2] = SIN;
        r[2][0] = -SIN;
    }
    tr[0] = s->cam[0];
    tr[1] = s->cam[1];
    tr[2] = 0;
}

/* A wall of the map facing the camera, 8 by 8 at depth 256: world (x + 0/8, y + 0/8, 256). */
static void tile(Quad *q, const Scene *s, const Scene *old, int x, int y, int split) {
    int r[3][3], tr[3];
    u32 ctrl[32];
    short origin[3] = {(short)x, (short)(y + 8), 256};
    signed char face[12];
    camera(s, r, tr);
    pack_matrix(ctrl, r, tr);
    q->drawn = 1;
    q->cls = s->reset ? PC_MOTION_CUT : s->wrapped && !split ? PC_MOTION_UNRESOLVED : PC_MOTION_KNOWN;
    for (int i = 0; i < 4; ++i) {
        face[3*i] = (signed char)((i & 1) * 8);
        face[3*i+1] = (signed char)(i >> 1 ? 0 : 8);
        face[3*i+2] = 0;
    }
    memcpy(g_scratch + 0x140, origin, sizeof origin);
    if (!split) {
        q->packet[1] = 0x28808080;
        for (int i = 0; i < 4; ++i) {
            int w[3] = {x + (i & 1) * 8, y + (i >> 1) * 8, 256};
            int off = s->wrapped == 1 || (s->wrapped == 2 && i == 3);
            int in[3] = {w[0] + (off ? 3 : 0), w[1], w[2]};      /* the model's numbers are off: the record is no world place */
            if (i == 0 || i == 3) pc_hook_interp_tile(q, face, NULL, 0, 0, (unsigned)i, 1);
            q->c[i] = project(ctrl, r, tr, in, &q->packet[2+i]);
            q->c[i].before[0] = w[0] + old->cam[0];
            q->c[i].before[1] = w[1] + old->cam[1];
        }
        return;
    }
    /* The game's split quad (a textured quad whose two diagonal corners were projected, the two others put together from
     * them: PC_HOOK(precise_splice)). Corners are eight bytes apart from packet + 8. */
    q->packet[1] = 0x2d000000;
    q->packet[3] = q->packet[7] = q->packet[9] = 0;
    q->packet[5] = 0x010a0000;
    face[3] = 8;        /* the second projected corner is the opposite one */
    face[4] = 0;
    face[6] = 4;        /* the third is the middle: the game projects three (RTPT) and keeps two (model_tables.c) */
    face[7] = 4;
    for (int k = 0; k < 2; ++k) {
        int i = k * 3;
        int w[3] = {x + (i & 1) * 8, y + (i >> 1) * 8, 256};
        if (k == 0) pc_hook_interp_tile(q, face, NULL, 0, 0, 0, 1);
        q->c[i] = project(ctrl, r, tr, w, &q->packet[2+2*i]);
    }
    {
        /* the third projection takes the tile's last tag: left over, it would mark the next projection (the object's
         * first corner) as a wall corner whose numbers do not fit */
        static u32 middle;
        int w[3] = {x + 4, y + 4, 256};
        (void)project(ctrl, r, tr, w, &middle);
    }
    q->c[1] = q->c[0];
    q->c[1].now[0] = q->c[3].now[0];
    q->c[1].word[0] = q->c[3].word[0];
    q->c[2] = q->c[3];
    q->c[2].now[0] = q->c[0].now[0];
    q->c[2].word[0] = q->c[0].word[0];
    q->packet[4] = (u32)q->c[1].word[0] | (u32)q->c[1].word[1] << 16;
    q->packet[6] = (u32)q->c[2].word[0] | (u32)q->c[2].word[1] << 16;
    pc_hook_precise_splice(q->packet);
    for (int i = 0; i < 4; ++i) {
        q->c[i].before[0] = x + (i & 1) * 8 + old->cam[0];
        q->c[i].before[1] = y + (i >> 1) * 8 + old->cam[1];
    }
}

/* The player's limits, from docs/design-2.0/interpolation.md, "The limits": a step of up to 54 always goes on, one of up to 180 only
 * when it is like the step of the pass before (apart by at most half of the larger one). A part not drawn before went no way. */
static int goes_on(const int *at, const int *was, const int *first) {
    int step = 0, most = 0, apart = 0;
    for (int k = 0; k < 2; ++k) {
        int now = at[k] - was[k], then = first ? was[k] - first[k] : 0;
        if (abs(now) > step) step = abs(now);
        if (abs(then) > most) most = abs(then);
        if (abs(now - then) > apart) apart = abs(now - then);
    }
    if (step > most) most = step;
    return step <= 54 || (step <= 180 && apart * 2 <= most);
}

/* One part of the player's model, 8 by 8 at depth 256, its matrix the camera's with the part's place. */
static void part(Quad *q, const Scene *s, const Scene *old, const Scene *older, unsigned number) {
    const int *at = number ? s->at2 : s->at, *was = number ? old->at2 : old->at;
    int present = number ? old->second : old->object;
    const int *first = !older || !(number ? older->second : older->object) ? NULL : number ? older->at2 : older->at;
    int tr[3] = {at[0] + s->cam[0], at[1] + s->cam[1], 0};
    short root[3] = {(short)at[0], (short)at[1], 0};
    u32 ctrl[32];
    int r[3][3];
    memcpy(r, one, sizeof r);
    if (s->twist) r[0][0] = 4095;
    pack_matrix(ctrl, r, tr);
    player[1] = s->strange ? 0xC0 : 0;     /* group 0xC0: no row in the table of limits; with one, "strange-step" goes red */
    memcpy(player + 20, root, sizeof root);
    memcpy(player + 0x3A8 + number * 8, root, sizeof root);
    pc_hook_key_draw(PC_KEY_PLAYER, player, number, number, 42, ctrl);
    CHECK(pc_interp_key_current());
    q->drawn = 1;
    q->cls = s->reset ? PC_MOTION_CUT : !present ? PC_MOTION_NEW_OBJECT :
             s->strange && (s->twist != old->twist || at[0] != was[0] || at[1] != was[1] || s->cam[0] != old->cam[0] || s->cam[1] != old->cam[1]) ? PC_MOTION_OBJECT_JUMP :
             !goes_on(at, was, first) ? PC_MOTION_OBJECT_JUMP : PC_MOTION_KNOWN;
    q->packet[1] = number ? 0x2800ff00 : 0x28f8f8f8;
    for (int i = 0; i < 4; ++i) {
        int in[3] = {(i & 1) * 8, (i >> 1) * 8, 256};
        q->c[i] = project(ctrl, r, tr, in, &q->packet[2+i]);
        q->c[i].before[0] = was[0] + old->cam[0] + in[0];
        q->c[i].before[1] = was[1] + old->cam[1] + in[1];
    }
    pc_hook_key_end();
}

static void build(unsigned bank, const Scene *s, const Scene *old, const Scene *older) {
    int r[3][3], tr[3];
    u32 ctrl[32];
    Quad *q = quads[bank];
    memset(q, 0, sizeof quads[bank]);
    camera(s, r, tr);
    pack_matrix(ctrl, r, tr);
    g_scratch[0] = (u8)bank;
    g_scratch[0x74] = g_scratch[0x75] = 0;
    memcpy(g_scratch + 8, ctrl, 32);
    pc_hook_interp_camera();
    tile(&q[TILE], s, old, 100, 40, 0);
    if (!s->turn) tile(&q[SPLIT], s, old, 140, 60, 1);
    if (s->second && s->swap) part(&q[SECOND], s, old, older, 1);
    if (s->object) part(&q[FIRST], s, old, older, 0);
    if (s->second && !s->swap) part(&q[SECOND], s, old, older, 1);
    /* a quad nothing projected: the status display */
    q[HUD].drawn = 1;
    q[HUD].cls = PC_MOTION_NO_RECORD;
    q[HUD].packet[1] = 0x28f8f8f8;
    for (int i = 0; i < 4; ++i) {
        q[HUD].c[i].word[0] = 200 + (i & 1) * 8;
        q[HUD].c[i].word[1] = 16 + (i >> 1) * 8;
        q[HUD].packet[2+i] = (u32)q[HUD].c[i].word[0] | (u32)q[HUD].c[i].word[1] << 16;
    }
}

static void flip(const Scene *s) {
    PcInterpPass pass = {.full_clear = true, .vblanks = 2, .camera_reset = s && s->reset};
    pc_between_frame(pass);
    pc_hook_key_frame(0);
    gpu_select_gp1(0x05000000u);
}

static void draw(unsigned bank) {
    const u32 env[] = {0xe1000400, 0xe2000000, 0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000};
    const u32 texel[] = {0xa0000000, 640, 0x00010001, 31};
    const u32 clear[] = {0x02000000, 0, 0x01000200};
    GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);
    CHECK(sink);
    gpu_set_prim_sink(sink, NULL);
    gpu_select_gp0(env, 6);
    gpu_select_gp0(texel, 4);
    gpu_select_gp0(clear, 3);
    for (unsigned i = HUD; i < QUADS; ++i) {
        Quad *q = &quads[bank][i];
        if (q->drawn) sink(q->packet + 1, (q->packet[1] >> 24) == 0x2d ? 9 : 5, NULL);
    }
}

/* The vector the picture must hold at the middle of PS1 pixel (px, py): the three corners' vectors, linear over the
 * triangle as drawn. Whole corners: the earlier whole pixel minus the packet's. Exact corners: the unrounded places. */
static void pixel(const char *what, const Quad *q, unsigned scale) {
    float got[4] = {-1, -1, -1, -1};
    double v[3][2], at[3][2], want[2] = {0, 0};
    int px = q->c[0].word[0] + 2, py = q->c[0].word[1] + 2;
    for (int i = 0; i < 3; ++i) {
        for (int k = 0; k < 2; ++k) {
            /* drawn at the exact place less the half pixel the game's rounding takes off (steady-models.md), above 1x only */
            at[i][k] = exact_on && scale != 1 && q->cls != PC_MOTION_NO_RECORD ? q->c[i].now[k] - .5 : q->c[i].word[k];
            /* at 1x every corner is drawn at its whole pixel, so the vector is the whole pixels' (motion.h: the same kind of place) */
            v[i][k] = exact_on && scale != 1 ? q->c[i].before[k] - q->c[i].now[k] : floor(q->c[i].before[k]) - q->c[i].word[k];
        }
    }
    if (q->cls == PC_MOTION_KNOWN) {
        double ax = at[1][0] - at[0][0], ay = at[1][1] - at[0][1], bx = at[2][0] - at[0][0], by = at[2][1] - at[0][1];
        /* the one drawing pixel read below, sampled at its own whole position as the PS1 samples a pixel (prim.vert) */
        double x = (double)(scale*px + scale/2) / scale - at[0][0], y = (double)(scale*py + scale/2) / scale - at[0][1], det = ax*by - ay*bx;
        double a = (x*by - y*bx) / det, b = (ax*y - ay*x) / det;
        CHECK(det != 0 && a > 0 && b > 0 && a + b < 1);
        for (int k = 0; k < 2; ++k) want[k] = scale * (v[0][k] + a*(v[1][k] - v[0][k]) + b*(v[2][k] - v[0][k]));
    }
    CHECK(gpu_vk_read_velocity(scale*px + scale/2, scale*py + scale/2, 1, 1, got));
    ++compared;
    double slack = (exact_on ? .01 : .002) * scale + fabs(want[0])/512 + fabs(want[1])/512;
    if (!(fabs(got[0] - want[0]) <= slack) || !(fabs(got[1] - want[1]) <= slack) || got[2] != 0 || got[3] != (float)q->cls) {
        fprintf(stderr, "FAIL %s %s %ux%s (%d,%d): got (%g,%g) class %s, expected (%g,%g) class %s\n", scenario, what, scale,
                exact_on ? " exact" : "", px, py, got[0], got[1], pc_motion_class_name((unsigned)got[3]), want[0], want[1],
                pc_motion_class_name(q->cls));
        exit(1);
    }
    printf("%s %s %ux%s: (%g,%g) %s\n", scenario, what, scale, exact_on ? " exact" : "", got[0], got[1], pc_motion_class_name(q->cls));
}

static void nothing(const char *what, unsigned x, unsigned y, unsigned scale) {
    float got[4] = {-1, -1, -1, -1};
    CHECK(gpu_vk_read_velocity(scale*x, scale*y, 1, 1, got));
    if (got[0] != 0 || got[1] != 0 || got[2] != 0 || got[3] != 0) {
        fprintf(stderr, "FAIL %s %s: got (%g,%g) class %g, expected nothing drawn\n", scenario, what, got[0], got[1], got[3]);
        exit(1);
    }
}

/* Play the scenes; check the last one against the one before it. */
static void play(const Scene *s, unsigned count, unsigned scale) {
    static const char *const names[QUADS] = {[HUD] = "status display", [TILE] = "wall", [SPLIT] = "split quad",
                                             [FIRST] = "object", [SECOND] = "second object"};
    static const Scene none;
    PcMotionStats before, after;
    uint64_t want[PC_MOTION_CLASSES] = {0};
    unsigned bank = 0;
    flip(NULL);
    for (unsigned i = 0; i < count; ++i) {
        bank = i & 1;
        build(bank, &s[i], i ? &s[i-1] : &none, i > 1 ? &s[i-2] : NULL);
        flip(&s[i]);
        before = *pc_motion_stats();
        draw(bank);
    }
    after = *pc_motion_stats();
    for (unsigned i = HUD; i < QUADS; ++i) {
        const Quad *q = &quads[bank][i];
        if (!q->drawn) continue;
        pixel(names[i], q, scale);
        want[q->cls]++;
    }
    nothing("beside everything", 300, 200, scale);
    for (unsigned c = 1; c < PC_MOTION_CLASSES; ++c) {
        uint64_t got = after.polygons[0][c] - before.polygons[0][c];
        if (got != want[c]) {
            fprintf(stderr, "FAIL %s count of %s: %llu polygons, expected %llu\n", scenario, pc_motion_class_name(c),
                    (unsigned long long)got, (unsigned long long)want[c]);
            exit(1);
        }
    }
}

int main(int argc, char **argv) {
    char why[256] = "";
    Scene s[4];
    unsigned count = 2;
    if (argc < 3) return 2;
    scenario = argv[1];
    unsigned scale = (unsigned)atoi(argv[2]);
    exact_on = getenv("N4_STEADY") != NULL;
    pc_steady_models_force(exact_on);
    gpu_select_reset();
    gpu_select_install();
    CHECK(!gpu_select_set_mode(GPU_SELECT_VULKAN, 100000, why, sizeof why));
    CHECK(!gpu_select_set_scale(scale, why, sizeof why));
    fprintf(stderr, "pc_motion: device %s\n", gpu_vk_device_name());       /* read by test_pc_motion.py, play() */
    memset(s, 0, sizeof s);
    for (unsigned i = 0; i < 4; ++i) {
        s[i].object = 1;
        s[i].at[0] = 16;
        s[i].at[1] = 8;
        s[i].at2[0] = 40;
        s[i].at2[1] = 100;
    }
    if (CASE("off")) {
        /* not asked for: the same scenes draw, and no picture, callback or count exists */
        float v[4];
        CHECK(!pc_motion_wanted() && !pc_motion_enable() && !pc_motion_on());
        CHECK(pc_between_enable(0.5));
        pc_hook_key_reset(1, player);
        pc_steady_models_pass(1, 0);
        s[1].at[0] = 48;
        flip(NULL);
        build(0, &s[0], &s[0], NULL);
        flip(&s[0]);
        draw(0);
        build(1, &s[1], &s[0], NULL);
        flip(&s[1]);
        draw(1);
        CHECK(!gpu_vk_read_velocity(0, 0, 1, 1, v));
        GpuVkStats st;
        gpu_vk_stats(&st);
        CHECK(st.velocity_draws == 0 && st.motion_refused == 0);
        for (unsigned c = 0; c < PC_MOTION_CLASSES; ++c) CHECK(pc_motion_stats()->polygons[0][c] == 0);
        puts("pc_motion: PASS off");
        return 0;
    }
    CHECK(pc_motion_wanted() && pc_motion_enable() && pc_motion_on());
    CHECK(!pc_between_enable(0.5));     /* the private picture must be asked for first (pc_main.c does) */
    pc_hook_key_reset(1, player);
    pc_steady_models_pass(1, 0);
    if (CASE("still")) {
        /* nothing moved: known, and zero */
    } else if (CASE("object")) {
        s[1].at[0] = 48;                        /* 32 to the right against a still wall: it was 32 to the left */
    } else if (CASE("object-up")) {
        s[1].at[1] = 3;
        s[1].at[0] = 9;
    } else if (CASE("pan")) {
        s[1].cam[0] = -10;                      /* the camera went 10 right and 4 up: everything was 10 right, 4 up of here */
        s[1].cam[1] = 4;
    } else if (CASE("pan-object")) {
        s[1].cam[0] = 7;
        s[1].cam[1] = -3;
        s[1].at[0] = 30;
        s[1].at[1] = 20;
    } else if (CASE("turn")) {
        s[1].turn = 1;
        s[1].object = 0;
    } else if (CASE("two")) {
        /* two parts that moved differently, drawn in the other order in the second pass */
        s[0].second = s[1].second = 1;
        s[1].swap = 1;
        s[1].at[0] = 48;
        s[1].at2[1] = 92;
    } else if (CASE("cut")) {
        s[1].at[0] = 48;
        s[1].cam[0] = 5;
        s[1].reset = 1;
    } else if (CASE("after-cut")) {
        /* the pass after a cut is measured against the cut's own pass */
        count = 3;
        s[1].at[0] = 48;
        s[1].cam[0] = 5;
        s[1].reset = 1;
        s[2] = s[1];
        s[2].reset = 0;
        s[2].at[0] = 53;
        s[2].cam[0] = 3;
    } else if (CASE("appear")) {
        s[0].object = 0;
    } else if (!strncmp(scenario, "strange-", 8)) {
        /* a kind nobody measured: known, and zero, where it stands before a standing camera; else no vector */
        s[0].strange = s[1].strange = 1;
        if (CASE("strange-step")) s[1].at[1]++;
        else if (CASE("strange-pan")) s[1].cam[0] = -1;
        else if (CASE("strange-turn")) s[1].twist = 1;
        else CHECK(CASE("strange-still"));
    } else if (CASE("jump")) {
        s[1].at[0] = 280;
    } else if (CASE("led")) {
        /* 100 a pass, twice: more than a step from rest may be, but it goes on from the one before */
        count = 3;
        s[1].at[0] = 116;
        s[2].at[0] = 216;
    } else if (CASE("from-rest")) {
        /* the same 100 after standing */
        count = 3;
        s[2].at[0] = 116;
    } else if (CASE("wrap")) {
        s[0].wrapped = s[1].wrapped = 1;
        s[1].cam[0] = -10;
    } else if (CASE("mixed")) {
        /* one corner of four without an earlier place: the polygon has none */
        s[0].wrapped = s[1].wrapped = 2;
        s[1].cam[0] = -10;
    } else if (CASE("random")) {
        /* any direction and speed, three passes: the last against the second */
        CHECK(argc == 4);
        srand((unsigned)atoi(argv[3]));
        count = 3;
        for (unsigned i = 0; i < 3; ++i) {
            s[i].second = 1;
            s[i].swap = rand() & 1;
            s[i].cam[0] = rand() % 41 - 20;
            s[i].cam[1] = rand() % 21 - 10;
            s[i].at[0] = 30 + rand() % 40;
            s[i].at[1] = 20 + rand() % 12;
            s[i].at2[0] = 30 + rand() % 200;
            s[i].at2[1] = 120 + rand() % 60;
        }
    } else {
        fprintf(stderr, "pc_motion: no such case: %s\n", scenario);
        return 2;
    }
    play(s, count, scale);
    printf("pc_motion: PASS %s (%lu pixels)\n", scenario, compared);
    return 0;
}
