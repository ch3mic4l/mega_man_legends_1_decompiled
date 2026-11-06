/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and values chosen by hand. */
/* Equivalence test of the FUNCTIONAL `Camera_move_start_scene_hold` (src/main/game_80037534.c): the camera move that holds the scene first. The expectation is
 * the asm (Camera_move_start_scene_hold.s):
 *
 *   - `lbu` of D_800C4C49 (zero-extended), then 0xFF stored there; `lbu` of D_800C4C48 (zero-extended), then 1 stored there;
 *   - the two old bytes go to D_80098674 (old +0x49) and D_80098670 (old +0x48) as whole words (sw), so a byte 0x9A becomes 0x0000009A, not 0xFFFFFF9A;
 *   - then `jal Camera_move_start` with a0..a3 unchanged (no register touched before the call).
 * Camera_move_start is defined in the same object, so ld --wrap cannot reach the call: the oracle of its effects is a direct call of the real
 * Camera_move_start with the same four arguments from the same seeded state (it does not read the scene bytes or the two saved words). The test compares
 * the whole camera block (D_800A3958 .. +0xC0), D_80097D2C, D_800B55FD, the scene bytes and the two words. That the helper is called exactly once is not
 * observable (a second call leaves the same state). Several yaw cases (goal below / above the current yaw, the short-way rule both ways, yaw with high bits)
 * show the arguments arrive unchanged. st0d's func_8010757C run in Camera_move_start.c reaches this function with scene bytes below 0x80 only.
 * wraps.c wraps the function (ft_hook_camera_hold, NULL here), so the test calls `__real_Camera_move_start_scene_hold`. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Camera_move_start(s32 *target, s32 dist, s32 yaw, s32 pitch);
void __real_Camera_move_start_scene_hold(s32 *target, s32 dist, s32 yaw, s32 pitch);

#define CAM 0x000A3958u   /* D_800A3958, the camera block */
#define CAMLEN 0xC0u
#define G2C 0x00097D2Cu   /* D_80097D2C */
#define B55FD 0x000B55FDu /* D_800B55FD */
#define SCENE 0x000C4C48u /* D_800C4C48; D_800C4C49 at +1 */
#define SV70 0x00098670u  /* D_80098670 */
#define SV74 0x00098674u  /* D_80098674 */

typedef struct {
    u8 cam[CAMLEN];
    u32 g2c, sv70, sv74;
    u8 b55fd, s48, s49, s4a, s47;
} Snap;

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static void setup(u32 cur_yaw, u8 s48, u8 s49) {
    u32 i;

    for (i = 0; i < CAMLEN; i++) {
        ps1ram[CAM + i] = (u8)(0x31 + i * 7);
    }
    wr32(CAM + 0x0C, 0x00000123u);
    wr32(CAM + 0x10, cur_yaw);
    wr32(CAM + 0x14, 0xFFFFFE00u);
    wr32(G2C, 0x5555AAAAu);
    ps1ram[B55FD] = 0x77;
    ps1ram[SCENE - 1] = 0x11; /* neighbours of the scene bytes stay */
    ps1ram[SCENE] = s48;
    ps1ram[SCENE + 1] = s49;
    ps1ram[SCENE + 2] = 0x22;
    wr32(SV70, 0xAAAAAAAAu);
    wr32(SV74, 0xBBBBBBBBu);
}

static void snap(Snap *s) {
    memcpy(s->cam, ps1ram + CAM, CAMLEN);
    s->g2c = rd32(G2C);
    s->sv70 = rd32(SV70);
    s->sv74 = rd32(SV74);
    s->b55fd = ps1ram[B55FD];
    s->s47 = ps1ram[SCENE - 1];
    s->s48 = ps1ram[SCENE];
    s->s49 = ps1ram[SCENE + 1];
    s->s4a = ps1ram[SCENE + 2];
}

static void run_case(u32 cur_yaw, s32 dist, s32 yaw, s32 pitch, u8 s48, u8 s49) {
    s32 target[4] = {0x00012345, -0x0000ABCD, 0x7FFF0001, 0x0000F00D};
    s32 tgt2[4];
    Snap want, got;
    u32 i;
    int bad = 0;

    /* the oracle: the asm's own stores by hand, then the real Camera_move_start */
    setup(cur_yaw, s48, s49);
    ps1ram[SCENE + 1] = 0xFF;
    ps1ram[SCENE] = 1;
    wr32(SV74, s49);
    wr32(SV70, s48);
    memcpy(tgt2, target, sizeof tgt2);
    Camera_move_start(tgt2, dist, yaw, pitch);
    snap(&want);

    setup(cur_yaw, s48, s49);
    memcpy(tgt2, target, sizeof tgt2);
    __real_Camera_move_start_scene_hold(tgt2, dist, yaw, pitch);
    snap(&got);

    for (i = 0; i < CAMLEN; i++) {
        if (want.cam[i] != got.cam[i] && bad++ < 8) {
            printf("  scene_hold: cam +0x%02X want %02X got %02X\n", i, want.cam[i], got.cam[i]);
        }
    }
    if (want.g2c != got.g2c || want.sv70 != got.sv70 || want.sv74 != got.sv74 || want.b55fd != got.b55fd || want.s47 != got.s47 || want.s48 != got.s48 ||
        want.s49 != got.s49 || want.s4a != got.s4a) {
        printf("  scene_hold (%02X,%02X): 70 %08X/%08X 74 %08X/%08X 48 %02X/%02X 49 %02X/%02X\n", s48, s49, want.sv70, got.sv70, want.sv74, got.sv74, want.s48,
               got.s48, want.s49, got.s49);
        bad++;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(memcmp(tgt2, target, sizeof target) == 0); /* the target is read only */
    /* literal expectations of the asm's own part */
    FT_CHECK(got.s48 == 1 && got.s49 == 0xFF);
    FT_CHECK(got.sv70 == (u32)s48 && got.sv74 == (u32)s49);
    /* and of the arguments that reach Camera_move_start */
    FT_CHECK(rd32(CAM + 0x3C) == (u32)dist && rd32(CAM + 0x44) == (u32)pitch);
    FT_CHECK(rd32(CAM + 0x88) == (u32)target[0] && rd32(CAM + 0x94) == (u32)target[3]);
}

void functest_main_Camera_move_start_scene_hold(void) {
    /* scene bytes with bit 7 set (zero extension) and below 0x80 */
    run_case(0x00000400u, 0x1800, 0x00000C00, 0x0000006C, 0x9A, 0xC3);
    run_case(0x00000400u, 0x1800, 0x00000C00, 0x0000006C, 0x12, 0x34);
    run_case(0x00000400u, 0x1800, 0x00000C00, 0x0000006C, 0x00, 0x00);
    run_case(0x00000400u, 0x1800, 0x00000C00, 0x0000006C, 0xFF, 0x80);
    /* goal below the current yaw, both sides of the half turn */
    run_case(0x00000F00u, -0x300, 0x00000100, -0x40, 0x81, 0x01);
    run_case(0x00000900u, 0x200, 0x00000500, 0x7FFFFFFF, 0x01, 0xFE);
    /* goal above, both sides; a yaw with high bits (masked) and a current yaw word with high bits */
    run_case(0x00000100u, 0x10, 0x7FFFFF00, 0, 0xC0, 0x7F);
    run_case(0xFFFF0200u, 0x10, 0x00000300, (s32)(1u << 31), 0x55, 0xAA);
    printf("Camera_move_start_scene_hold: done\n");
}
