/* Equivalence test of the FUNCTIONAL `Camera_build_eye` (src/main/game_8001DDE4.c), modelled on its asm (Camera_build_eye.s, 0x170 B; obj is
 * the record D_800BC730, offsets below are from it):
 *
 *   - byte +3 == 0: a0 = (w+0x10 + w+0xA0) >> 16, a1 = (w+0x14 + w+0xA4) >> 16, z = w+0x18 + w+0xA8 (no store);
 *   - else: t = Scene_slot_actors[byte +9]; w+0x10 = t[0x1C] + w+0xB0; w+0x14 = t[0x20] + w+0xB4; z = t[0x24] + w+0xB8; w+0x18 = z;
 *     a0 / a1 are the stored +0x10 / +0x14 shifted down;
 *   - a2 = z >> 16 (all shifts arithmetic);
 *   - byte +8 == 0: Camera_set_orbit_view(a, (s16)h+0x4A, (s16)h+0x42, (s16)h+0x46);
 *   - else: b = ((w+0x70 + w+0xA0) >> 16, (w+0x74 + w+0xA4) >> 16, (w+0x78 + w+0xA8) >> 16); Camera_aim_scene_at_point(a, b, w+0xA8, obj).
 *
 * The fourth word a[3] is uninitialised in the asm (the C writes 0, an acknowledged deviation) and is not checked. The model runs on a
 * copy of the whole PS1 RAM image and the two images must be byte-identical after every case (the else branch's three stores, nothing
 * else). Both callees are replaced by logging hooks (FUNCTEST_FIXED_WRAPS) that record every call; exactly one call per case. Cases:
 * random records with both flag bytes zero and non-zero (every combination), random table index, negative words and halfwords, the
 * target record at obj itself. Negative control: a model reading the halfwords unsigned differs on a negative one. Hand mutant killed:
 * `*(s16 *)(obj + 0x42)` read as `u16` in the C. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

void __real_Camera_build_eye(void);

#define A_OBJ 0xBC730u
#define A_TAB 0xC4C6Cu
#define A_TGT 0x1A0000u /* 256 target records of 0x40 bytes */

typedef struct {
    int calls;
    int which; /* 1: Camera_set_orbit_view, 2: Camera_aim_scene_at_point */
    s32 a[3], b[3];
    s32 s0, s1, s2;
    u8 *obj;
} CallLog;

static CallLog got;
static u8 model[PS1_RAM_SIZE];
static u8 saved[PS1_RAM_SIZE];

static u32 rng_state = 0xE550u;

static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd(const u8 *m, u32 a) {
    u32 v;
    memcpy(&v, m + (a & 0x1FFFFFu), 4);
    return v;
}

static s32 rdh(const u8 *m, u32 a, int sign) {
    u16 v;
    memcpy(&v, m + (a & 0x1FFFFFu), 2);
    return sign ? (s32)(s16)v : (s32)v;
}

static void wr(u8 *m, u32 a, u32 v) {
    memcpy(m + (a & 0x1FFFFFu), &v, 4);
}

static void hook_orbit(s32 *vec, s32 dist, s32 yaw, s32 pitch) {
    if (got.calls++ == 0) {
        got.which = 1;
        memcpy(got.a, vec, sizeof(got.a));
        got.s0 = dist;
        got.s1 = yaw;
        got.s2 = pitch;
    }
}

static void hook_look(s32 *eye, s32 *target, s32 unused_c, void *unused_obj) {
    if (got.calls++ == 0) {
        got.which = 2;
        memcpy(got.a, eye, sizeof(got.a));
        memcpy(got.b, target, sizeof(got.b));
        got.s0 = unused_c;
        got.obj = unused_obj;
    }
}

/* the asm on the image m: fills `want` with the expected call */
static void model_run(u8 *m, CallLog *want, int signed_h) {
    u32 o = A_OBJ;
    s32 z;

    memset(want, 0, sizeof(*want));
    want->calls = 1;
    if (m[o + 3] == 0) {
        want->a[0] = (s32)(rd(m, o + 0x10) + rd(m, o + 0xA0)) >> 16;
        want->a[1] = (s32)(rd(m, o + 0x14) + rd(m, o + 0xA4)) >> 16;
        z = (s32)(rd(m, o + 0x18) + rd(m, o + 0xA8));
    } else {
        u32 t = rd(m, A_TAB + m[o + 9] * 4u);

        wr(m, o + 0x10, rd(m, t + 0x1C) + rd(m, o + 0xB0));
        wr(m, o + 0x14, rd(m, t + 0x20) + rd(m, o + 0xB4));
        z = (s32)(rd(m, t + 0x24) + rd(m, o + 0xB8));
        wr(m, o + 0x18, (u32)z);
        want->a[0] = (s32)rd(m, o + 0x10) >> 16;
        want->a[1] = (s32)rd(m, o + 0x14) >> 16;
    }
    want->a[2] = z >> 16;
    if (m[o + 8] == 0) {
        want->which = 1;
        want->s0 = rdh(m, o + 0x4A, signed_h);
        want->s1 = rdh(m, o + 0x42, signed_h);
        want->s2 = rdh(m, o + 0x46, signed_h);
        return;
    }
    want->which = 2;
    want->b[0] = (s32)(rd(m, o + 0x70) + rd(m, o + 0xA0)) >> 16;
    want->b[1] = (s32)(rd(m, o + 0x74) + rd(m, o + 0xA4)) >> 16;
    want->b[2] = (s32)(rd(m, o + 0x78) + rd(m, o + 0xA8)) >> 16;
    want->s0 = (s32)rd(m, o + 0xA8);
    want->obj = ps1ram + A_OBJ;
}

