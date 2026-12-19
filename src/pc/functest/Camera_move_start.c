/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, script bytes and values derived by hand from the asm and the C. */
/* Coverage of the camera helper `Camera_move_start` (src/main/game_80037534.c) as its two callers in C use it (m7-card-t9zy review P1): `Moji_cmd_A5_aim_camera` (main, the Moji script command that aims
 * the camera) and `st03__Stg_step_city_gate_unlock_scene` (the title controller's state 0). Both build a target vector of three words on their stack and pass it; the helper copies FOUR words (a Vec16, the
 * struct assignment at CAMW(0x88)), so a three-word buffer is a stack over-read (AddressSanitizer: stack-buffer-overflow, READ of size 16) and the fourth camera word comes from unrelated host
 * stack storage. The callers now declare four words and set the fourth through PS1_RESIDUE (zero on the host; the PS1 keeps its residue). This test runs the real callers into the real helper
 * on synthetic data (the real Bearing_between_svec, Camera_is_blending and Moji_read_u16 too; no double) and checks the camera block they leave:
 *
 *   - CAMW(0x88..0x90) = the target's three words, CAMW(0x94) = 0 (the residue word, zero on the host: on the old code it is whatever the host stack held, normally not zero);
 *   - CAMW(0x3C) = the distance, CAMW(0x40) / CAMW(0x28) = the goal yaw and the current yaw after the short-way-round rule, CAMW(0x44) = the pitch;
 *   - the defaults the helper loads (byte +1 = 1, +0xA = 0x40, +9 = 0xFC, Camera_follow_distance = 0x200, +0x24 = +0xC, +0x2C = +0x14) and the copy of +0x48..+0x57 to +0x68..+0x77;
 *   - the caller's own effects (the script's flags, the position step and the byte stored at D_800987B0 + 1 for Moji_cmd_A5_aim_camera; the player flags and the state step for func_8010263C).
 * The values are literal (hand-derived); the bearing Bearing_between_svec is checked only through the straight-ahead cases (dx = 0: 0x800 for a player ahead in z), where it is exact.
 * The third caller is st0d's `func_8010757C` (the stage object's look at the player; t9zz2 review P1 of m7-card-t9zz): it kept a `s32 v[3]` until the same change (bdb3f6f6),
 * so the run through it is the one that reads past a three-word buffer; its own effects (the record's +0x348 group, the player's flags, the scene bytes saved by Camera_move_start_scene_hold) are checked too.
 * Under `make pc-san-test` every function test runs with ASan: on the old code (a `s32 look[3]` in both callers) this test stops with the stack-buffer-overflow report, and in a plain
 * build it fails the CAMW(0x94) == 0 check whenever the stack word is not zero.
 * m7-winproof1 adds three more callers. Route-attack's only Linux/Windows RAM difference (Camera_work +0x94, checkpoints 261-274; Windows held a
 * pointer's high half, 0x00007FF6) came from st05's `St05_step_paprika_camera_hold`: its `s32 look_at[4]` never set the fourth word (a gdb access
 * watchpoint on +0x94 between the two checkpoints named it). A sweep of every caller found two `[3]` buffers read past: st06's
 * `Stg_city_hall_step_scene` (`target`) and st08's `St08_step_painter_talk_camera_on_kind_50` (`cam`). All three now zero the fourth word through
 * PS1_RESIDUE. On Linux x86-64 the paprika case (after dirty_stack) and the city-hall case fail before the fix; the painter case's read past
 * `cam[3]` lands on a frame word that is zero there, so it fails before only where that word is not zero (and under ASan). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "mojislot.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 Moji_cmd_A5_aim_camera(MojiSlot *slot);
void st03__Stg_step_city_gate_unlock_scene(void *ctl); /* a StgRec * in the overlay (a TitleCtl record) */
void st0d__Stg_near_mode7_camera_begin(void *rec);  /* a StgRec * in the overlay */
void st06__Stg_city_hall_step_scene(void *scene);   /* a StgRec * in the overlay */
void st05__St05_step_paprika_camera_hold(StgRec *obj);
void st08__St08_step_painter_talk_camera_on_kind_50(StgRec *rec);

#define CAM 0x000A3958u    /* Camera_work, the camera block; CAMW(off) = the word at CAM + off */
#define G2C 0x00097D2Cu    /* Camera_follow_distance */
#define Q 0x000987B0u      /* D_800987B0, the request record */
#define PTR_B8 0x000987B8u /* D_800987B8, the pointer to the script's target */
#define SCENE 0x000C4C48u  /* D_800C4C48 (scene flag byte) */
#define PL 0x000B51B0u     /* the player record; pos at +0x14, f00 at +0, fBD at +0xBD */
#define CB34 0x0011CB34u   /* st03 St03_spawned_slot_1_actor (the first actor's address) */

