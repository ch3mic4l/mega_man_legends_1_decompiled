/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, scratchpad offsets, grid geometry and expected values derived by hand. */
/* Equivalence test of the FUNCTIONAL `Actor_try_ledge_step` (src/main/actor_actions.c): the ledge step of an actor record (stage rung of `build/pc/fncov/default.json`;
 * the first of Actor_action_choose_jump_followup's three asm helpers). The asm is read from Actor_try_ledge_step.s of the matching build's split. R is the record in `ps1ram`:
 *
 *   - the 8 bytes R+0x14..0x1B are copied to a probe point b2 on the stack and from there to b1 (two 8-byte copies, each loaded before the stores);
 *   - R+0x74 (signed byte) zero, or the halfword R+0x46 not above 0: return 0; y = the halfword R+0x16; V = the word R+0x78 (a PS1 address of six halfwords);
 *     Record_height_probe(R) (real: the ceiling over the record's point) - 0x30 - the halfword V+0xA below y: return 0;
 *   - dist = Map_wall_probe_actor(R) (real: the wall probe Map_wall_probe in the direction its own angle rule gives, the callee chain real); dir = (the halfword R+0x56 minus
 *     the halfword R+0x116 + 0x200) >> 10 (arithmetic; the asm uses R+0x116 whatever the actor's class: Map_wall_probe_actor leaves it out for the classes of
 *     Pool_class_of_id other than 0, so the two can disagree), turn = dir & 3;
 *   - dir odd: dist -= the halfword S+0xC0; b1.z += V+4, b2.z += V+6, the step is (dist, 0); dir & 2: b1.x = b2.x = b2.x + 1 + (V+2 + dist), else b2.x - 1 + (V+0 + dist);
 *     dir even: dist -= the halfword S+0xC4; b1.x += V+0, b2.x += V+2, the step is (0, dist); dir & 2: b1.z = b2.z = b2.z + 1 + (V+6 + dist), else b2.z - 1 + (V+4 + dist)
 *     (all halfword sums wrap);
 *   - |dist| >= 0x41: return 0; both probes' heights -= 0x98 (halfwords), floor = Map_probe_floor(b1, 0, 0, R+1), Map_probe_floor(b2, 0, 0, R+1) must give the same
 *     answer, which must lie strictly between y - 0x98 and y - 0x68, else return 0;
 *   - the success: R+0x14 += step.x, R+0x16 = floor + 0x98, the word R+0x20 = (floor + 0x98) << 16, R+0x56 = turn << 10, R+0x116 = 0, R+0x112 = 0, R+0x18 += step.z,
 *     Camera_replace_queued_command(Camera_ledge_command) (real: the ring Camera_command_head, Camera_command_count, Camera_command_addresses holds the record's address), R+9 = 0xD, R+0xA = turn << 8, return 1.
 *
 * Two independent expectations: (1) the truth table `fixtures` (literal scenes whose answers are derived by hand from the callees' descriptions: the wall box
 * [-20, 20] x [-40, -10] behind the actor for dir 0 and the three turned walls, parts whose bottom lies 0x18 above the probes' height, the boundaries of every
 * test: the angle's sectors, HP, the ceiling, |dist| 0x40 / 0x41, the floor window y - 0x98 / y - 0x68, differing floors, the class and the 0x116 rule) with the expected
 * answer, the steps and the floor, from which `build_want` derives the complete expected image: the record's 0x180 bytes, the ring words, the scratchpad window, the initial snapshot plus only the
 * changes the description above lists, every other byte unchanged; (2) `model()`, the asm's code with its own registers (s1 the record, s0 y then the floor, s2 the turn, a1
 * the distance, the stack words sp+0x10.. as the asm lays them out) over the bytes of `ps1ram` and the scratchpad, calling the same real chain, run on the same input
 * before the C: the result, the record, the ring and the whole scratchpad window 0x30..0x13F. For every fixture row the model must equal the literal row and image, and
 * the C too. The scratchpad window 0x30..0x13F is part of the literal image, built by `want_scratch` from the initial window and the row's literal data alone (no production
 * callee and no model runs to make expected bytes): the probes' effects are listed byte by byte in that function's comment (the last probe's point 0xC0..0xC7 from the row's
 * fields and literal step, the vector words 0x124..0x12F, and, from the hand-derived table `sc_lit`, the cell list 0x118, the trimmed box 0xF0..0xFC and the marker 0xFE), every
 * other byte unchanged. The collateral-store control (`fi_control`) applies one stray store to both results of every fixture row, over the whole image and again over the
 * scratchpad window: the literal image must reject it; the
 * model-only control (`model_controls`): every row through the actual row runner with each of several deliberately wrong models must be rejected. Random cases (seeded):
 * half are scenes built around a wall of the direction (the two probes inside it, a bottom within the window, a ceiling that passes or fails by one), half wild (random
 * tiles, boxes and parts), every field random in its range, the angle and the 0x116 offset agreeing in 70% of the cases and not in the rest. Named paths are counted and
 * asserted. The random domain: box extents are 16..80 before the window halfwords (each -4..4) take at most 8 off, so Map_part_slope_height never divides by zero; positions
 * within +-0x3F0. What no scene can show: none of the paths is unreachable; the `-0x7FFF` start of the wall probe needs a part to run for the dist test to fail
 * by magnitude (covered by the fixtures with a skipped part). */
#include "functest.h"
#include "fullimg.h"
#include "trigscene.h"

#include "psyq/libgte.h"
#include "r4.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s32 Actor_try_ledge_step(u8 *rec);
s32 Record_height_probe(u8 *rec);
s32 Map_wall_probe(u8 *pos, s32 *vec, s32 dir, u32 cls);
s32 Map_wall_probe_actor(u8 *rec);
s32 Map_probe_floor(u8 *pos, s32 *vec, s32 dy, u32 cls);
void Camera_replace_queued_command(s32 command_address);
s32 Pool_class_of_id(u32 id);
s32 Map_clip_box(s16 *box, s32 unused_type);
s32 Map_clip_wall_right_top(s16 *box, s32 type);
s32 Map_clip_wall_left_top(s16 *box, s32 type);
s32 Map_clip_wall_right_bottom(s16 *box, s32 type);
s32 Map_clip_wall_left_bottom(s16 *box, s32 type);
s32 Map_clip_diamond(s16 *box);
s32 Map_clip_octagon(s16 *box);

#define REC 0x00124000u
#define REC_LEN 0x180u
#define RING_HEAD 0x00097D6Cu /* Camera_command_head, Camera_command_count follow */
#define RING_BUF 0x0009869Cu  /* Camera_command_addresses: 8 words */
#define RING_ADDR (PS1_KSEG0_BASE + 0x97D9Cu) /* Camera_ledge_command, what the success queues */
#define SP_LO 0x30u
#define SP_LEN 0x110u
#define SC_OFF (REC_LEN + 8u + 32u) /* the scratchpad window follows the record and the ring in the image */
#define IMG_LEN (SC_OFF + SP_LEN)
#define ORG 62

static u32 rng_state = 0x40818u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static u32 rd16u(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}
static s32 rd16s(const u8 *p) {
    s16 v;

    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static void wr32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}
static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}

typedef struct {
    int exit_flag, exit_hp, exit_ceil, exit_dist, exit_floors, exit_hi, exit_lo, success, odd, dir2, mism;
} Stat;
static int model_wrong;

