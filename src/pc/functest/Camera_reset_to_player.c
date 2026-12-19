/* Equivalence test of `Camera_reset_to_player` (src/main/game_80037534.c, MATCHING since m7-swfix17): resets the camera block's words and copies the player's position
 * (the three halfwords Player_work_pos, D_800B51C6, D_800B51C8) into the camera's three position triples (words D_800A39E0/E4/E8, Camera_eye_target/C4/C8,
 * Camera_follow_position/A4/A8) and the player's yaw halfword D_800B5206 plus 0x800 into the camera yaw word Camera_yaw.
 * The expectation comes from the original asm, read instruction by instruction (Camera_reset_to_player.s of the matching build's split):
 *
 *   - the four halfwords are loaded first, each with a sign-extending halfword load (x = Player_work_pos, y = D_800B51C6, z = D_800B51C8,
 *     w = D_800B5206), so a negative halfword gives a negative 32-bit value;
 *   - constants: D_800A396C = 0x30 and Camera_follow_distance = 0x200 and D_800A3964 = 0x200 and D_800A39B4 = 0x96 (words); Camera_blend_ticks = -1 (a byte store of 0xFF);
 *     D_800A3959 = 0 and Player_camera_probe_mode = 0 (byte stores of zero);
 *   - the sign-extended x goes as a word to D_800A39E0, Camera_eye_target and Camera_follow_position; y to D_800A39E4, D_800A39C4, Camera_follow_position_y; z to D_800A39E8,
 *     D_800A39C8, Camera_follow_position_z (the word at each: the triples are at offsets 0x40, 0x20 and 0 of a block starting at Camera_follow_position);
 *   - the yaw word Camera_yaw is the sign-extended w plus 0x800 as a 32-bit word (addiu on the full register, stored with a word store: a w of
 *     0x7FFF gives 0x87FF, -0x8000 gives -0x7800, the sum is not truncated to 16 bits);
 *   - no input is written, nothing else is stored, nothing is returned.
 *
 * Two independent expectations per call: (1) by construction: the expected image is the snapshot with each output location set by an explicit
 * (RAM offset, width, value) table, the values derived from the inputs by arithmetic (the halfword sign-extended through int16_t, the yaw as
 * a plain sum); (2) `asm_model()`, the asm's order (loads, then the stores) on shadow copies. Neither calls the C. Synthetic data in `ps1ram`
 * at the symbols' offsets: four areas (the camera block around the outputs, the words at Camera_follow_distance, the bytes at Player_camera_probe_mode, the player
 * block with the four input halfwords), every byte a sentinel (neither 0, 0x30, 0x96 nor 0xFF, so each store changes a byte and no output can
 * hide behind the fill); the full images are compared, so a misplaced, missing, widened or stray store, a changed input and a crossed source
 * all show. Inputs: every combination of 12 edge halfwords (0, 1, -1, 0x7FFF, -0x8000, 0x7FF, 0x800, -0x800, 0x1234, -0x1235, 0x00FF, 0x8001) on
 * the four inputs, and random ones. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void Camera_reset_to_player(void);

#define X_OFF 0x000B51C4u /* Player_work_pos: the position halfwords x, y, z at +0, +2, +4 */
#define Y_OFF 0x000B51C6u
#define Z_OFF 0x000B51C8u
#define W_OFF 0x000B5206u /* D_800B5206: the yaw halfword */

enum { A_CAM, A_97D, A_55F, A_PLAYER, A_COUNT };
static const struct {
    u32 base, len;
} AREA[A_COUNT] = {
    {0x000A3900u, 0x100u}, /* the camera block: D_800A3959 .. D_800A39E8 */
    {0x00097D00u, 0x40u},  /* Camera_follow_distance */
    {0x000B55C0u, 0x40u},  /* Player_camera_probe_mode */
    {0x000B5180u, 0x100u}, /* Player_work_pos .. D_800B5206 */
};

static u8 shadow[A_COUNT][0x100];
static u8 want[A_COUNT][0x100];

static u32 rng_state = 0x39820u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* writes `n` bytes of `v` at RAM offset `off` into the image set `img` (the area is found by the offset) */
static void put(u8 img[A_COUNT][0x100], u32 off, u32 v, unsigned n) {
    unsigned a;
    for (a = 0; a < A_COUNT; a++)
        if (off >= AREA[a].base && off + n <= AREA[a].base + AREA[a].len) {
            memcpy(&img[a][off - AREA[a].base], &v, n); /* little-endian: the low n bytes */
            return;
        }
    fprintf(stderr, "Camera_reset_to_player test: offset 0x%X outside the areas\n", off);
    FT_CHECK(0);
}

static s32 get_h(u8 img[A_COUNT][0x100], u32 off) {
    int16_t h;
    memcpy(&h, &img[A_PLAYER][off - AREA[A_PLAYER].base], 2);
    return h; /* sign-extended */
}

/* the asm on shadow images: the four loads, then the stores in the asm's order */
static void asm_model(u8 img[A_COUNT][0x100]) {
    s32 v1 = get_h(img, X_OFF), a0 = get_h(img, Y_OFF), a1 = get_h(img, Z_OFF), a2 = get_h(img, W_OFF);

    put(img, 0x000A396Cu, 0x30, 4);
    put(img, 0x00097D2Cu, 0x200, 4);
    put(img, 0x000A3964u, 0x200, 4);
    put(img, 0x000A3962u, 0xFFu, 1);
    put(img, 0x000A3959u, 0, 1);
    put(img, 0x000B55FDu, 0, 1);
    put(img, 0x000A39B4u, 0x96, 4);
    a2 += 0x800;
    put(img, 0x000A39E0u, (u32)v1, 4);
    put(img, 0x000A39C0u, (u32)v1, 4);
    put(img, 0x000A39A0u, (u32)v1, 4);
    put(img, 0x000A39E4u, (u32)a0, 4);
    put(img, 0x000A39C4u, (u32)a0, 4);
    put(img, 0x000A39A4u, (u32)a0, 4);
    put(img, 0x000A39E8u, (u32)a1, 4);
    put(img, 0x000A39C8u, (u32)a1, 4);
    put(img, 0x000A39A8u, (u32)a1, 4);
    put(img, 0x000A3968u, (u32)a2, 4);
}