#define SLOT 0x00130000u   /* the Moji slot */
#define SCRIPT 0x00130100u /* its script */
#define TARGET 0x00130200u /* the script's target: three halfwords */
#define ACTOR 0x00130300u  /* the title actor: halfwords at +0x14, +0x16, +0x18 */
#define CTL 0x00130400u    /* the title controller record */
#define REC 0x00130800u   /* the st0d stage object record (0x400 bytes: its +0x348 group is the last) */
#define HALL 0x00130C00u  /* the st06 City Hall scene record (f05 at +5, f24 at +0x24) */
#define LEAD 0x00130E00u  /* its lead actor (StgRec: pos at +0x14) */
#define A58 0x00098A58u   /* D_80098A58: bit 0x08000000 set holds the scene's step 1 */
#define POOL 0x0009F108u  /* D_8009F108: the 16 actor slots of 0x3C0 bytes St08_find_actor_kind_50 searches (byte 0 live, byte 2 the kind) */
#define PAP 0x00131000u   /* st05's Paprika record (0x400 bytes: f180[0] at +0x180) */
#define PAINT 0x00131400u /* st08's painter record (state at +0xA) */
#define ANIM 0x00131800u  /* a self-pointing block that stands in for Paprika's animation tables */

/* fills a stretch of the host stack below the caller with a non-zero byte, so an unset or over-read stack word the callee copies is not zero */
static void __attribute__((noinline)) dirty_stack(void) {
    volatile u8 buf[8192];
    u32 i;

    for (i = 0; i < sizeof(buf); i++)
        buf[i] = 0xA5;
}

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void wr16(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
    ps1ram[off + 1] = (u8)(v >> 8);
}
static u32 camw(u32 off) {
    return rd32(CAM + off);
}

/* the camera block and the neighbours the helper reads or writes: every byte a sentinel, then the inputs the helper loads */
static void seed_camera(u32 cur_yaw_word) {
    u32 i;

    for (i = 0; i < 0x100; i++)
        ps1ram[CAM - 0x20u + i] = (u8)(0x5A ^ i);
    wr32(G2C, 0x1F1F1F1Fu);
    ps1ram[0x000B55FDu] = 0x77;
    wr32(CAM + 0xC, 0x0C0C0C0Cu);
    wr32(CAM + 0x10, cur_yaw_word);
    wr32(CAM + 0x14, 0x30); /* D_800A396C: the pitch base the callers add to */
    for (i = 0; i < 16; i++)
        ps1ram[CAM + 0x48 + i] = (u8)(0xC0 + i); /* the current position vector, copied to +0x68 */
    for (i = 0; i < 16; i++)
        ps1ram[CAM + 0x68 + i] = 0xEE;
    for (i = 0; i < 16; i++)
        ps1ram[CAM + 0x88 + i] = 0xDD; /* the target vector the helper overwrites (all four words) */
}

static void seed_player(s32 x, s32 y, s32 z) {
    memset(ps1ram + PL, 0, 0x100);
    wr16(PL + 0x14, (u32)x);
    wr16(PL + 0x16, (u32)y);
    wr16(PL + 0x18, (u32)z);
}

/* what the helper must leave, for the target (tx, ty, tz), distance, goal yaw (already masked: 0..0xFFF), pitch; cur is the yaw word's low 12 bits before the call */
static void check_camera(const char *who, s32 tx, s32 ty, s32 tz, s32 dist, s32 yaw, s32 pitch, s32 cur) {
    s32 want_goal = yaw, want_cur = cur;
    int i, ok = 1;

    /* the short way round: more than half a turn apart moves one of the two by a full turn */
    if (yaw < cur) {
        if (yaw - (cur - 0x1000) < cur - yaw)
            want_goal = yaw + 0x1000;
    } else {
        if (cur - (yaw - 0x1000) < yaw - cur)
            want_cur = cur + 0x1000;
    }
    FT_CHECK((s32)camw(0x88) == tx);
    FT_CHECK((s32)camw(0x8C) == ty);
    FT_CHECK((s32)camw(0x90) == tz);
    FT_CHECK(camw(0x94) == 0); /* the residue word: zero on the host */
    FT_CHECK((s32)camw(0x3C) == dist);
    FT_CHECK((s32)camw(0x40) == want_goal);
    FT_CHECK((s32)camw(0x28) == want_cur);
    FT_CHECK((s32)camw(0x44) == pitch);
    FT_CHECK(ps1ram[CAM + 1] == 1);
    FT_CHECK(ps1ram[CAM + 0xA] == 0x40);
    FT_CHECK(ps1ram[CAM + 9] == 0xFC);
    FT_CHECK(rd32(G2C) == 0x200);
    FT_CHECK(ps1ram[0x000B55FDu] == 0);
    FT_CHECK(camw(0x24) == 0x0C0C0C0Cu);
    FT_CHECK(camw(0x2C) == 0x30);
    for (i = 0; i < 16; i++)
        ok &= ps1ram[CAM + 0x68 + i] == (u8)(0xC0 + i);
    if (!ok)
        fprintf(stderr, "%s: the +0x48 vector was not copied to +0x68\n", who);
    FT_CHECK(ok);
}