/* the asm, with its registers: s1 the record, the stack as the asm lays it out (b1 at sp+0x10, b2 at sp+0x18, the step at sp+0x20 / sp+0x24) */
static s32 model(u8 *s1, Stat *st) {
    u8 sp[0x30];
    s32 s0, s2, a1, a2, v0, v1;
    u32 vec;
    u8 *V;
    u8 *sc = g_scratch;
    u32 w0, w1;

    /* PS1-layout: actor */
    memcpy(&w0, s1 + 0x14, 4);
    /* PS1-layout: actor */
    memcpy(&w1, s1 + 0x18, 4);
    memcpy(sp + 0x18, &w0, 4);
    memcpy(sp + 0x1C, &w1, 4);
    memcpy(&w0, sp + 0x18, 4);
    memcpy(&w1, sp + 0x1C, 4);
    memcpy(sp + 0x10, &w0, 4);
    memcpy(sp + 0x14, &w1, 4);
    /* PS1-layout: actor */
    if ((s8)s1[0x74] == 0) {
        st->exit_flag++;
        return 0;
    }
    /* PS1-layout: actor */
    if (model_wrong == 7 ? rd16s(s1 + 0x46) < 0 : rd16s(s1 + 0x46) <= 0) {
        st->exit_hp++;
        return 0;
    }
    /* PS1-layout: actor */
    s0 = rd16s(s1 + 0x16);
    v0 = Record_height_probe(s1);
    /* PS1-layout: actor */
    vec = rd32(s1 + 0x78);
    V = at(vec);
    /* PS1-layout: box */
    v1 = model_wrong == 9 ? 0 : rd16s(V + 0xA);
    v0 = v0 - 0x30;
    v0 = v0 - v1;
    if (model_wrong == 8 ? v0 <= s0 : v0 < s0) {
        st->exit_ceil++;
        return 0;
    }
    v0 = Map_wall_probe_actor(s1);
    /* PS1-layout: actor */
    v1 = rd16s(s1 + 0x56);
    {
        /* PS1-layout: actor */
        s32 a0 = model_wrong == 5 ? 0 : rd16s(s1 + 0x116);

        a1 = v0;
        v1 = v1 - a0;
    }
    v1 = v1 + (model_wrong == 1 ? 0x1FF : 0x200);
    a2 = v1 >> 10;
    s2 = a2 & 3;
    if ((a2 & 1) != 0) {
        /* PS1-layout: scratchpad */
        s32 a0 = rd16s(sc + 0xC0);

        st->odd++;
        /* PS1-layout: actor, box, frame */
        wr16(sp, 0x14, rd16u(sp + 0x14) + rd16u(at(rd32(s1 + 0x78)) + 4));
        a1 = a1 - a0;
        wr16(sp, model_wrong == 3 ? 0x24 : 0x20, (u32)a1);
        wr16(sp, model_wrong == 3 ? 0x20 : 0x24, 0);
        /* PS1-layout: actor, box, frame */
        wr16(sp, 0x1C, rd16u(sp + 0x1C) + rd16u(at(rd32(s1 + 0x78)) + 6));
        if ((a2 & 2) != 0) {
            st->dir2++;
            v1 = (s32)rd16u(sp + 0x18) + 1;
            /* PS1-layout: actor, box */
            v0 = (s32)rd16u(at(rd32(s1 + 0x78)) + 2);
        } else {
            v1 = (s32)rd16u(sp + 0x18) - 1;
            /* PS1-layout: actor, box */
            v0 = (s32)rd16u(at(rd32(s1 + 0x78)) + 0);
        }
        v0 = v0 + a1;
        v1 = v1 + v0;
        wr16(sp, 0x18, (u32)v1);
        wr16(sp, 0x10, (u32)v1);
    } else {
        /* PS1-layout: scratchpad */
        s32 a0 = rd16s(sc + 0xC4);

        /* PS1-layout: actor, box, frame */
        wr16(sp, 0x10, rd16u(sp + 0x10) + rd16u(at(rd32(s1 + 0x78)) + 0));
        a1 = a1 - a0;
        /* PS1-layout: actor, box, frame */
        wr16(sp, 0x18, rd16u(sp + 0x18) + rd16u(at(rd32(s1 + 0x78)) + 2));
        wr16(sp, 0x20, 0);
        wr16(sp, 0x24, (u32)a1);
        if ((a2 & 2) != 0) {
            st->dir2++;
            v1 = (s32)rd16u(sp + 0x1C) + 1;
            /* PS1-layout: actor, box */
            v0 = (s32)rd16u(at(rd32(s1 + 0x78)) + 6);
        } else {
            v1 = (s32)rd16u(sp + 0x1C) - 1;
            /* PS1-layout: actor, box */
            v0 = (s32)rd16u(at(rd32(s1 + 0x78)) + 4);
        }
        v0 = v0 + a1;
        v1 = v1 + v0;
        wr16(sp, 0x1C, (u32)v1);
        wr16(sp, 0x14, (u32)v1);
    }
    v0 = a1 >= 0 ? a1 : -a1;
    if (!(v0 < (model_wrong == 6 ? 0x40 : 0x41))) {
        st->exit_dist++;
        return 0;
    }
    wr16(sp, 0x12, rd16u(sp + 0x12) - 0x98);
    wr16(sp, 0x1A, rd16u(sp + 0x1A) - 0x98);
    /* PS1-layout: actor, frame */
    v0 = Map_probe_floor(sp + 0x10, 0, 0, s1[1]);
    s0 = v0;
    /* PS1-layout: actor, frame */
    v0 = Map_probe_floor(sp + 0x18, 0, 0, s1[1]);
    if (model_wrong != 2 && s0 != v0) {
        st->exit_floors++;
        return 0;
    }
    /* PS1-layout: actor */
    v1 = rd16s(s1 + 0x16);
    v0 = v1 - 0x68;
    if (!(model_wrong == 4 ? s0 <= v0 : s0 < v0)) {
        st->exit_hi++;
        return 0;
    }
    v0 = v1 - 0x98;
    if (!(v0 < s0)) {
        st->exit_lo++;
        return 0;
    }
    /* PS1-layout: actor */
    v0 = (s32)rd16u(s1 + 0x14);
    v1 = (s32)rd16u(sp + 0x20);
    wr16(s1, 0x14, (u32)(v0 + v1));
    {
        s32 a1b = (s32)rd16u(sp + 0x24);
        /* PS1-layout: actor */
        s32 v1b = (s32)rd16u(s1 + 0x18);

        v0 = s0 + 0x98;
        wr16(s1, 0x16, (u32)v0);
        wr32(s1, 0x20, (u32)v0 << 16);
        wr16(s1, 0x56, (u32)s2 << 10);
        wr16(s1, 0x116, 0);
        /* PS1-layout: actor */
        s1[0x112] = 0;
        v1b = v1b + a1b;
        wr16(s1, 0x18, (u32)v1b);
    }
    Camera_replace_queued_command((s32)RING_ADDR);
    /* PS1-layout: actor */
    s1[9] = 0xD;
    wr16(s1, 0xA, (u32)s2 << 8);
    st->success++;
    return 1;
}

typedef struct {
    s16 x0, x1, z0, z1, y0, y1;
    u16 type, param;
} FxBx;
typedef struct {
    const char *name;
    s16 x, y, z, ang, off116, h2e, hp;
    u8 type;
    s8 flag;
    s16 vec[6];
    int n1, n2;
    FxBx r1[3], r2[3];
    int succ; /* the expected answer */
    int stage; /* how far the asm gets: 0 = HP/flag exit (no probe), 1 = the ceiling probe only, 2 = + the wall probe, 3 = + both floor probes (success or not) */
    s32 dx, dz, floor, turn;
} Fx;

