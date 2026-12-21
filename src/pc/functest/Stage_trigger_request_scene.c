/* Equivalence test of `Stage_trigger_request_scene` (MATCHING since m7-swfix21; src/main/collide_moji_hud.c): the pickup of a trigger entry by its kind. The expectation comes from the
 * original asm of Stage_trigger_request_scene and of its callees Sce_flag_test, Sce_flag_set and Scene_start_transition (their .s files in the matching build's split), read
 * instruction by instruction; E is the entry, its kind the signed halfword E+2:
 *
 *   - kind 1: when the byte D_800C1B62 is 0 and scene flag 0x2C is set (byte n >> 3 of Sce_flag, mask 0x80 >> (n & 7)): Scene_start_transition(0x1B), result 1; else 0;
 *   - kind 2: when flag 0x28 is clear: set it, Scene_start_transition(0x18), result 1; else 0. Kind 3 the same with flag 0x29 and the scene 0x27;
 *   - any other kind (incl. 0, 4, -1 and 0x101, which a byte compare would take for 1): result 0, nothing written;
 *   - Scene_start_transition(s), when the halfword Player_life is not negative, writes the record D_800C4C48: byte +0 = 1, byte +1 = s, bytes +8..+0xB = 0, the words +4, +0xC,
 *     +0x10, +0x14, +0x18, +0x1C, +0xA4 = 0 and the words +0x24..+0x60 = 0; a negative halfword writes nothing.
 * Data is synthetic, in `ps1ram`: random flag bytes, random record bytes, the entry with any kind in {-1, 0, 1, 2, 3, 4, 0x101} and random other fields. Compared:
 * the result, the 0x100 flag bytes, the 0x100 bytes of D_800C4C48, and the entry's 0x18 bytes (only read). Every named case is counted and asserted to have
 * happened: each kind with its flag set and clear, kind 1 with a nonzero D_800C1B62, the negative Player_life, the default kinds. The by-construction model is
 * this description, written separately from the C; no callee is replaced. A second, independent expectation is the truth table of `fixtures` (27 predetermined
 * rows with literal results, flag bytes and scene bytes: `run_fixtures`), run first; each row is also run through the model on the same input, which must equal the
 * literal row and the C.
 * Hand mutations of the C under test that this test fails (a scratch copy of collide_moji_hud.c each; each one also fails at least two rows of `fixtures`): D_800C1B62's `== 0` as `<= 1`; flag 0x2C as 0x2D; the scenes
 * 0x1B, 0x18, 0x27 each off by one; kind 2's flag set as 0x29 and kind 3's test as flag 0x28 and its set as 0x28; the switch on `(s8)ent->kind` (0x101 taken for 1);
 * the result 0 after a start. */
#include "functest.h"

#include "common.h"
#include "gauge.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The definition's entry type (src/main/collide_moji_hud.c): one 0x18-byte entry of the stage's trigger list. */
typedef struct {
    s16 flags;
    s16 kind;
    s16 h4;
    u8 b6;
    u8 b7;
    s16 pos[4];
    s16 dst[4];
} Stg_ent;
typedef char Stg_ent_size_is_0x18[sizeof(Stg_ent) == 0x18 ? 1 : -1];

s32 Stage_trigger_request_scene(Stg_ent *ent);

extern u8 Sce_flag[], D_800C4C48[], D_800C1B62[];

#define ENT_OFF 0x00148000u

static u32 rng_state = 0x51A78u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static int flagset(const u8 *fl, u32 n) {
    return (fl[n >> 3] & (0x80u >> (n & 7))) != 0;
}

static void zero32(u8 *b, u32 off) {
    memset(b + off, 0, 4);
}

enum { C_K1_START, C_K1_FLAG_CLEAR, C_K1_B62, C_K2_START, C_K2_FLAG_SET, C_K3_START, C_K3_FLAG_SET, C_DEFAULT_0, C_DEFAULT_4, C_DEFAULT_M1, C_DEFAULT_101, C_NEG_521E, C_N };
static unsigned cnt[C_N];

/* The asm model (the description at the top, written separately from the C): the expected result, flag bytes and scene record for one input. `fl` and `scn`
 * are the flag bytes and the scene record before; returns the named case reached (C_*), the started scene (-1: none) in *scene. */