/* Moji_cmd_A5_aim_camera with the scene flag set (the Camera_move_start arm): the player is ahead of the target in z (dx = 0), so the bearing is 0x800 */
static void run_moji(u32 cur_yaw_word) {
    MojiSlot *slot = (MojiSlot *)(ps1ram + SLOT);
    s32 cur = (s32)(cur_yaw_word & 0xFFF);
    s32 ret;

    memset(ps1ram + SLOT, 0, 0xC4);
    seed_camera(cur_yaw_word);
    seed_player(100, 7, 400);
    wr16(TARGET, 100); /* target x, y, z */
    wr16(TARGET + 2, 0xFFC0); /* -64 */
    wr16(TARGET + 4, 50);
    wr16(TARGET + 6, 0x4242);
    wr32(PTR_B8, PS1_KSEG0_BASE | TARGET);
    ps1ram[SCENE] = 1;
    memset(ps1ram + SCRIPT, 0, 0x20);
    wr16(SCRIPT + 1, 0x00A5);  /* stored as a byte at D_800987B0 + 1 */
    wr16(SCRIPT + 3, 0x0200);  /* distance */
    wr16(SCRIPT + 5, 0x0030);  /* added to the bearing */
    wr16(SCRIPT + 7, 0x0010);  /* added to the pitch base */
    wr16(SCRIPT + 9, 0xFFB0);  /* height: -0x50 */
    ps1ram[Q + 1] = 0;
    wr32(SLOT + 0x6C, PS1_KSEG0_BASE | SCRIPT);

    ret = Moji_cmd_A5_aim_camera(slot);
    FT_CHECK(ret == 0); /* Camera_is_blending: the helper sets the byte +0xA to 0x40 (bit 7 clear), so the move is not finished */
    check_camera("Moji_cmd_A5_aim_camera", 100, -64 - 0x50, 50, 0x200, 0x830, 0x30 + 0x10, cur);
    FT_CHECK(ps1ram[Q + 1] == 0xA5);
    FT_CHECK(rd32(SLOT) == 0x11010000u);
    FT_CHECK(rd32(SLOT + 0x6C) == (PS1_KSEG0_BASE | SCRIPT));

    /* finished (byte +0xA negative): the flags drop 0x11000000 and the script steps 0xB */
    ps1ram[CAM + 0xA] = 0xFF;
    ret = Moji_cmd_A5_aim_camera(slot);
    FT_CHECK(ret == 1);
    FT_CHECK(rd32(SLOT) == 0x00010000u);
    FT_CHECK(rd32(SLOT + 0x6C) == (PS1_KSEG0_BASE | (SCRIPT + 0xB)));
}

/* st03's title controller, state 0: the camera aims at the first actor (target = its x, y - 0x50, z), distance 0x12C, yaw = the bearing + 0x20, pitch = D_800A396C + 0x61 */
static void run_title(u32 cur_yaw_word) {
    s32 cur = (s32)(cur_yaw_word & 0xFFF);

    memset(ps1ram + CTL, 0, 0xA8);
    seed_camera(cur_yaw_word);
    seed_player(100, 7, 400);
    memset(ps1ram + ACTOR, 0, 0x40);
    wr16(ACTOR + 0x14, 100);
    wr16(ACTOR + 0x16, 0xFFC0); /* -64 */
    wr16(ACTOR + 0x18, 50);
    wr16(ACTOR + 0x1A, 0x4242);
    wr32(CB34, PS1_KSEG0_BASE | ACTOR);
    ps1ram[PL + 0xBD] = 0x01;
    ps1ram[PL] = 0xFF;

    st03__Stg_step_city_gate_unlock_scene(ps1ram + CTL);
    check_camera("Stg_step_city_gate_unlock_scene", 100, -64 - 0x50, 50, 0x12C, 0x820, 0x30 + 0x61, cur);
    FT_CHECK(ps1ram[PL + 0xBD] == 0x41);
    FT_CHECK(ps1ram[PL] == 0xFD);
    FT_CHECK(ps1ram[CTL + 6] == 1);
}