#define Bf(y_, hp_, flag_) .y = (y_), .hp = (hp_), .flag = (flag_)
#define B Bf(0x100, 10, 1)
/* the four walls: dir 0 behind, dir 2 ahead (record 1), dir 1 on the left, dir 3 on the right (record 2); a bottom 0x18 above the probes' height y - 0x98 = 0x68 */
#define W0 {-20, 20, -40, -10, 0x70, 0x140, 0, 0}
#define W2 {-20, 20, 10, 40, 0x70, 0x140, 0, 0}
#define W1 {-40, -10, -20, 20, 0x70, 0x140, 0, 0}
#define W3 {10, 40, -20, 20, 0x70, 0x140, 0, 0}
#define WALLS4 .n1 = 2, .r1 = {W0, W2}, .n2 = 2, .r2 = {W1, W3}
#define OK(dx_, dz_, fl, tn) .succ = 1, .stage = 3, .dx = (dx_), .dz = (dz_), .floor = (fl), .turn = (tn)
#define N0 .succ = 0, .stage = 0
#define N1 .succ = 0, .stage = 1
#define N2 .succ = 0, .stage = 2
#define N3(dx_, dz_) .succ = 0, .stage = 3, .dx = (dx_), .dz = (dz_)

static const Fx fixtures[] = {
    {.name = "dir 0: the wall behind: step z -10, floor 0x70, y 0x108", B, .ang = 0, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "dir 1: the wall on the left: step x -10", B, .ang = 0x400, WALLS4, OK(-10, 0, 0x70, 1)},
    {.name = "dir 2: the wall ahead: step z 10", B, .ang = 0x800, WALLS4, OK(0, 10, 0x70, 2)},
    {.name = "dir 3: the wall on the right: step x 10", B, .ang = 0xC00, WALLS4, OK(10, 0, 0x70, 3)},
    {.name = "angle 0x1FF: still dir 0", B, .ang = 0x1FF, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "angle 0x200: dir 1", B, .ang = 0x200, WALLS4, OK(-10, 0, 0x70, 1)},
    {.name = "angle -0x200: dir 0", B, .ang = -0x200, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "angle -0x201: dir 3 (arithmetic shift, & 3)", B, .ang = -0x201, WALLS4, OK(10, 0, 0x70, 3)},
    {.name = "angle 0x5FF: dir 1", B, .ang = 0x5FF, WALLS4, OK(-10, 0, 0x70, 1)},
    {.name = "angle 0x600: dir 2", B, .ang = 0x600, WALLS4, OK(0, 10, 0x70, 2)},
    {.name = "angle 0x9FF: dir 2", B, .ang = 0x9FF, WALLS4, OK(0, 10, 0x70, 2)},
    {.name = "angle 0xA00: dir 3", B, .ang = 0xA00, WALLS4, OK(10, 0, 0x70, 3)},
    {.name = "angle 0xDFF: dir 3", B, .ang = 0xDFF, WALLS4, OK(10, 0, 0x70, 3)},
    {.name = "angle 0xE00: dir 4 & 3 = 0", B, .ang = 0xE00, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "angle 0x7FFF: dir 0 after the shift", B, .ang = 0x7FFF, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "angle -0x8000: dir 0", B, .ang = -0x8000, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "the old angle bytes are replaced: angle 0x400 -> turn 1 stored as 0x400, +0xA 0x100", B, .ang = 0x400, WALLS4, OK(-10, 0, 0x70, 1)},
    {.name = "flag byte +0x74 zero: nothing", Bf(0x100, 10, 0), .ang = 0, WALLS4, N0},
    {.name = "flag byte +0x74 = -1 (signed nonzero): runs", Bf(0x100, 10, -1), .ang = 0, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "HP 0: nothing", Bf(0x100, 0, 1), .ang = 0, WALLS4, N0},
    {.name = "HP -1: nothing", Bf(0x100, -1, 1), .ang = 0, WALLS4, N0},
    {.name = "HP 1: runs", Bf(0x100, 1, 1), .ang = 0, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "HP -32768: nothing", Bf(0x100, -32768, 1), .ang = 0, WALLS4, N0},
    {.name = "HP 32767: runs", Bf(0x100, 32767, 1), .ang = 0, WALLS4, OK(0, -10, 0x70, 0)},
    /* the ceiling box [-50, 50]^2, part 0x130..0x200: result 0x130 at the record's point; the test (0x130 - 0x30 - H) < y fails below y */
    {.name = "ceiling bottom 0x130 = y + 0x30: passes (0x100 < 0x100 false)", B, .ang = 0, .n1 = 2, .r1 = {W0, W2}, .n2 = 3, .r2 = {W1, W3, {-50, 50, -50, 50, 0x130, 0x200, 0, 0}}, OK(0, -10, 0x70, 0)},
    {.name = "ceiling bottom 0x12F: fails", B, .ang = 0, .n1 = 2, .r1 = {W0, W2}, .n2 = 3, .r2 = {W1, W3, {-50, 50, -50, 50, 0x12F, 0x200, 0, 0}}, N1},
    {.name = "H = 5: ceiling bottom 0x135 passes (the part's bottom 0x135 - 5 + 5 back)", B, .ang = 0, .vec = {0, 0, 0, 0, 0, 5}, .n1 = 2, .r1 = {W0, W2}, .n2 = 3,
     .r2 = {W1, W3, {-50, 50, -50, 50, 0x135, 0x200, 0, 0}}, OK(0, -10, 0x70, 0)},
    {.name = "H = 5: ceiling bottom 0x134 fails", B, .ang = 0, .vec = {0, 0, 0, 0, 0, 5}, .n1 = 2, .r1 = {W0, W2}, .n2 = 3,
     .r2 = {W1, W3, {-50, 50, -50, 50, 0x134, 0x200, 0, 0}}, N1},
    {.name = "H = -5: ceiling bottom 0x12B passes", B, .ang = 0, .vec = {0, 0, 0, 0, 0, -5}, .n1 = 2, .r1 = {W0, W2}, .n2 = 3,
     .r2 = {W1, W3, {-50, 50, -50, 50, 0x12B, 0x200, 0, 0}}, OK(0, -10, 0x70, 0)},
    {.name = "H = -5: ceiling bottom 0x12A fails", B, .ang = 0, .vec = {0, 0, 0, 0, 0, -5}, .n1 = 2, .r1 = {W0, W2}, .n2 = 3,
     .r2 = {W1, W3, {-50, 50, -50, 50, 0x12A, 0x200, 0, 0}}, N1},
    {.name = "H = 5, no ceiling: the floors still agree, floor 0x70", B, .ang = 0, .vec = {0, 0, 0, 0, 0, 5}, WALLS4, OK(0, -10, 0x70, 0)},
    /* the distance: dir 0 wall [-0x60, -dist], dir 2 wall [dist, 0x60] */
    {.name = "dir 0, dist -0x40: passes, probe z -0x41", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -0x60, -0x40, 0x70, 0x140, 0, 0}}, OK(0, -0x40, 0x70, 0)},
    {.name = "dir 0, dist -0x41: fails (|dist| < 0x41)", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -0x60, -0x41, 0x70, 0x140, 0, 0}}, N2},
    {.name = "dir 0, dist -1: passes, probe z -2", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -0x60, -1, 0x70, 0x140, 0, 0}}, OK(0, -1, 0x70, 0)},
    {.name = "dir 2, dist 0x40: passes, probe z 0x41", B, .ang = 0x800, .n1 = 1, .r1 = {{-20, 20, 0x40, 0x60, 0x70, 0x140, 0, 0}}, OK(0, 0x40, 0x70, 2)},
    {.name = "dir 2, dist 0x41: fails", B, .ang = 0x800, .n1 = 1, .r1 = {{-20, 20, 0x41, 0x60, 0x70, 0x140, 0, 0}}, N2},
    {.name = "dir 1, dist -0x40: passes", B, .ang = 0x400, .n1 = 1, .r1 = {{-0x60, -0x40, -20, 20, 0x70, 0x140, 0, 0}}, OK(-0x40, 0, 0x70, 1)},
    {.name = "dir 1, dist -0x41: fails", B, .ang = 0x400, .n1 = 1, .r1 = {{-0x60, -0x41, -20, 20, 0x70, 0x140, 0, 0}}, N2},
    {.name = "dir 3, dist 0x40: passes", B, .ang = 0xC00, .n1 = 1, .r1 = {{0x40, 0x60, -20, 20, 0x70, 0x140, 0, 0}}, OK(0x40, 0, 0x70, 3)},
    {.name = "dir 3, dist 0x41: fails", B, .ang = 0xC00, .n1 = 1, .r1 = {{0x41, 0x60, -20, 20, 0x70, 0x140, 0, 0}}, N2},
    {.name = "no wall at all: the probe answers -0x7FFF, |dist| huge: fails", B, .ang = 0, .n1 = 0, N2},
    /* the floor window: strictly between y - 0x98 = 0x68 and y - 0x68 = 0x98 */
    {.name = "floor 0x97: passes, y becomes 0x12F", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, 0x97, 0x140, 0, 0}}, OK(0, -10, 0x97, 0)},
    {.name = "floor 0x98: fails (floor < y - 0x68 false)", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, 0x98, 0x140, 0, 0}}, N3(0, -10)},
    {.name = "floor 0x69: passes", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, 0x69, 0x140, 0, 0}}, OK(0, -10, 0x69, 0)},
    {.name = "floor 0x68: fails (y - 0x98 < floor false)", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, 0x68, 0x140, 0, 0}}, N3(0, -10)},
    {.name = "floor 0x40 (a bottom below the probes' height; the part still straddles): fails", B, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, 0x40, 0x140, 0, 0}}, N3(0, -10)},
    {.name = "a second box [0x69, 0x69] under the wall: the probe's height 0x68 (top 0x69 above it) finds floor 0x69, one higher (0x69) would not: both probes at 0x68", B, .ang = 0,
     .n1 = 2, .r1 = {W0, {-20, 20, -40, -10, 0x69, 0x69, 0, 0}}, OK(0, -10, 0x69, 0)},
    {.name = "floor 0x70, the part's top below the probes' height (0x60): the part is not found under the probe, no floor", B, .ang = 0, .n1 = 1,
     .r1 = {{-20, 20, -40, -10, 0x20, 0x60, 0, 0}}, N2},
    /* the record's y: another height, the same walls shifted: y 0x200 needs the wall's bottom at 0x170 */
    {.name = "y = 0x200: bottom 0x170 = y - 0x90: floor 0x170, y becomes 0x208", Bf(0x200, 10, 1), .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, 0x170, 0x240, 0, 0}},
     OK(0, -10, 0x170, 0)},
    {.name = "y = -0x100 (negative): bottom -0x190: floor -0x190, y becomes -0xF8", Bf(-0x100, 10, 1), .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, -0x190, -0xC0, 0, 0}},
     OK(0, -10, -0x190, 0)},
    /* the probe offsets: the second probe's x moved by the vector's +2 halfword outside the wall's x range: the floors differ (0x70 and the empty answer) */
    {.name = "differing floors: wall x [-20, 5], vector +2 = 8: probe 2 at x 8 outside", B, .ang = 0, .vec = {0, 8, 0, 0, 0, 0}, .n1 = 1, .r1 = {{-20, 5, -40, -10, 0x70, 0x140, 0, 0}},
     N3(0, -10)},
    /* the class: arg3 = R+1; a part's flag 0x8000 is skipped for the classes other than 0 */
    {.name = "type byte 0x20 (class 1), a part flagged 0x8000: skipped everywhere, no wall: fails", B, .type = 0x20, .ang = 0, .n1 = 1,
     .r1 = {{-20, 20, -40, -10, 0x70, 0x140, 0, 0x8000}}, N2},
    {.name = "type byte 0x05 (class 0), the same flagged part runs: succeeds", B, .type = 0x05, .ang = 0, .n1 = 1, .r1 = {{-20, 20, -40, -10, 0x70, 0x140, 0, 0x8000}},
     OK(0, -10, 0x70, 0)},
    {.name = "type byte 0x20 and +0x116 = 0x400, angle 0x400: Map_wall_probe_actor ignores +0x116 (dir 1 wall), the step uses it (dir 0): z step -10", B, .type = 0x20, .off116 = 0x400,
     .ang = 0x400, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "type byte 0x05 and +0x116 = 0x400, angle 0x400: both use it (dir 0)", B, .type = 0x05, .off116 = 0x400, .ang = 0x400, WALLS4, OK(0, -10, 0x70, 0)},
    {.name = "+0x116 = -0x200, angle 0, class 0: dir (0 + 0x200 + 0x200) >> 10 = 1 for both", B, .off116 = -0x200, .ang = 0, WALLS4, OK(-10, 0, 0x70, 1)},
    {.name = "position (100, 0x100, -50): the walls move with the actor", B, .x = 100, .z = -50, .ang = 0, .n1 = 1, .r1 = {{80, 120, -90, -60, 0x70, 0x140, 0, 0}},
     OK(0, -10, 0x70, 0)},
};