static int model(s16 kind, u8 b62, s16 h521e, const u8 *fl, const u8 *scn, s32 *want, u8 *fl_want, u8 *scn_want, s32 *scene) {
    int cs;
    s32 k;

    *want = 0;
    *scene = -1;
    memcpy(fl_want, fl, 0x100);
    memcpy(scn_want, scn, 0x100);
    switch (kind) {
    case 1:
        if (b62 == 0 && flagset(fl, 0x2C)) {
            *scene = 0x1B;
            *want = 1;
            cs = C_K1_START;
        } else {
            cs = b62 != 0 ? C_K1_B62 : C_K1_FLAG_CLEAR;
        }
        break;
    case 2:
        if (!flagset(fl, 0x28)) {
            fl_want[0x28 >> 3] |= (u8)(0x80u >> (0x28 & 7));
            *scene = 0x18;
            *want = 1;
            cs = C_K2_START;
        } else {
            cs = C_K2_FLAG_SET;
        }
        break;
    case 3:
        if (!flagset(fl, 0x29)) {
            fl_want[0x29 >> 3] |= (u8)(0x80u >> (0x29 & 7));
            *scene = 0x27;
            *want = 1;
            cs = C_K3_START;
        } else {
            cs = C_K3_FLAG_SET;
        }
        break;
    default:
        cs = kind == 0 ? C_DEFAULT_0 : kind == 4 ? C_DEFAULT_4 : kind == -1 ? C_DEFAULT_M1 : C_DEFAULT_101;
        break;
    }
    if (*scene >= 0) {
        if (h521e >= 0) {
            scn_want[0] = 1; /* PS1-layout: pending scene byte */
            scn_want[1] = (u8)*scene; /* PS1-layout: requested scene mode */
            for (k = 8; k < 0xC; k++)
                scn_want[k] = 0;
            zero32(scn_want, 4);
            zero32(scn_want, 0xC);
            zero32(scn_want, 0x10);
            zero32(scn_want, 0x14);
            zero32(scn_want, 0x18);
            zero32(scn_want, 0x1C);
            zero32(scn_want, 0xA4);
            for (k = 0x24; k <= 0x60; k += 4)
                zero32(scn_want, (u32)k);
        } else {
            cs = C_NEG_521E;
        }
    }
    return cs;
}

static void run_case(void) {
    u8 *ent = ps1ram + ENT_OFF;
    u8 fl[0x100], scn[0x100], ent_before[0x18], fl_want[0x100], scn_want[0x100];
    static const s16 kinds[] = {-1, 0, 1, 2, 3, 4, 0x101, 1, 2, 3};
    s16 kind = kinds[rng() % (sizeof(kinds) / sizeof(kinds[0]))];
    s32 want, got, scene, k;
    int cs;
    s16 h521e = (s16)(rng() % 4 == 0 ? -(s32)(1 + rng() % 9) : (s32)(rng() % 100));
    u8 b62 = rng() % 2 ? 0 : (u8)(1 + rng() % 5);

    for (k = 0; k < 0x18; k++)
        ent[k] = (u8)rng();
    memcpy(ent + 2 /* PS1-layout: trigger kind */, &kind, 2);
    /* random flag bytes, with the three flags the kinds test picked often enough to be both ways */
    for (k = 0; k < 0x100; k++)
        Sce_flag[k] = (u8)rng();
    for (k = 0; k < 0x100; k++)
        D_800C4C48[k] = (u8)rng();
    D_800C1B62[0] = b62;
    memcpy(Player_life, &h521e, 2);
    memcpy(fl, Sce_flag, sizeof(fl));
    memcpy(scn, D_800C4C48, sizeof(scn));
    memcpy(ent_before, ent, sizeof(ent_before));
    cs = model(kind, b62, h521e, fl, scn, &want, fl_want, scn_want, &scene);
    cnt[cs]++;
    /* a start with a negative Player_life is also a start of its kind */
    if (cs == C_NEG_521E)
        cnt[kind == 1 ? C_K1_START : kind == 2 ? C_K2_START : C_K3_START]++;
    got = Stage_trigger_request_scene((Stg_ent *)ent);
    if (got != want)
        fprintf(stderr, "Stage_trigger_request_scene: kind %d: result %d want %d\n", kind, got, want);
    FT_CHECK(got == want);
    FT_CHECK(memcmp(Sce_flag, fl_want, sizeof(fl_want)) == 0);
    FT_CHECK(memcmp(D_800C4C48, scn_want, sizeof(scn_want)) == 0);
    FT_CHECK(memcmp(ent, ent_before, sizeof(ent_before)) == 0);
}

/* The truth table: predetermined fixtures, every expected value a literal written from the asm (not computed from the inputs by the model above). The flag
 * bytes are 0x5A everywhere except byte 5, which holds flags 0x28..0x2F (0x28 = mask 0x80, 0x29 = 0x40, 0x2A = 0x20, 0x2B = 0x10, 0x2C = 0x08); the scene
 * record is 0xA5 everywhere. After a start with a non-negative Player_life the scene record is: byte 0 = 1, byte 1 = the scene, and zero at +4..+0xB, +0xC..+0x1F,
 * +0x24..+0x63 and +0xA4..+0xA7 (the words the asm clears), every other byte still 0xA5. */