/* st0d's Stg_near_mode7_camera_begin: the object looks at the player. Target = the object's position with y - 0x30, distance 0x100, yaw = the bearing from the object to the player (0x800: the player is
 * ahead in z, dx = 0), pitch = D_800A396C + 0x6C. Camera_move_start_scene_hold first saves the scene bytes (Scene_mode to Camera_held_scene_mode, D_800C4C48 to Camera_held_scene_byte), sets Scene_mode = 0xFF and D_800C4C48 = 1. */
static void run_stg_anim(u32 cur_yaw_word) {
    s32 cur = (s32)(cur_yaw_word & 0xFFF);

    memset(ps1ram + REC, 0, 0x400);
    seed_camera(cur_yaw_word);
    seed_player(100, 7, 400);
    ps1ram[PL] = 0xFF;
    wr16(REC + 0x14, 100); /* position x, y, z */
    wr16(REC + 0x16, 0xFFC0); /* -64 */
    wr16(REC + 0x18, 50);
    wr16(REC + 0x56, 0x123);  /* f56: copied to the +0x348 group's +4 */
    ps1ram[REC + 0xAC] = 0x5C;
    ps1ram[REC + 0x02] = 0x11; /* Stg_near_stand_anim(0x11) = 1 */
    ps1ram[REC + 0x348 + 3] = 4; /* the counter */
    ps1ram[SCENE] = 0x12;
    ps1ram[SCENE + 1] = 0x34;
    wr32(0x00098670u, 0xAAAAAAAAu);
    wr32(0x00098674u, 0xBBBBBBBBu);

    st0d__Stg_near_mode7_camera_begin(ps1ram + REC);
    check_camera("st0d Stg_near_mode7_camera_begin", 100, -64 - 0x30, 50, 0x100, 0x800, 0x30 + 0x6C, cur);
    FT_CHECK(ps1ram[PL] == 0xFD);
    FT_CHECK(ps1ram[0x000B51B9u] == 0x10);
    FT_CHECK(ps1ram[0x000B51BAu] == 0);
    FT_CHECK(ps1ram[SCENE] == 1);
    FT_CHECK(ps1ram[SCENE + 1] == 0xFF);
    FT_CHECK(rd32(0x00098670u) == 0x12);
    FT_CHECK(rd32(0x00098674u) == 0x34);
    FT_CHECK(ps1ram[REC + 0x348 + 4] == 0x23 && ps1ram[REC + 0x348 + 5] == 0x01); /* f56 */
    FT_CHECK(ps1ram[REC + 0x348 + 2] == 0x5C);    /* the old +0xAC */
    FT_CHECK(ps1ram[REC + 0xAC] == 1);            /* Stg_near_stand_anim(0x11) */
    FT_CHECK(ps1ram[REC + 0x348 + 3] == 5);       /* the counter stepped */
}

/* st06's Stg_city_hall_step_scene, step 1 (f05 = 1, D_80098A58 bit 0x08000000 clear): the camera aims at the lead actor (target = its x, y - 0x80,
 * z - 0x102) with distance, yaw and pitch 0; the step moves on to 2. With the bit set the step waits: no camera change. */
static void run_city_hall(u32 cur_yaw_word) {
    s32 cur = (s32)(cur_yaw_word & 0xFFF);

    memset(ps1ram + HALL, 0, 0x200);
    memset(ps1ram + LEAD, 0, 0x100);
    seed_camera(cur_yaw_word);
    seed_player(100, 7, 400);
    wr16(LEAD + 0x14, 0x123);
    wr16(LEAD + 0x16, 0xFFC0); /* -64 */
    wr16(LEAD + 0x18, 0x456);
    wr16(LEAD + 0x1A, 0x4242);
    wr32(HALL + 0x24, PS1_KSEG0_BASE | LEAD);
    ps1ram[HALL + 5] = 1;

    wr32(A58, 0x08000000u);
    st06__Stg_city_hall_step_scene(ps1ram + HALL);
    FT_CHECK(ps1ram[HALL + 5] == 1);
    FT_CHECK(camw(0x94) == 0xDDDDDDDDu); /* untouched: the step waits */

    wr32(A58, 0xF7FFFFFFu);
    st06__Stg_city_hall_step_scene(ps1ram + HALL);
    check_camera("st06 Stg_city_hall_step_scene", 0x123, -64 - 0x80, 0x456 - 0x102, 0, 0, 0, cur);
    FT_CHECK(ps1ram[HALL + 5] == 2);
}