static int same_call(const CallLog *w, const CallLog *g) {
    return w->calls == g->calls && w->which == g->which && memcmp(w->a, g->a, sizeof(w->a)) == 0 &&
           memcmp(w->b, g->b, sizeof(w->b)) == 0 && w->s0 == g->s0 && w->s1 == g->s1 && w->s2 == g->s2 && w->obj == g->obj;
}

/* one case: obj record and the target table as set, model on a copy, C on ps1ram */
static int run_case(void) {
    CallLog want;

    memcpy(model, ps1ram, sizeof(model));
    model_run(model, &want, 1);
    memset(&got, 0, sizeof(got));
    __real_Camera_build_eye();
    return same_call(&want, &got) && memcmp(model, ps1ram, sizeof(model)) == 0;
}

static void random_obj(int flag3, int flag8) {
    u32 i;

    for (i = 0; i < 0xC0u; i += 4)
        wr(ps1ram, A_OBJ + i, rng());
    ps1ram[A_OBJ + 3] = flag3 ? (u8)(rng() | 1) : 0;
    ps1ram[A_OBJ + 8] = flag8 ? (u8)(rng() | 0x80) : 0;
}

void functest_Camera_build_eye(void) {
    CallLog want;
    u32 i, c;
    int bad = 0, seen1 = 0, seen2 = 0, seen_neg = 0;

    memcpy(saved, ps1ram, sizeof(saved));
    ft_hook_Camera_set_orbit_view = hook_orbit;
    ft_hook_Camera_aim_scene_at_point = hook_look;
    for (i = 0; i < 256; i++) /* every table slot leads to its own random target record */
        wr(ps1ram, A_TAB + i * 4, PS1_KSEG0_BASE | (A_TGT + i * 0x40u));
    for (i = 0; i < 256 * 0x40u; i += 4)
        wr(ps1ram, A_TGT + i, rng());
    for (c = 0; c < 256; c++) {
        random_obj(c & 1, c & 2);
        if (c < 4)
            ps1ram[A_OBJ + 9] = (u8)(c * 85); /* slots 0, 85, 170, 255 */
        if (!run_case()) {
            bad++;
            if (bad < 4)
                printf("Camera_build_eye: case %u (flag3 %u, flag8 %u) differs\n", c, c & 1, (c >> 1) & 1);
        }
        seen1 += got.which == 1;
        seen2 += got.which == 2;
        seen_neg += got.which == 1 && got.s1 < 0;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(seen1 > 0 && seen2 > 0 && seen_neg > 0);
    /* a target record at obj itself: the reads of t[0x1C..0x24] see obj's own +0x1C..+0x24 */
    for (c = 0; c < 4; c++) {
        random_obj(1, c & 1);
        wr(ps1ram, A_TAB + ps1ram[A_OBJ + 9] * 4u, PS1_KSEG0_BASE | A_OBJ);
        FT_CHECK(run_case());
        wr(ps1ram, A_TAB + ps1ram[A_OBJ + 9] * 4u, PS1_KSEG0_BASE | (A_TGT + ps1ram[A_OBJ + 9] * 0x40u));
    }
    /* negative control: halfwords read unsigned differ on a negative +0x42 */
    random_obj(0, 0);
    wr(ps1ram, A_OBJ + 0x40, (rd(ps1ram, A_OBJ + 0x40) & 0xFFFFu) | PS1_KSEG0_BASE);
    memcpy(model, ps1ram, sizeof(model));
    model_run(model, &want, 0);
    memset(&got, 0, sizeof(got));
    __real_Camera_build_eye();
    FT_CHECK(!same_call(&want, &got));
    ft_hook_Camera_set_orbit_view = NULL;
    ft_hook_Camera_aim_scene_at_point = NULL;
    memcpy(ps1ram, saved, sizeof(saved));
}