typedef struct {
    const char *pre; /* the first 14 characters of the row's name (the table is in the fixtures' order) */
    s16 cell[2];
    int has_trim;
    s16 trim[4]; /* x0, x1, z0, z1: stored at 0xF0, 0xF8, 0xF4, 0xFC */
    int marker;
} ScLit;

/* the literal probe effects of every fixture row, in the fixtures' order (see want_scratch): the last probe's two listed cells, the trimmed box of the last accepting box
 * test, the marker. Derived by hand from the asm; checked row by row against the name's prefix */
static const ScLit sc_lit[] = {
    {"dir 0: the wal", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 0 */
    {"dir 1: the wal", {33, 34}, 1, {-40, -10, -20, 20}, 1}, /* row 1 */
    {"dir 2: the wal", {34, 33}, 1, {-20, 20, 10, 40}, 1}, /* row 2 */
    {"dir 3: the wal", {34, 33}, 1, {10, 40, -20, 20}, 1}, /* row 3 */
    {"angle 0x1FF: s", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 4 */
    {"angle 0x200: d", {33, 34}, 1, {-40, -10, -20, 20}, 1}, /* row 5 */
    {"angle -0x200: ", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 6 */
    {"angle -0x201: ", {34, 33}, 1, {10, 40, -20, 20}, 1}, /* row 7 */
    {"angle 0x5FF: d", {33, 34}, 1, {-40, -10, -20, 20}, 1}, /* row 8 */
    {"angle 0x600: d", {34, 33}, 1, {-20, 20, 10, 40}, 1}, /* row 9 */
    {"angle 0x9FF: d", {34, 33}, 1, {-20, 20, 10, 40}, 1}, /* row 10 */
    {"angle 0xA00: d", {34, 33}, 1, {10, 40, -20, 20}, 1}, /* row 11 */
    {"angle 0xDFF: d", {34, 33}, 1, {10, 40, -20, 20}, 1}, /* row 12 */
    {"angle 0xE00: d", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 13 */
    {"angle 0x7FFF: ", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 14 */
    {"angle -0x8000:", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 15 */
    {"the old angle ", {33, 34}, 1, {-40, -10, -20, 20}, 1}, /* row 16 */
    {"flag byte +0x7", {0, 0}, 0, {0, 0, 0, 0}, 0}, /* row 17 */
    {"flag byte +0x7", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 18 */
    {"HP 0: nothing", {0, 0}, 0, {0, 0, 0, 0}, 0}, /* row 19 */
    {"HP -1: nothing", {0, 0}, 0, {0, 0, 0, 0}, 0}, /* row 20 */
    {"HP 1: runs", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 21 */
    {"HP -32768: not", {0, 0}, 0, {0, 0, 0, 0}, 0}, /* row 22 */
    {"HP 32767: runs", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 23 */
    {"ceiling bottom", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 24 */
    {"ceiling bottom", {34, 33}, 1, {-50, 50, -50, 50}, 1}, /* row 25 */
    {"H = 5: ceiling", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 26 */
    {"H = 5: ceiling", {34, 33}, 1, {-50, 50, -50, 50}, 1}, /* row 27 */
    {"H = -5: ceilin", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 28 */
    {"H = -5: ceilin", {34, 33}, 1, {-50, 50, -50, 50}, 1}, /* row 29 */
    {"H = 5, no ceil", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 30 */
    {"dir 0, dist -0", {18, 17}, 1, {-20, 20, -96, -64}, 1}, /* row 31 */
    {"dir 0, dist -0", {34, 33}, 0, {0, 0, 0, 0}, 1}, /* row 32 */
    {"dir 0, dist -1", {18, 17}, 1, {-20, 20, -96, -1}, 1}, /* row 33 */
    {"dir 2, dist 0x", {34, 33}, 1, {-20, 20, 64, 96}, 1}, /* row 34 */
    {"dir 2, dist 0x", {34, 33}, 0, {0, 0, 0, 0}, 1}, /* row 35 */
    {"dir 1, dist -0", {33, 34}, 1, {-96, -64, -20, 20}, 1}, /* row 36 */
    {"dir 1, dist -0", {34, 33}, 0, {0, 0, 0, 0}, 1}, /* row 37 */
    {"dir 3, dist 0x", {34, 33}, 1, {64, 96, -20, 20}, 1}, /* row 38 */
    {"dir 3, dist 0x", {34, 33}, 0, {0, 0, 0, 0}, 1}, /* row 39 */
    {"no wall at all", {34, 33}, 0, {0, 0, 0, 0}, 0}, /* row 40 */
    {"floor 0x97: pa", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 41 */
    {"floor 0x98: fa", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 42 */
    {"floor 0x69: pa", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 43 */
    {"floor 0x68: fa", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 44 */
    {"floor 0x40 (a ", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 45 */
    {"a second box [", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 46 */
    {"floor 0x70, th", {34, 33}, 0, {0, 0, 0, 0}, 1}, /* row 47 */
    {"y = 0x200: bot", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 48 */
    {"y = -0x100 (ne", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 49 */
    {"differing floo", {18, 17}, 1, {-20, 5, -40, -10}, 1}, /* row 50 */
    {"type byte 0x20", {34, 33}, 0, {0, 0, 0, 0}, 0}, /* row 51 */
    {"type byte 0x05", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 52 */
    {"type byte 0x20", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 53 */
    {"type byte 0x05", {18, 17}, 1, {-20, 20, -40, -10}, 1}, /* row 54 */
    {"+0x116 = -0x20", {33, 34}, 1, {-40, -10, -20, 20}, 1}, /* row 55 */
    {"position (100,", {18, 17}, 1, {80, 120, -90, -60}, 1}, /* row 56 */
};

typedef struct {
    unsigned n_cases, n_ok, n_flag, n_hp, n_ceil, n_dist, n_floors, n_hi, n_lo, n_odd, n_even, n_d2, n_mism, n_class0, n_class1, n_wild, n_des, n_h;
} Counts;
static Counts ct;
static unsigned fx_fail, fails_now;
static int quiet;

#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            fails_now++;                                                                                                                                      \
        if (!quiet)                                                                                                                                           \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

/* the R4 table: the seven box tests of Map_box_tests (the production C), the game's own addresses */
static const Ps1FnEntry r4_e[] = {{PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box}, {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top},
                                  {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top}, {PS1_KSEG0_BASE + 0x4EA10u, (void (*)(void))Map_clip_wall_right_bottom},
                                  {PS1_KSEG0_BASE + 0x4ECD0u, (void (*)(void))Map_clip_wall_left_bottom}, {PS1_KSEG0_BASE + 0x4EF90u, (void (*)(void))Map_clip_diamond},
                                  {PS1_KSEG0_BASE + 0x4F150u, (void (*)(void))Map_clip_octagon}};
static const char *const r4_n[] = {"Map_clip_box", "Map_clip_wall_right_top", "Map_clip_wall_left_top", "Map_clip_wall_right_bottom", "Map_clip_wall_left_bottom", "Map_clip_diamond", "Map_clip_octagon"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 7, NULL, 0};

static void set_table(TsScene *s) {
    s->table[0] = PS1_FN_ADDR(Map_clip_box);
    s->table[1] = PS1_FN_ADDR(Map_clip_box);
    s->table[2] = PS1_FN_ADDR(Map_clip_wall_right_top);
    s->table[3] = PS1_FN_ADDR(Map_clip_wall_left_top);
    s->table[4] = PS1_FN_ADDR(Map_clip_wall_right_bottom);
    s->table[5] = PS1_FN_ADDR(Map_clip_wall_left_bottom);
    s->table[6] = PS1_FN_ADDR(Map_clip_diamond);
    s->table[7] = PS1_FN_ADDR(Map_clip_octagon);
}

static void fill_scratch(void) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = 0xA6;
}

/* the image: the record, the ring head and count (8 bytes), the ring's 8 words, the scratchpad window 0x30..0x13F */
static void img_get(u8 *img) {
    memcpy(img, ps1ram + REC, REC_LEN);
    memcpy(img + REC_LEN, ps1ram + RING_HEAD, 8);
    memcpy(img + REC_LEN + 8, ps1ram + RING_BUF, 32);
    memcpy(img + SC_OFF, g_scratch + SP_LO, SP_LEN);
}
static void img_put(const u8 *img) {
    memcpy(ps1ram + REC, img, REC_LEN);
    memcpy(ps1ram + RING_HEAD, img + REC_LEN, 8);
    memcpy(ps1ram + RING_BUF, img + REC_LEN + 8, 32);
    memcpy(g_scratch + SP_LO, img + SC_OFF, SP_LEN);
}

/* The scratchpad window the asm leaves, from the initial window, the fixture row and the row's literal probe effects `sc_lit` alone: nothing here calls a production callee
 * or the model. 40818 stores nothing in the scratchpad itself (its probe points live on the stack); the window changes only through the probes it calls, with the arguments
 * it passes, in the asm's order: the ceiling probe, the wall probe, the two floor probes (the stage the row reaches: 1 / 2 / 3 / 4 probes, 0 none). Every change is
 * specified here:
 *   - 0xC0..0xC7: the last probe's point, 8 bytes. Stage 1 and 2: the record's bytes +0x14..+0x1B as the row's fields give them (read from the initial image); stage 3: b2, the
 *     point the description in the header builds from the row's fields and its literal step (dx, dz), its height 0x98 lower, its fourth halfword the record's;
 *   - 0x124..0x12F: the vector's six halfwords (the row's `vec`) after the ceiling and wall probes, six zero halfwords after the floor probes (they pass no vector);
 *   - 0x118, 0x11A: the cell list of the last probe's point (`sc_lit`: the grid's tiles alternate 1, 2 by cell parity and the corners lie one cell apart in x, so the list is
 *     always two cells: the corner 0 cell cx0 + 16 * cz0, then the cell one column on, the other two corners being duplicates; cx = ((x + 0x8000 or 0x7E00 / 0x8200) >> 9) - 62);
 *   - 0xF0, 0xF8, 0xF4, 0xFC: the trimmed box of the last height probe's box test that accepted the point (the ceiling probe and the two floor probes call the box test of the
 *     parts' type 0; the cells walk last to first, each record's list in order, and the wall probe calls none): x0 - [0x126], x1 - [0x124], z0 - [0x12A], z1 - [0x128] of the
 *     box's four halfwords with the probe's vector offsets; unwritten when no probe's test accepted;
 *   - 0xFE: the marker, 0 (the shape of type 0) when any probe ran a part (a box taken by the wall's range test or the box test, the part's flag not skipped by the class);
 *     the initial byte when none did.
 * All the other bytes are the initial ones. `sc_lit` is derived by hand from the asm of the four callees (Map_cells_around_point's corner walk, the box test Map_clip_box,
 * Map_part_slope_height's marker, the two probes) for each row's scene; e.g. row 0: the last probe is b2 = (0, -11), cx0 = 64 - 62 = 2, cz0 = 63 - 62 = 1: cell 18, then cx1 = 1:
 * cell 17; cell 17 is tile 2 (records 2's boxes W1 W3: x [-40, -10] and [10, 40] hold no x = 0), cell 18 is tile 1 (W0: x [-20, 20] and z [-40, -10] hold (0, -11): the
 * trimmed box [-20, 20] x [-40, -10]), a part ran: marker 0. */
static void want_scratch(const Fx *fx, const ScLit *sl, const u8 *init, u8 *want) {
    u32 k;

    memcpy(want, init + SC_OFF, SP_LEN);
    if (fx->stage < 1)
        return;
    {
        u8 pt[8];
        /* PS1-layout: actor */
        u32 x = rd16u(init + 0x14), y = rd16u(init + 0x16), z = rd16u(init + 0x18);

        /* PS1-layout: actor */
        memcpy(pt, init + 0x14, 8);
        if (fx->stage >= 3) {
            const s16 *V = fx->vec;
            s32 d = ((s16)fx->ang - (s16)fx->off116 + 0x200) >> 10; /* +0x116 whatever the class */
            int odd = (d & 1) != 0;
            s32 adj = odd ? fx->dx : fx->dz;

            if (odd) {
                u32 nx = (d & 2) ? (x + 1u + (u32)(u16)V[1] + (u32)adj) : (x - 1u + (u32)(u16)V[0] + (u32)adj);

                wr16(pt, 0, nx);
                wr16(pt, 4, z + (u32)(u16)V[3]);
            } else {
                u32 nz = (d & 2) ? (z + 1u + (u32)(u16)V[3] + (u32)adj) : (z - 1u + (u32)(u16)V[2] + (u32)adj);

                wr16(pt, 0, x + (u32)(u16)V[1]);
                wr16(pt, 4, nz);
            }
            wr16(pt, 2, y - 0x98u);
        }
        /* PS1-layout: scratchpad */
        memcpy(want + 0xC0 - SP_LO, pt, 8);
    }
    for (k = 0; k < 6; k++) /* the ceiling and wall probes pass the vector; the floor probes pass none: the words are cleared */
        wr16(want, 0x124 - SP_LO + 2u * k, fx->stage >= 3 ? 0u : (u32)(u16)fx->vec[k]);
    wr16(want, 0x118 - SP_LO, (u32)(u16)sl->cell[0]);
    wr16(want, 0x11A - SP_LO, (u32)(u16)sl->cell[1]);
    if (sl->has_trim) {
        wr16(want, 0xF0 - SP_LO, (u32)(u16)sl->trim[0]);
        wr16(want, 0xF8 - SP_LO, (u32)(u16)sl->trim[1]);
        wr16(want, 0xF4 - SP_LO, (u32)(u16)sl->trim[2]);
        wr16(want, 0xFC - SP_LO, (u32)(u16)sl->trim[3]);
    }
    if (sl->marker)
        want[0xFE - SP_LO] = 0;
}

/* the expected image of a fixture row: the initial snapshot plus the changes the description lists */
static void build_want(const Fx *fx, const ScLit *sl, const u8 *init, u8 *want) {
    memcpy(want, init, IMG_LEN);
    want_scratch(fx, sl, init, want + SC_OFF);
    if (fx->succ) {
        u8 *r = want;
        s32 y = fx->floor + 0x98;

        /* PS1-layout: actor */
        wr16(r, 0x14, rd16u(init + 0x14) + (u32)fx->dx);
        wr16(r, 0x16, (u32)y);
        wr32(r, 0x20, (u32)y << 16);
        wr16(r, 0x56, (u32)fx->turn << 10);
        wr16(r, 0x116, 0);
        /* PS1-layout: actor */
        r[0x112] = 0;
        /* PS1-layout: actor */
        wr16(r, 0x18, rd16u(init + 0x18) + (u32)fx->dz);
        /* PS1-layout: actor */
        r[9] = 0xD;
        wr16(r, 0xA, (u32)fx->turn << 8);
        wr32(want + REC_LEN, 0, 0);     /* Camera_command_head */
        wr32(want + REC_LEN, 4, 1);     /* Camera_command_count */
        wr32(want + REC_LEN + 8, 0, RING_ADDR); /* Camera_command_addresses[0] */
    }
}

/* the record's fields into ps1ram: a pattern everywhere, then the fields */
static void put_rec(s16 x, s16 y, s16 z, s16 ang, s16 off116, s16 h2e, s16 hp, u8 type, s8 flag, u32 vecaddr) {
    u8 *r = ps1ram + REC;
    u32 k;

    for (k = 0; k < REC_LEN; k++)
        r[k] = (u8)(0x31 + k * 7);
    wr16(r, 0x14, (u32)(u16)x);
    wr16(r, 0x16, (u32)(u16)y);
    wr16(r, 0x18, (u32)(u16)z);
    wr16(r, 0x2E, (u32)(u16)h2e);
    wr16(r, 0x46, (u32)(u16)hp);
    wr16(r, 0x56, (u32)(u16)ang);
    wr16(r, 0x116, (u32)(u16)off116);
    /* PS1-layout: actor */
    r[1] = type;
    /* PS1-layout: actor */
    r[0x74] = (u8)flag;
    wr32(r, 0x78, vecaddr);
    memset(ps1ram + RING_HEAD, 0x77, 8);
    memset(ps1ram + RING_BUF, 0x66, 32);
}

static void put_vec(const s16 *v) {
    int j;

    for (j = 0; j < 6; j++)
        wr16(ps1ram + TS_VEC, 2u * (u32)j, (u32)(u16)v[j]);
}

static void run_one(const Fx *fx, const char *what) {
    static u8 area_before[TS_AREA_LEN], init[IMG_LEN], img_m[IMG_LEN], img_c[IMG_LEN], want[IMG_LEN];
    static Stat st;
    s32 mret, ret;
    int ok;

    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    img_get(init);
    memset(&st, 0, sizeof(st));
    mret = model(ps1ram + REC, &st);
    img_get(img_m);
    img_put(init);
    ret = Actor_try_ledge_step(ps1ram + REC);
    img_get(img_c);
    ok = ret == mret && memcmp(img_c, img_m, IMG_LEN) == 0;
    if (!ok && !quiet)
        fprintf(stderr, "Actor_try_ledge_step %s: result %d model %d, record/ring/window %s\n", what, (int)ret, (int)mret, memcmp(img_c, img_m, IMG_LEN) == 0 ? "equal" : "differs");
    RK(ok);
    RK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0);
    if (fx != NULL) {
        int mstage = st.exit_flag + st.exit_hp > 0 ? 0 : st.exit_ceil > 0 ? 1 : st.exit_dist > 0 ? 2 : 3;

        const ScLit *sl = &sc_lit[fx - fixtures];

        if (strncmp(sl->pre, fx->name, 14) != 0) {
            fprintf(stderr, "Actor_try_ledge_step fixture \"%s\": the literal table row is for \"%s\"\n", what, sl->pre);
            fx_fail++;
        }
        build_want(fx, sl, init, want);
        ok = mret == fx->succ && ret == fx->succ;
        if (!ok) {
            if (!quiet)
                fprintf(stderr, "Actor_try_ledge_step fixture \"%s\": model %d C %d want %d\n", what, (int)mret, (int)ret, fx->succ);
            fx_fail++;
        }
        RK(ok);
        ok = quiet ? (!fi_differs(want, img_m, IMG_LEN) && !fi_differs(want, img_c, IMG_LEN))
                   : (!fi_cmp(what, "the model", want, img_m, 0, IMG_LEN) && !fi_cmp(what, "the C", want, img_c, 0, IMG_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        /* the row's stage is the one the model reaches */
        ok = mstage == fx->stage;
        if (!ok) {
            if (!quiet)
                fprintf(stderr, "Actor_try_ledge_step fixture \"%s\": model stage %d, row stage %d\n", what, mstage, fx->stage);
            fx_fail++;
        }
        RK(ok);
        RK(fi_control(want, img_c, img_m, IMG_LEN));
        RK(fi_control(want + SC_OFF, img_c + SC_OFF, img_m + SC_OFF, SP_LEN)); /* the collateral store inside the scratchpad window */
    } else {
        ct.n_cases++;
        ct.n_ok += mret == 1;
        ct.n_flag += st.exit_flag > 0;
        ct.n_hp += st.exit_hp > 0;
        ct.n_ceil += st.exit_ceil > 0;
        ct.n_dist += st.exit_dist > 0;
        ct.n_floors += st.exit_floors > 0;
        ct.n_hi += st.exit_hi > 0;
        ct.n_lo += st.exit_lo > 0;
        ct.n_odd += st.odd > 0;
        ct.n_even += mret == 1 && st.odd == 0;
        ct.n_d2 += mret == 1 && st.dir2 > 0;
    }
}

static void put_box(TsList *l, int n, const FxBx *b) {
    int i;

    l->nbox = n;
    for (i = 0; i < n; i++) {
        TsBox *t = &l->box[i];

        t->x0 = (u16)b[i].x0;
        t->x1 = (u16)b[i].x1;
        t->z0 = (u16)b[i].z0;
        t->z1 = (u16)b[i].z1;
        t->cnt = 1;
        t->part[0].y0 = (u16)b[i].y0;
        t->part[0].y1 = (u16)b[i].y1;
        t->part[0].type = b[i].type;
        t->part[0].param = b[i].param;
    }
}

static void fx_run(const Fx *x) {
    static TsScene s;
    int i;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    for (i = 0; i < TS_W * TS_H; i++)
        s.tile[i] = (s16)(1 + (i & 1)); /* every point's four cells hold both records */
    put_box(&s.rec[1].l8, x->n1, x->r1);
    put_box(&s.rec[2].l8, x->n2, x->r2);
    s.rec[1].hi = s.rec[2].hi = 0x80;
    set_table(&s);
    fill_scratch();
    ts_write(&s);
    put_vec(x->vec);
    put_rec(x->x, x->y, x->z, x->ang, x->off116, x->h2e, x->hp, x->type, x->flag, PS1_KSEG0_BASE + TS_VEC);
    run_one(x, x->name);
}

/* ---- random cases ---- */
static u16 rnd_type(void) {
    static const u16 known[] = {0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1A, 0x1B, 0x24, 0x25, 0x34, 0x35, 0x44, 0x45, 0x54, 0x55};

    if (rng() % 2 == 0)
        return 0;
    if (rng() % 2 == 0)
        return known[rng() % (sizeof(known) / sizeof(known[0]))];
    return (u16)rnd(0, 0x7F);
}

static s32 edge_h(void) {
    static const s16 e[] = {0, 1, -1, 20, -20, 32767, -32768, 32747, 32748, -32748, 32700, -32700};
    u32 r = rng() % 6;

    if (r < 3)
        return rnd(-100, 100);
    if (r == 3)
        return e[rng() % (sizeof(e) / sizeof(e[0]))];
    if (r == 4)
        return 32767 - rnd(0, 100);
    return -32768 + rnd(0, 100);
}

/* a wild box around the point or away from it, extents 16..80 */
static void wild_box(TsBox *x, s32 px, s32 pz, s32 oy, s32 py) {
    int k;
    int far = rng() % 8 == 0;
    s32 x0 = px + rnd(-60, 20) + (far ? 0x400 : 0);
    s32 z0 = pz + rnd(-60, 20);

    x->x0 = (u16)x0;
    x->x1 = (u16)(x0 + rnd(16, 80));
    x->z0 = (u16)z0;
    x->z1 = (u16)(z0 + rnd(16, 80));
    x->cnt = 1 + (int)(rng() % TS_MAXPART);
    for (k = 0; k < TS_MAXPART; k++) {
        if (rng() % 5 < 3) {
            s32 rel = py - oy;

            x->part[k].y0 = (u16)(rel + rnd(-0xA0, 0x40));
            x->part[k].y1 = (u16)(rel + rnd(-0x20, 0xA0));
        } else {
            x->part[k].y0 = (u16)edge_h();
            x->part[k].y1 = (u16)edge_h();
        }
        x->part[k].type = rnd_type();
        x->part[k].param = (u16)(rng() & 0xFFFF);
        if (rng() % 3 != 0)
            x->part[k].param &= 0x7FFF;
    }
}

static void run_case(void) {
    static TsScene s;
    s32 px, py, pz, d, ang, off116, hp, h2e;
    s16 vec[6];
    u8 type;
    s8 flag;
    int i, designed = rng() % 2 == 0, j, k;
    s32 cls0, ceil_off;
    char what[32];

    memset(&s, 0, sizeof(s));
    s.orgx = (u8)(61 + (int)(rng() % 3));
    s.orgz = (u8)(61 + (int)(rng() % 3));
    px = rnd(-0x3F0, 0x3F0);
    pz = rnd(-0x3F0, 0x3F0);
    py = rnd(-0x700, 0x100);
    for (j = 0; j < 6; j++)
        vec[j] = 0;
    if (rng() % 3 == 0)
        for (j = 0; j < 6; j++)
            vec[j] = (s16)rnd(-4, 4);
    else
        vec[5] = (s16)rnd(-6, 6);
    ct.n_h += vec[5] != 0;
    type = rng() % 2 ? (u8)rnd(0, 0x0F) : (u8)rnd(0x10, 0xFF);
    cls0 = type < 0x10;
    flag = rng() % 10 == 0 ? 0 : (s8)(rng() % 2 ? 1 : -1);
    hp = rng() % 10 == 0 ? rnd(-3, 0) : rnd(1, 200);
    h2e = rng() % 3 == 0 ? rnd(-0x300, 0x300) : 0;
    off116 = (cls0 || rng() % 10 < 7) ? 0 : rnd(-0x600, 0x600);
    ceil_off = cls0 ? off116 : 0;
    d = (s32)(rng() % 4);
    ang = (s16)(ceil_off + (d * 0x400) - 0x200 + rnd(0, 0x3FF) + 0x1000 * rnd(-3, 3)); /* Map_wall_probe_actor's dir is d */
    ct.n_mism += (((ang - off116 + 0x200) >> 10) & 3) != d;
    ct.n_class0 += cls0;
    ct.n_class1 += !cls0;
    if (designed) {
        /* tiles hold the wall record 1 and the ceiling/other record 2; the wall of dir d with the point inside across it */
        TsBox *w = &s.rec[1].l8.box[0];
        TsBox *c = &s.rec[2].l8.box[0];
        s32 k0 = rnd(-0x44, 6); /* where the near edge lies against the point along the probe's axis */
        s32 ext = rnd(16, 60), side = rnd(8, 40);

        ct.n_des++;
        for (i = 0; i < TS_W * TS_H; i++)
            s.tile[i] = (s16)(1 + (i & 1));
        s.rec[1].l8.nbox = 1;
        s.rec[2].l8.nbox = rng() % 3 == 0 ? 0 : 1;
        s.rec[1].hi = s.rec[2].hi = 0x80;
        s.rec[1].org[0] = (u16)(rng() % 3 ? 0 : rnd(-30, 30));
        s.rec[1].org[1] = (u16)(rng() % 3 ? 0 : rnd(-300, 300));
        s.rec[1].org[2] = (u16)(rng() % 3 ? 0 : rnd(-30, 30));
        {
            s32 ox = (s16)s.rec[1].org[0], oy = (s16)s.rec[1].org[1], oz = (s16)s.rec[1].org[2];

            switch (d) {
            case 0: /* behind: z range [pz + k0 - ext, pz + k0], x range around px */
                w->z1 = (u16)(pz + k0 - oz);
                w->z0 = (u16)(pz + k0 - ext - oz);
                w->x0 = (u16)(px - side - ox);
                w->x1 = (u16)(px + side + rnd(0, 20) - ox);
                break;
            case 1:
                w->x1 = (u16)(px + k0 - ox);
                w->x0 = (u16)(px + k0 - ext - ox);
                w->z0 = (u16)(pz - side - oz);
                w->z1 = (u16)(pz + side + rnd(0, 20) - oz);
                break;
            case 2:
                w->z0 = (u16)(pz - k0 - oz);
                w->z1 = (u16)(pz - k0 + ext - oz);
                w->x0 = (u16)(px - side - ox);
                w->x1 = (u16)(px + side + rnd(0, 20) - ox);
                break;
            default:
                w->x0 = (u16)(px - k0 - ox);
                w->x1 = (u16)(px - k0 + ext - ox);
                w->z0 = (u16)(pz - side - oz);
                w->z1 = (u16)(pz + side + rnd(0, 20) - oz);
                break;
            }
            if (rng() % 4 == 0) { /* the wall's side edge near the point: the two probes (offset by the vector) may fall either side of it */
                s32 e = rnd(-3, 3);

                if (d == 0 || d == 2) {
                    w->x1 = (u16)(px + e - ox);
                    w->x0 = (u16)(px + e - rnd(16, 60) - ox);
                } else {
                    w->z1 = (u16)(pz + e - oz);
                    w->z0 = (u16)(pz + e - rnd(16, 60) - oz);
                }
            }
            w->cnt = 1 + (int)(rng() % 2);
            for (k = 0; k < TS_MAXPART; k++) {
                s32 bottom = py - 0x98 + rnd(-2, 0x32);
                s32 top = py + rnd(-4, 0x60);

                w->part[k].y0 = (u16)(bottom - oy);
                w->part[k].y1 = (u16)(top - oy);
                w->part[k].type = rng() % 3 ? 0 : rnd_type();
                w->part[k].param = rng() % 5 == 0 ? 0x8000 : 0;
            }
            if (s.rec[2].l8.nbox != 0) { /* a ceiling over the point: its bottom y + 0x30 + H + k, k in -3..40 */
                s32 bottom = py + 0x30 + vec[5] + rnd(-3, 40);

                c->x0 = (u16)(px - rnd(20, 60));
                c->x1 = (u16)(px + rnd(20, 60));
                c->z0 = (u16)(pz - rnd(20, 60));
                c->z1 = (u16)(pz + rnd(20, 60));
                c->cnt = 1;
                c->part[0].y0 = (u16)bottom;
                c->part[0].y1 = (u16)(bottom + rnd(10, 100));
                c->part[0].type = rng() % 3 ? 0 : rnd_type();
                c->part[0].param = 0;
                s.rec[2].org[0] = s.rec[2].org[1] = s.rec[2].org[2] = 0;
            }
        }
    } else {
        ct.n_wild++;
        for (i = 0; i < TS_W * TS_H; i++) {
            u32 t = rng() % 20;

            s.tile[i] = t < 8 ? 0 : t < 12 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % TS_MAXREC));
        }
        for (i = 1; i <= TS_MAXREC; i++) {
            TsRec *q = &s.rec[i];

            q->org[0] = (u16)(px + rnd(-20, 20));
            q->org[1] = (u16)edge_h();
            q->org[2] = (u16)(pz + rnd(-20, 20));
            q->flags = (u16)((rng() % 2 ? (u32)rnd(1, 0xFFF) : 0u) | (rng() & 0xF000u));
            q->hi = (u8)(rng() % 2 ? 0x80 : rng() % 0x80);
            for (j = 0; j < 2; j++) {
                TsList *l = j ? &q->l8 : &q->l4;

                l->nbox = (int)(rng() % 3);
                for (k = 0; k < l->nbox; k++)
                    wild_box(&l->box[k], px - (s16)q->org[0], pz - (s16)q->org[2], (s16)q->org[1], py);
            }
        }
        if (rng() % 3 == 0)
            py = (s16)s.rec[1 + (int)(rng() % TS_MAXREC)].org[1] + rnd(-30, 30);
    }
    set_table(&s);
    fill_scratch();
    ts_write(&s);
    put_vec(vec);
    put_rec((s16)px, (s16)py, (s16)pz, (s16)ang, (s16)off116, (s16)h2e, (s16)hp, type, flag, PS1_KSEG0_BASE + TS_VEC);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what);
}

/* the model-only control: every fixture row through the actual row runner with each deliberately wrong model (the production C and the literal row unchanged) must be
 * rejected by at least one row: 1 the sector rounding +0x1FF for +0x200, 2 the second probe's floor not compared, 3 the odd step stored in the z slot, 4 the upper
 * window bound inclusive, 5 +0x116 ignored, 6 the distance limit 0x40, 7 HP 0 accepted, 8 the ceiling test inclusive, 9 the offset V+0xA ignored */
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= 9; w++) {
        unsigned rejected = 0;

        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
            unsigned before = fails_now, fx_before = fx_fail;

            model_wrong = w;
            quiet = 1;
            fx_run(&fixtures[i]);
            quiet = 0;
            model_wrong = 0;
            rejected += fails_now > before;
            fails_now = before;
            fx_fail = fx_before;
        }
        FT_CHECK(rejected >= 1);
    }
}

void functest_Actor_try_ledge_step(void) {
    int i;
    u8 old_area[TS_AREA_LEN], old_img[IMG_LEN];

    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    img_get(old_img);
    pc_r4_install(&r4_t);
    {
        u32 tbl[8];

        memcpy(tbl, Map_box_tests, sizeof(tbl));
        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
            fx_run(&fixtures[i]);
        FT_CHECK(sizeof(sc_lit) / sizeof(sc_lit[0]) == sizeof(fixtures) / sizeof(fixtures[0]));
        FT_CHECK(fx_fail == 0);
        model_controls();
        for (i = 0; i < 6000; i++)
            run_case();
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr,
                    "80040818 counts: cases %u ok %u flag %u hp %u ceil %u dist %u floors %u hi %u lo %u odd %u even-ok %u dir2-ok %u mism %u cls0 %u cls1 %u wild %u des %u h %u\n",
                    ct.n_cases, ct.n_ok, ct.n_flag, ct.n_hp, ct.n_ceil, ct.n_dist, ct.n_floors, ct.n_hi, ct.n_lo, ct.n_odd, ct.n_even, ct.n_d2, ct.n_mism, ct.n_class0,
                    ct.n_class1, ct.n_wild, ct.n_des, ct.n_h);
        FT_CHECK(ct.n_ok > 400 && ct.n_flag > 200 && ct.n_hp > 200 && ct.n_ceil > 300 && ct.n_dist > 1000 && ct.n_floors > 20 && ct.n_hi > 80 && ct.n_lo > 50);
        FT_CHECK(ct.n_odd > 1000 && ct.n_even > 200 && ct.n_d2 > 200 && ct.n_mism > 200 && ct.n_class0 > 1000 && ct.n_class1 > 1000 && ct.n_h > 1000);
        FT_CHECK(ct.n_wild > 1000 && ct.n_des > 1000);
        memcpy(Map_box_tests, tbl, sizeof(tbl));
    }
    pc_r4_install(NULL);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    img_put(old_img);
}