/* st05's St05_step_paprika_camera_hold: the target is the midpoint of her f180[0] and the player, 0x60 higher; distance 0x180 */
static void run_paprika(void) {
    u32 i;

    memset(ps1ram + PAP, 0, 0x400);
    seed_camera(0x900);
    seed_player(100, 8, 400);
    wr16(PAP + 0x14, 100); /* her position */
    wr16(PAP + 0x16, 8);
    wr16(PAP + 0x18, 50);
    wr16(PAP + 0x180, 300); /* f180[0] */
    wr16(PAP + 0x182, 0xFF80); /* -128 */
    wr16(PAP + 0x184, 600);
    /* Actor_anim_select_yaw_pose (animation 0x14) follows the record's animation tables at +0x90 and +0xA0: point both at a block of words that each
     * hold the block's own address, so every lookup lands back in it (the joint count at +0xF9 stays 0) */
    for (i = 0; i < 0x400; i += 4)
        wr32(ANIM + i, PS1_A(ps1ram + ANIM));
    wr32(PAP + 0x90, PS1_A(ps1ram + ANIM));
    wr32(PAP + 0xA0, PS1_A(ps1ram + ANIM));
    dirty_stack();
    st05__St05_step_paprika_camera_hold((StgRec *)(ps1ram + PAP));
    FT_CHECK((s32)camw(0x88) == (300 + 100) >> 1);
    FT_CHECK((s32)camw(0x8C) == ((-128 + 8) >> 1) - 0x60);
    FT_CHECK((s32)camw(0x90) == (600 + 400) >> 1);
    FT_CHECK(camw(0x94) == 0); /* the residue word: zero on the host */
    FT_CHECK((s32)camw(0x3C) == 0x180);
    FT_CHECK(ps1ram[SCENE] == 1 && ps1ram[SCENE + 1] == 0xFF);
}

/* st08's St08_step_painter_talk_camera_on_kind_50, state 0: the camera holds on the kind-0x50 actor (pool slot 0) at x + 0x20, y - 0x79,
 * z + 0x18, distance 0x107, yaw its f56 - 0x800, pitch 0x12; the player's and the record's mask 2 clear; the state steps to 1 */
static void run_painter(void) {
    memset(ps1ram + POOL, 0, 0x3C0 * 2);
    memset(ps1ram + PAINT, 0, 0x400);
    seed_camera(0x900);
    seed_player(100, 7, 400);
    ps1ram[PL] = 0xFF;
    ps1ram[POOL] = 1;
    ps1ram[POOL + 2] = 0x50;
    wr16(POOL + 0x14, 0x200);
    wr16(POOL + 0x16, 0x10);
    wr16(POOL + 0x18, 0x300);
    wr16(POOL + 0x56, 0x900); /* f56: the yaw is f56 - 0x800 = 0x100 */
    ps1ram[PAINT] = 0xFF;
    dirty_stack();
    st08__St08_step_painter_talk_camera_on_kind_50((StgRec *)(ps1ram + PAINT));
    FT_CHECK((s32)camw(0x88) == 0x220);
    FT_CHECK((s32)camw(0x8C) == 0x10 - 0x79);
    FT_CHECK((s32)camw(0x90) == 0x318);
    FT_CHECK(camw(0x94) == 0); /* the residue word: zero on the host */
    FT_CHECK((s32)camw(0x3C) == 0x107);
    FT_CHECK((s32)camw(0x40) == 0x100);
    FT_CHECK((s32)camw(0x44) == 0x12);
    FT_CHECK(ps1ram[PL] == 0xFD && ps1ram[PAINT] == 0xFD);
    FT_CHECK(ps1ram[PAINT + 0xA] == 1);
}

void functest_Camera_move_start(void) {
    /* the current yaw 0 (goal ahead across the wrap: the current yaw moves a turn), 0x900 (no wrap), and the high bits of the word (masked off) */
    run_moji(0x1000);
    run_moji(0x900);
    run_moji(0xABC000u | 0x7F0);
    run_title(0x1000);
    run_title(0x900);
    run_title(0xABC000u | 0x7F0);
    run_stg_anim(0x1000);
    run_stg_anim(0x900);
    run_stg_anim(0xABC000u | 0x7F0);
    run_city_hall(0x1000);
    run_city_hall(0x900);
    run_city_hall(0xABC000u | 0x7F0);
    run_paprika();
    run_painter();
}