typedef struct {
    const char *name;
    s16 kind;
    u8 b62;
    u8 b5;       /* flag byte 5 before */
    s16 h521e;
    s32 ret;
    u8 b5_after; /* flag byte 5 after */
    u8 scene;    /* the scene started (0: none) */
} Fx;

static const Fx fixtures[] = {
    {"kind 1: b62 0, flag 2C set: scene 0x1B", 1, 0, 0x08, 5, 1, 0x08, 0x1B},
    {"kind 1: b62 0, flag 2C set, other flags set too", 1, 0, 0xFF, 0, 1, 0xFF, 0x1B},
    {"kind 1: flag 2C clear", 1, 0, 0xF7, 5, 0, 0xF7, 0},
    {"kind 1: b62 1", 1, 1, 0x08, 5, 0, 0x08, 0},
    {"kind 1: b62 0xFF", 1, 0xFF, 0x08, 5, 0, 0x08, 0},
    {"kind 1: started with Player_life negative: no scene write", 1, 0, 0x08, -1, 1, 0x08, 0x1B},
    {"kind 1: flags 0x28 and 0x29 do not matter", 1, 0, 0xC8, 5, 1, 0xC8, 0x1B},
    {"kind 2: flag 0x28 clear: set it, scene 0x18", 2, 0, 0x00, 5, 1, 0x80, 0x18},
    {"kind 2: flag 0x28 clear, 0x29 set: still starts", 2, 0, 0x40, 5, 1, 0xC0, 0x18},
    {"kind 2: flag 0x28 clear, 0x2C set, b62 set: starts", 2, 7, 0x08, 5, 1, 0x88, 0x18},
    {"kind 2: flag 0x28 set", 2, 0, 0x80, 5, 0, 0x80, 0},
    {"kind 2: flags 0x28..0x2F set", 2, 0, 0xFF, 5, 0, 0xFF, 0},
    {"kind 2: started with Player_life negative", 2, 0, 0x00, -9, 1, 0x80, 0x18},
    {"kind 3: flag 0x29 clear: set it, scene 0x27", 3, 0, 0x00, 5, 1, 0x40, 0x27},
    {"kind 3: flag 0x29 clear, 0x28 set: still starts", 3, 0, 0x80, 5, 1, 0xC0, 0x27},
    {"kind 3: flag 0x29 set", 3, 0, 0x40, 5, 0, 0x40, 0},
    {"kind 3: flags 0x28..0x2F set", 3, 0, 0xFF, 5, 0, 0xFF, 0},
    {"kind 3: started with Player_life negative", 3, 0, 0x00, -1, 1, 0x40, 0x27},
    {"kind 0: nothing", 0, 0, 0x00, 5, 0, 0x00, 0},
    {"kind 0: nothing, flags set", 0, 0, 0xFF, 5, 0, 0xFF, 0},
    {"kind 4: nothing", 4, 0, 0x00, 5, 0, 0x00, 0},
    {"kind -1: nothing", -1, 0, 0x00, 5, 0, 0x00, 0},
    {"kind 0x101 (a byte compare would take it for 1): nothing", 0x101, 0, 0x08, 5, 0, 0x08, 0},
    {"kind 0x102 (for 2): nothing", 0x102, 0, 0x00, 5, 0, 0x00, 0},
    {"kind 0x103 (for 3): nothing", 0x103, 0, 0x00, 5, 0, 0x00, 0},
    {"kind 0x7FFF: nothing", 0x7FFF, 0, 0x08, 5, 0, 0x08, 0},
    {"kind -32768: nothing", -32768, 0, 0x08, 5, 0, 0x08, 0},
};