/* every byte of the areas nonzero, not 0x30, 0x96 or 0xFF, distinct per case */
static void fill(u32 tag) {
    unsigned a;
    u32 i;
    for (a = 0; a < A_COUNT; a++)
        for (i = 0; i < AREA[a].len; i++)
            ps1ram[AREA[a].base + i] = (u8)(((i * 0x2F + tag * 0x51 + a * 0x13) & 0x1F) | 0x40);
}

static void run_case(s16 x, s16 y, s16 z, s16 w, u32 tag) {
    unsigned a;
    int ok = 1;
    u32 xs = (u32)(int32_t)x, ys = (u32)(int32_t)y, zs = (u32)(int32_t)z;
    u32 yaw = (u32)((int32_t)w + 0x800);

    fill(tag);
    memcpy(ps1ram + X_OFF, &x, 2);
    memcpy(ps1ram + Y_OFF, &y, 2);
    memcpy(ps1ram + Z_OFF, &z, 2);
    memcpy(ps1ram + W_OFF, &w, 2);
    for (a = 0; a < A_COUNT; a++) {
        memcpy(shadow[a], ps1ram + AREA[a].base, AREA[a].len);
        memcpy(want[a], shadow[a], AREA[a].len);
    }

    /* by construction: an explicit table of (offset, width, value) */
    {
        static const struct {
            u32 off;
            unsigned n;
            int src; /* 0 const, 1 x, 2 y, 3 z, 4 yaw */
            u32 val;
        } OUT[] = {
            {0x000A396Cu, 4, 0, 0x30u},   {0x00097D2Cu, 4, 0, 0x200u},  {0x000A3964u, 4, 0, 0x200u},  {0x000A3962u, 1, 0, 0xFFu},
            {0x000A3959u, 1, 0, 0u},      {0x000B55FDu, 1, 0, 0u},      {0x000A39B4u, 4, 0, 0x96u},   {0x000A39E0u, 4, 1, 0},
            {0x000A39C0u, 4, 1, 0},       {0x000A39A0u, 4, 1, 0},       {0x000A39E4u, 4, 2, 0},       {0x000A39C4u, 4, 2, 0},
            {0x000A39A4u, 4, 2, 0},       {0x000A39E8u, 4, 3, 0},       {0x000A39C8u, 4, 3, 0},       {0x000A39A8u, 4, 3, 0},
            {0x000A3968u, 4, 4, 0},
        };
        unsigned k;
        for (k = 0; k < sizeof(OUT) / sizeof(OUT[0]); k++) {
            u32 v = OUT[k].src == 0 ? OUT[k].val : OUT[k].src == 1 ? xs : OUT[k].src == 2 ? ys : OUT[k].src == 3 ? zs : yaw;
            put(want, OUT[k].off, v, OUT[k].n);
        }
    }

    for (a = 0; a < A_COUNT; a++)
        memcpy(shadow[a], ps1ram + AREA[a].base, AREA[a].len);
    asm_model(shadow);
    for (a = 0; a < A_COUNT; a++)
        FT_CHECK(memcmp(shadow[a], want[a], AREA[a].len) == 0);

    Camera_reset_to_player();

    for (a = 0; a < A_COUNT; a++) {
        int same = memcmp(ps1ram + AREA[a].base, want[a], AREA[a].len) == 0;
        if (!same) {
            u32 j;
            ok = 0;
            fprintf(stderr, "Camera_reset_to_player(x %d y %d z %d w %d): area %u differs\n", x, y, z, w, a);
            for (j = 0; j < AREA[a].len; j++)
                if (ps1ram[AREA[a].base + j] != want[a][j]) {
                    fprintf(stderr, "  +0x%X (0x%X): got 0x%02X want 0x%02X\n", j, AREA[a].base + j, ps1ram[AREA[a].base + j], want[a][j]);
                    break;
                }
        }
        FT_CHECK(same);
    }
    (void)ok;
}

void functest_Camera_reset_to_player(void) {
    static const s16 EDGE[] = {0, 1, -1, 0x7FFF, -0x8000, 0x7FF, 0x800, -0x800, 0x1234, -0x1235, 0x00FF, (s16)0x8001};
    unsigned i, j, k, l, n = sizeof(EDGE) / sizeof(EDGE[0]);
    u32 tag = 1;

    for (i = 0; i < 4; i++) {
        memset(ps1ram + AREA[i].base, 0, AREA[i].len);
    }

    /* every edge combination of the four inputs */
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++)
            for (k = 0; k < n; k++)
                for (l = 0; l < n; l++)
                    run_case(EDGE[i], EDGE[j], EDGE[k], EDGE[l], tag++);

    /* four different values: a crossed source shows */
    run_case(0x0111, 0x0222, 0x0333, 0x0444, tag++);
    run_case(-0x0111, 0x0222, -0x0333, 0x0444, tag++);

    /* random */
    for (k = 0; k < 4000; k++) {
        u32 a = rng(), b = rng();
        run_case((s16)a, (s16)(a >> 16), (s16)b, (s16)(b >> 16), tag++);
    }
}