static void run_fixtures(void) {
    static const struct {
        u32 from, to; /* the bytes of the scene record a start clears (half-open) */
    } cleared[] = {{4, 0x20}, {0x24, 0x64}, {0xA4, 0xA8}};
    u8 *ent = ps1ram + ENT_OFF;
    unsigned f, c;

    for (f = 0; f < sizeof(fixtures) / sizeof(fixtures[0]); f++) {
        const Fx *x = &fixtures[f];
        u8 fl_want[0x100], scn_want[0x100], ent_before[0x18], fl[0x100], scn[0x100];
        u8 fl_init[0x100], scn_init[0x100], fl_model[0x100], scn_model[0x100];
        s32 got, want_model, scene_model;
        u32 k;

        memset(fl_want, 0x5A, sizeof(fl_want));
        memset(scn_want, 0xA5, sizeof(scn_want));
        fl_want[5] = x->b5_after;
        if (x->scene != 0 && x->h521e >= 0) {
            scn_want[0] = 1;
            scn_want[1] = x->scene;
            for (c = 0; c < sizeof(cleared) / sizeof(cleared[0]); c++)
                for (k = cleared[c].from; k < cleared[c].to; k++)
                    scn_want[k] = 0;
        }
        for (k = 0; k < 0x18; k++)
            ent[k] = (u8)(0x30 + k);
        memcpy(ent + 2 /* PS1-layout: trigger kind */, &x->kind, 2);
        memset(Sce_flag, 0x5A, 0x100);
        Sce_flag[5] = x->b5;
        memset(D_800C4C48, 0xA5, 0x100);
        D_800C1B62[0] = x->b62;
        memcpy(Player_life, &x->h521e, 2);
        memcpy(ent_before, ent, sizeof(ent_before));
        /* the asm model on this same input: it must give the literal row (result, flag bytes, scene record), and so must the C */
        memcpy(fl_init, Sce_flag, sizeof(fl_init));
        memcpy(scn_init, D_800C4C48, sizeof(scn_init));
        model(x->kind, x->b62, x->h521e, fl_init, scn_init, &want_model, fl_model, scn_model, &scene_model);
        if (want_model != x->ret || memcmp(fl_model, fl_want, sizeof(fl_model)) != 0 || memcmp(scn_model, scn_want, sizeof(scn_model)) != 0 ||
            scene_model != (x->scene != 0 ? (s32)x->scene : -1))
            fprintf(stderr, "Stage_trigger_request_scene fixture \"%s\": the asm model disagrees with the row: result %d want %d, flags %s, scene %s\n", x->name,
                    want_model, x->ret, memcmp(fl_model, fl_want, sizeof(fl_model)) ? "differ" : "ok", memcmp(scn_model, scn_want, sizeof(scn_model)) ? "differ" : "ok");
        FT_CHECK(want_model == x->ret);
        FT_CHECK(memcmp(fl_model, fl_want, sizeof(fl_model)) == 0);
        FT_CHECK(memcmp(scn_model, scn_want, sizeof(scn_model)) == 0);
        FT_CHECK(scene_model == (x->scene != 0 ? (s32)x->scene : -1));
        got = Stage_trigger_request_scene((Stg_ent *)ent);
        memcpy(fl, Sce_flag, sizeof(fl));
        memcpy(scn, D_800C4C48, sizeof(scn));
        if (got != x->ret || memcmp(fl, fl_want, sizeof(fl)) != 0 || memcmp(scn, scn_want, sizeof(scn)) != 0)
            fprintf(stderr, "Stage_trigger_request_scene fixture \"%s\": result %d want %d, flags %s, scene %s\n", x->name, got, x->ret,
                    memcmp(fl, fl_want, sizeof(fl)) ? "differ" : "ok", memcmp(scn, scn_want, sizeof(scn)) ? "differ" : "ok");
        FT_CHECK(got == x->ret);
        FT_CHECK(memcmp(fl, fl_want, sizeof(fl)) == 0);
        FT_CHECK(memcmp(scn, scn_want, sizeof(scn)) == 0);
        FT_CHECK(memcmp(fl, fl_model, sizeof(fl)) == 0);
        FT_CHECK(memcmp(scn, scn_model, sizeof(scn)) == 0);
        FT_CHECK(memcmp(ent, ent_before, sizeof(ent_before)) == 0);
    }
}

void functest_Stage_trigger_request_scene(void) {
    u8 sv_fl[0x100], sv_scn[0x100], sv_ent[0x18], sv_b62 = D_800C1B62[0], sv_521e[2];
    int i;
    unsigned miss = 0;

    memcpy(sv_fl, Sce_flag, sizeof(sv_fl));
    memcpy(sv_scn, D_800C4C48, sizeof(sv_scn));
    memcpy(sv_ent, ps1ram + ENT_OFF, sizeof(sv_ent));
    memcpy(sv_521e, Player_life, 2);
    run_fixtures();
    for (i = 0; i < 4000; i++)
        run_case();
    for (i = 0; i < C_N; i++)
        if (cnt[i] < 20) {
            fprintf(stderr, "Stage_trigger_request_scene: named case %d reached only %u times\n", i, cnt[i]);
            miss++;
        }
    FT_CHECK(miss == 0);
    memcpy(Sce_flag, sv_fl, sizeof(sv_fl));
    memcpy(D_800C4C48, sv_scn, sizeof(sv_scn));
    memcpy(ps1ram + ENT_OFF, sv_ent, sizeof(sv_ent));
    D_800C1B62[0] = sv_b62;
    memcpy(Player_life, sv_521e, 2);
}
