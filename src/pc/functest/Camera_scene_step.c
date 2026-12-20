/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, the camera block's field offsets and values derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH `Camera_scene_step` (src/main/game_80037534.c, 2,616 bytes): the scene camera's step. The asm is Camera_scene_step.s of the matching build's split; no argument.
 * The camera block Camera_work is s0 throughout (its bytes +1..+0xA, its words +0xC..+0xA0, the target object's address +0xE0); in the asm's order:
 *
 *   - Camera_run_queued_command(); the mode byte +4 (lbu) not 1: Camera_build_eye(), the word Camera_follow_frames = 0, return;
 *   - Camera_follow_frames += 1; the hold byte +6 nonzero: Camera_step_behind_player(), then Camera_held_lock = +6 read again (lbu), return;
 *   - the state byte +5 (lbu; 7 and above go where 5 goes) through the jump table:
 *     0: the blend byte +0xA (lb) negative: the follow below. Else, with the scene byte D_800C4C48 zero and the player's word Player_work_pos unlike Player_work_pos2 or its halfword D_800B51C8 unlike
 *        D_800B51E0, the goal +0x88 / +0x8C / +0x90 = x, y - the word +0x5C, z (the player's halfwords, lh). Then +0xA (lb again) zero: settle: +0xA = 0xFF, +0xC = +0x3C, +0x14 = +0x44,
 *        +0x4C = +0x8C, +0x10 = the player's yaw D_800B5206 (lh) + 0x800 when the byte +8 is 3 else +0x40, +0x50 = +0x90, +0x48 = +0x88, the lock byte +1 cleared when it is 2, then the aim.
 *        +0xA nonzero: +0xA += the step byte +9 (sb), 0 when the byte is now negative; t = +0xA (lb), u = 0x40 - t; +0xC, +0x14, +0x4C, +0x10 (or the yaw + 0x800 when +8 is 3), +0x48,
 *        +0x50 = (A * t + B * u) >> 6 of the pairs (+0x24, +0x3C), (+0x2C, +0x44), (+0x6C, +0x8C), (+0x28, +0x40), (+0x68, +0x88), (+0x70, +0x90), 32-bit products.
 *        The follow (+0xA negative): only when +1 is 0; +8 == 3: +0x10 = yaw + 0x800. Else +0x48 / +0x4C / +0x50 = the player (y less +0x5C); then +0x10 = yaw + 0x800 when Camera_follow_frames is 1,
 *        else d = |the speed halfword D_800B5264| (stored in Camera_player_speed): d >= 0x48: Camera_turn_rate += 6, at most 0x48; 0 < d < 0x48: Camera_turn_rate = d * 7 / 8; d == 0: t = Camera_yaw_distance(yaw
 *        + 0x800) (the asm also passes +0x10 in a1), Camera_turn_rate = 0x80 when t >= 0x200, else t / 4, at least 0x18; then +0x10 = Camera_yaw_limit(yaw + 0x800, Camera_turn_rate, 0x200).
 *        Then, with the byte Player_camera_probe_mode == 1, the halfwords Camera_probe_origin/62/64 = the words +0x98/+0x9C/+0xA0 and Map_probe_move_blocked(&Camera_probe_origin, &Camera_probe_origin, Camera_probe_vector, 0xFFFF): 0 gives
 *        Camera_distance_hold = 0x3C and Camera_follow_distance += 10; otherwise (and without the byte) Camera_distance_hold counts down, or at 0 Camera_follow_distance -= 10. Camera_follow_distance is held to 0x200..0x300 and +0xC = it.
 *     1: the button bit 0x400 of Pad_state_port2_edge (lhu) sets +5 = 2.   2: the bit sets +5 = 3; with +0xE0 nonzero, +0x48 / +0x4C / +0x50 = the object's halfwords +0x14, +0x16 - +0x5C, +0x18 and
 *        +0x10 = its +0x56 + 0x800.   3: the bit sets +5 = 5 and goes to the player follow of 5; else, with +0xE0 nonzero, the same three without +0x10.
 *     4: a = +0x10 & 0xFFF, t = (yaw + 0x800) & 0xFFF; t - a (a < t) or a - t (a > t) over 0x60: +0x10 += 0x60 or -0x60 by the short way round; else (and a == t) +0x10 = t and
 *        Camera_replace_queued_command(Camera_turn_end_command); then the player follow (no +0x10).   5 and above: the bit clears +5; +0x48 / +0x4C / +0x50 = the player, +0x10 = yaw + 0x800.   6: nothing.
 *   - the aim: t1 = 0x100 - the byte +3, t2 = the byte +2, t3 = t1 - t2. t2 nonzero: the yaw a2 = +0x10 moved by 0x1000 toward +0x34 when the other way round is shorter; then a stack vector
 *     ((+0x78 * t3 + +0x48 * t2) / t1, the same of +0x7C/+0x4C, of +0x80/+0x50; its fourth word never written) and Camera_build_orbit_matrix(vec, (+0x30, +0xC), (+0x34, a2), (+0x38, +0x14) blended
 *     the same way), return. t2 zero: +0x4C -= the shake byte +7; Camera_build_orbit_matrix(block + 0x48, +0xC, +0x10 + +0x1C, +0x14 + +0x20); then +7 (read again) counts down by 10 to 0.
 *
 * The callees: Camera_build_eye and Camera_step_behind_player through the generic hook (FTG_1E550 by --wrap, FTG_392CC a FUNCTEST_DOUBLES double), Map_probe_move_blocked and Camera_build_orbit_matrix through their own hooks (the second a FUNCTEST_DOUBLES
 * double), all recorded in order with their arguments and the probe's halfwords at the call; the probe answers `r49`, the aim may store a byte into +7 (`fx7`: the asm reads +7 again after it).
 * Camera_run_queued_command runs for real with its count word Camera_command_count at 0 (it returns at once), Camera_yaw_distance and Camera_yaw_limit run for real (both MATCHING, tested on their own),
 * Camera_replace_queued_command is empty. The vector's fourth word is not compared (the C writes 0 there, the asm leaves the stack).
 *
 * Expectations: (1) literal rows (hand-derived inputs, stores and calls): the complete image (whole RAM and scratchpad) equals the entry image plus exactly those stores, for the C and for `model()`
 * (the asm in its order of access, written from the listing), and both call logs equal the row's; (2) the model against the C (image and log) on seeded random cases; (3) the far-store controls;
 * (4) the flawed models (`F_*`), each rejected at least three times; the paths are counted, each at least 40 times. Synthetic data in `ps1ram`. */
#include "chain.h"
#include "fullmem.h"
#include "pagediff.h"
#include "wraps.h"

#include "memmap.h"

#include <stdint.h>
#include <stdlib.h>

void Camera_scene_step(void);
void Camera_run_queued_command(void);
void Camera_replace_queued_command(s32 command_address);
void Camera_build_eye(void);
void Camera_step_behind_player(void);
s32 Camera_yaw_distance(s32 yaw, s32 cam_yaw);
s32 Camera_yaw_limit(s32 yaw, s32 margin, s32 step);
s32 Map_probe_move_blocked(u8 *pos, u8 *pos2, s32 *vec, u32 cls);
void Camera_build_orbit_matrix(s32 *vec, s32 a1, s32 a2, s32 a3);

#define CAM 0x000A3958u   /* Camera_work, the camera block */
#define PX 0x000B51C4u    /* the player's position halfwords x, y, z; the word at x */
#define PY 0x000B51C6u
#define PZ 0x000B51C8u
#define PW1DC 0x000B51DCu /* the word compared with x's */
#define PH1E0 0x000B51E0u /* the halfword compared with z */
#define YAW 0x000B5206u
#define SPEED 0x000B5264u
#define P5FD 0x000B55FDu
#define BTN 0x000C0D92u
#define SCENE 0x000C4C48u
#define H660 0x00098660u
#define W668 0x00098668u
#define W66C 0x0009866Cu
#define W694 0x00098694u
#define D28 0x00097D28u
#define D2C 0x00097D2Cu
#define D48 0x00097D48u
#define D5C 0x00097D5Cu
#define D60 0x00097D60u
#define D70 0x00097D70u
#define OBJ 0x00100000u /* the target object of the fixtures */
#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static s32 rds16(u32 off) {
    return (s32)(s16)(ps1ram[off] | (ps1ram[off + 1] << 8));
}
static void put16(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
    ps1ram[off + 1] = (u8)(v >> 8);
}
#define CB(o) ps1ram[CAM + (o)]
#define CW(o) rd32(CAM + (o))
#define CWS(o) ((s32)rd32(CAM + (o)))
#define SETW(o, v) wr32(CAM + (o), (u32)(v))

/* ---- the call log ---- */
enum { L_1E550 = 1, L_392CC, L_PROBE, L_AIM };
typedef struct {
    int kind;
    u32 v[7];
} Call;
#define NLOG 8
typedef struct {
    Call c[NLOG];
    int n;
} Log;
static Log *cur;
static u32 r49;      /* the probe's answer */
static int fx7;      /* -1: the aim stores nothing; else the byte it stores into +7 */
static int in_test;

static void log_add(int kind, const u32 *v, int n) {
    Call *c;
    int i;

    FT_CHECK(cur != NULL && cur->n < NLOG);
    if (cur == NULL || cur->n >= NLOG)
        return;
    c = &cur->c[cur->n++];
    memset(c, 0, sizeof(*c));
    c->kind = kind;
    for (i = 0; i < n; i++)
        c->v[i] = v[i];
}
static u32 off_of(const void *p) {
    const u8 *b = p;

    return b >= ps1ram && b < ps1ram + PS1_RAM_SIZE ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}
static long long gen_hook(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(in_test && (kind == FTG_1E550 || kind == FTG_392CC));
    log_add(kind == FTG_1E550 ? L_1E550 : L_392CC, NULL, 0);
    return 0;
}
static s32 probe(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask) {
    u32 v[7];

    v[0] = off_of(dst);
    v[1] = off_of(src);
    v[2] = off_of(tab);
    v[3] = mask;
    v[4] = (u32)rds16(H660);
    v[5] = (u32)rds16(H660 + 2);
    v[6] = (u32)rds16(H660 + 4);
    log_add(L_PROBE, v, 7);
    return (s32)r49;
}
/* the vector: the block's +0x48 (its offset) or a stack one (0xFFFFFFFF); its three words, then the three arguments */
static void aim(s32 *vec, s32 a1, s32 a2, s32 a3) {
    u32 v[7];

    v[0] = off_of(vec);
    memcpy(&v[1], vec, 12); /* the fourth word: see the header */
    v[4] = (u32)a1;
    v[5] = (u32)a2;
    v[6] = (u32)a3;
    log_add(L_AIM, v, 7);
    if (fx7 >= 0)
        CB(7) = (u8)fx7;
}

/* ---- the asm model ---- */
enum { F_NONE, F_NOCLAMP, F_LOCK2, F_SPEEDGT, F_DIST1FF, F_D2CMAX, F_STEP61, F_T2T3, F_SHAKE9, F_PRESS3, F_PROBESWAP, F_NORESET, F_WRAPADD, F_SHAKEOLD, F_GOALEQ, F_NFLAW };
static int flaw;
#define FL(n) (flaw == (n))

enum { P_OFF, P_HOLD, P_BLEND, P_SETTLE, P_LOCKED, P_YAW3, P_FIRST, P_FAST, P_SLOW, P_FAR, P_NEAR, P_HIT, P_CLEAR, P_NOPROBE, P_S1, P_S2, P_S3, P_S3P, P_S4N, P_S4F, P_S5, P_S6, P_MIX, P_PLAIN, P_SH0, P_SHS, P_SHL, P_N };
static unsigned cov[P_N];
static const char *const cov_name[P_N] = {"off", "hold", "blend", "settle", "locked", "yaw3", "first", "fast", "slow", "far", "near", "hit", "clear", "noprobe", "s1", "s2", "s3", "s3press", "s4near", "s4far",
                                          "s5", "s6", "mix", "plain", "shake0", "shake<10", "shake>=10"};

static void follow_player(void) {
    SETW(0x48, rds16(PX));
    SETW(0x4C, (u32)rds16(PY) - CW(0x5C));
    SETW(0x50, rds16(PZ));
}
static void follow_target(void) {
    u32 o = CW(0xE0) & 0x1FFFFFu;

    SETW(0x48, rds16(o + 0x14));
    SETW(0x4C, (u32)rds16(o + 0x16) - CW(0x5C));
    SETW(0x50, rds16(o + 0x18));
}
static s32 blend6(u32 a, u32 b, s32 t, s32 u) {
    return (s32)(a * (u32)t + b * (u32)u) >> 6;
}
static s32 blend(u32 a, u32 b, s32 t3, s32 t2, s32 t1) {
    return (s32)(a * (u32)t3 + b * (u32)t2) / t1;
}

static void model(void) {
    s32 t, u, v, d, a0, a1, a2, a3, t1, t2, t3;
    s32 vec[4];
    u32 s, sh;

    Camera_run_queued_command();
    if (CB(4) != 1) {
        cov[P_OFF]++;
        Camera_build_eye();
        wr32(W668, 0);
        return;
    }
    wr32(W668, rd32(W668) + (FL(F_NORESET) ? 0 : 1));
    if (CB(6) != 0) {
        cov[P_HOLD]++;
        Camera_step_behind_player();
        wr32(W66C, CB(6));
        return;
    }
    s = CB(5);
    switch (s < 7 ? s : 5) {
    case 0:
        if ((s8)CB(0xA) >= 0) {
            if (ps1ram[SCENE] == 0 && (FL(F_GOALEQ) ? rd32(PX) != rd32(PW1DC) && rds16(PZ) != rds16(PH1E0) : rd32(PX) != rd32(PW1DC) || rds16(PZ) != rds16(PH1E0))) {
                SETW(0x88, rds16(PX));
                SETW(0x8C, (u32)rds16(PY) - CW(0x5C));
                SETW(0x90, rds16(PZ));
            }
            if ((s8)CB(0xA) != 0) {
                cov[P_BLEND]++;
                CB(0xA) = (u8)(CB(0xA) + CB(9));
                if ((s8)CB(0xA) < 0 && !FL(F_NOCLAMP))
                    CB(0xA) = 0;
                t = (s8)CB(0xA);
                u = 0x40 - t;
                SETW(0xC, blend6(CW(0x24), CW(0x3C), t, u));
                SETW(0x14, blend6(CW(0x2C), CW(0x44), t, u));
                SETW(0x4C, blend6(CW(0x6C), CW(0x8C), t, u));
                SETW(0x10, CB(8) == 3 ? rds16(YAW) + 0x800 : blend6(CW(0x28), CW(0x40), t, u));
                SETW(0x48, blend6(CW(0x68), CW(0x88), t, u));
                SETW(0x50, blend6(CW(0x70), CW(0x90), t, u));
                break;
            }
            cov[P_SETTLE]++;
            a0 = CWS(0x3C);
            a1 = CWS(0x44);
            a2 = CWS(0x8C);
            CB(0xA) = 0xFF;
            SETW(0xC, a0);
            SETW(0x14, a1);
            SETW(0x4C, a2);
            SETW(0x10, CB(8) == 3 ? rds16(YAW) + 0x800 : CWS(0x40));
            SETW(0x50, CW(0x90));
            SETW(0x48, CW(0x88));
            if (CB(1) == 2 && !FL(F_LOCK2))
                CB(1) = 0;
            break;
        }
        if (CB(1) != 0) {
            cov[P_LOCKED]++;
            break;
        }
        if (CB(8) == 3) {
            cov[P_YAW3]++;
            SETW(0x10, rds16(YAW) + 0x800);
            break;
        }
        follow_player();
        if (rd32(W668) == 1) {
            cov[P_FIRST]++;
            v = rds16(YAW) + 0x800;
        } else {
            d = rds16(SPEED);
            if (d < 0)
                d = -d;
            wr32(W694, (u32)d);
            if (d != 0) {
                if (FL(F_SPEEDGT) ? d > 0x48 : d >= 0x48) {
                    cov[P_FAST]++;
                    wr32(D28, rd32(D28) + 6);
                    if ((s32)rd32(D28) >= 0x48)
                        wr32(D28, 0x48);
                } else {
                    cov[P_SLOW]++;
                    wr32(D28, (u32)(d * 7 / 8));
                }
            } else {
                t = Camera_yaw_distance(rds16(YAW) + 0x800, CWS(0x10));
                if (t >= (FL(F_DIST1FF) ? 0x1FF : 0x200)) {
                    cov[P_FAR]++;
                    wr32(D28, 0x80);
                } else {
                    cov[P_NEAR]++;
                    wr32(D28, (u32)(t / 4));
                    if ((s32)rd32(D28) < 0x18)
                        wr32(D28, 0x18);
                }
            }
            v = Camera_yaw_limit(rds16(YAW) + 0x800, (s32)rd32(D28), 0x200);
        }
        SETW(0x10, v);
        if ((s8)ps1ram[P5FD] == 1) {
            put16(H660, CW(FL(F_PROBESWAP) ? 0x9C : 0x98));
            put16(H660 + 2, CW(FL(F_PROBESWAP) ? 0x98 : 0x9C));
            put16(H660 + 4, CW(0xA0));
            if (Map_probe_move_blocked(ps1ram + H660, ps1ram + H660, (s32 *)(ps1ram + D60), 0xFFFF) == 0) {
                cov[P_CLEAR]++;
                wr32(D48, 0x3C);
                wr32(D2C, rd32(D2C) + 10);
                goto clamp;
            }
            cov[P_HIT]++;
        } else {
            cov[P_NOPROBE]++;
        }
        if (rd32(D48) == 0)
            wr32(D2C, rd32(D2C) - 10);
        else
            wr32(D48, rd32(D48) - 1);
    clamp:
        if ((s32)rd32(D2C) >= 0x301)
            wr32(D2C, FL(F_D2CMAX) ? 0x301 : 0x300);
        if ((s32)rd32(D2C) < 0x200)
            wr32(D2C, 0x200);
        SETW(0xC, rd32(D2C));
        break;
    case 1:
        cov[P_S1]++;
        if (rds16(BTN) & 0x400)
            CB(5) = 2;
        break;
    case 2:
        cov[P_S2]++;
        if (rds16(BTN) & 0x400)
            CB(5) = 3;
        if (CW(0xE0) != 0) {
            follow_target();
            SETW(0x10, rds16((CW(0xE0) & 0x1FFFFFu) + 0x56) + 0x800);
        }
        break;
    case 3:
        if (rds16(BTN) & 0x400) {
            cov[P_S3P]++;
            CB(5) = 5;
            if (!FL(F_PRESS3)) {
                follow_player();
                SETW(0x10, rds16(YAW) + 0x800);
            }
            break;
        }
        cov[P_S3]++;
        if (CW(0xE0) != 0)
            follow_target();
        break;
    case 4:
        a0 = CWS(0x10) & 0xFFF;
        t = (rds16(YAW) + 0x800) & 0xFFF;
        a1 = 0;
        if (a0 < t) {
            a2 = t - a0;
            if (a2 < (FL(F_STEP61) ? 0x62 : 0x61))
                goto s4near;
            a1 = a2 < a0 - (t - 0x1000) ? 0x60 : -0x60;
        } else {
            a2 = a0 - t;
            if (a0 == t || a2 < (FL(F_STEP61) ? 0x62 : 0x61))
                goto s4near;
            a1 = a2 < t - (a0 - 0x1000) ? -0x60 : 0x60;
        }
        cov[P_S4F]++;
        SETW(0x10, CW(0x10) + (u32)a1);
        follow_player();
        break;
    s4near:
        cov[P_S4N]++;
        SETW(0x10, t);
        Camera_replace_queued_command(PS1_A(ps1ram + D5C));
        follow_player();
        break;
    case 6:
        cov[P_S6]++;
        break;
    default:
        cov[P_S5]++;
        if (rds16(BTN) & 0x400)
            CB(5) = 0;
        follow_player();
        SETW(0x10, rds16(YAW) + 0x800);
        break;
    }
    t1 = 0x100 - CB(3);
    t2 = CB(2);
    t3 = t1 - t2;
    if (t2 != 0) {
        cov[P_MIX]++;
        a2 = CWS(0x10);
        a0 = CWS(0x34);
        if (a2 < a0) {
            if (a2 - (a0 - 0x1000) < a0 - a2)
                a2 += 0x1000;
        } else if (a0 - (a2 - 0x1000) < a2 - a0) {
            a2 = FL(F_WRAPADD) ? a2 + 0x1000 : a2 - 0x1000;
        }
        vec[0] = FL(F_T2T3) ? blend(CW(0x78), CW(0x48), t2, t3, t1) : blend(CW(0x78), CW(0x48), t3, t2, t1);
        vec[1] = blend(CW(0x7C), CW(0x4C), t3, t2, t1);
        a1 = blend(CW(0x30), CW(0xC), t3, t2, t1);
        a2 = blend(CW(0x34), (u32)a2, t3, t2, t1);
        a3 = blend(CW(0x38), CW(0x14), t3, t2, t1);
        vec[2] = blend(CW(0x80), CW(0x50), t3, t2, t1);
        vec[3] = 0;
        Camera_build_orbit_matrix(vec, a1, a2, a3);
        return;
    }
    cov[P_PLAIN]++;
    sh = CB(7);
    SETW(0x4C, CW(0x4C) - sh);
    Camera_build_orbit_matrix((s32 *)(ps1ram + CAM + 0x48), CWS(0xC), CWS(0x10) + CWS(0x1C), CWS(0x14) + CWS(0x20));
    if (!FL(F_SHAKEOLD))
        sh = CB(7);
    if (sh == 0) {
        cov[P_SH0]++;
    } else if (sh < 10) {
        cov[P_SHS]++;
        CB(7) = 0;
    } else {
        cov[P_SHL]++;
        CB(7) = (u8)(sh - (FL(F_SHAKE9) ? 9 : 10));
    }
}

/* ---- running both ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want;
/* the results as changed pages against im_entry (pagediff.h: equal exactly when the full images are; m7-ftcap1); im_c / im_m are rebuilt from them where a full image is used */
static PdImg pd_c, pd_m, pd_f;
static Log lg_c, lg_m, lg_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;

static void set_hooks(Log *l) {
    memset(l, 0, sizeof(*l));
    cur = l;
    in_test = 1;
    ft_gen_hook = gen_hook;
    ft_hook_Map_probe_move_blocked = probe;
    ft_hook_Camera_build_orbit_matrix = aim;
}
static void clear_hooks(void) {
    ft_gen_hook = NULL;
    ft_hook_Map_probe_move_blocked = NULL;
    ft_hook_Camera_build_orbit_matrix = NULL;
    in_test = 0;
    cur = NULL;
}
static int log_equal(const Log *a, const Log *b) {
    int i;

    if (a->n != b->n)
        return 0;
    for (i = 0; i < a->n; i++)
        if (a->c[i].kind != b->c[i].kind || memcmp(a->c[i].v, b->c[i].v, sizeof(a->c[i].v)) != 0)
            return 0;
    return 1;
}
static void log_print(const char *what, const Log *l) {
    int i;

    fprintf(stderr, "  %s: %d call(s)", what, l->n);
    for (i = 0; i < l->n; i++)
        fprintf(stderr, " [%d %X %X %X %X %X %X %X]", l->c[i].kind, l->c[i].v[0], l->c[i].v[1], l->c[i].v[2], l->c[i].v[3], l->c[i].v[4], l->c[i].v[5], l->c[i].v[6]);
    fprintf(stderr, "\n");
}

/* the base image back into ps1ram and g_scratch, as a new pagediff epoch (only the pages written since the last one are copied) */
static void load_base(void) {
    pd_epoch(im_base.ram);
    memcpy(g_scratch, im_base.scr, PS1_SCRATCH_SIZE);
}

static void run_both(void) {
    pd_snap(im_entry.ram, im_entry.scr);
    flaw = F_NONE;
    set_hooks(&lg_m);
    model();
    clear_hooks();
    pd_take(&pd_m, im_entry.ram, im_entry.scr);
    set_hooks(&lg_c);
    Camera_scene_step();
    clear_hooks();
    pd_take(&pd_c, im_entry.ram, im_entry.scr);
}
/* the full images im_c and im_m of the last run_both() (for the literal comparison, the far-store controls and the failure report) */
static void full_results(void) {
    pd_expand(im_c.ram, im_c.scr, &pd_c);
    pd_expand(im_m.ram, im_m.scr, &pd_m);
}

static void run_flawed(int f) {
    unsigned save[P_N];

    memcpy(save, cov, sizeof(cov));
    flaw = f;
    set_hooks(&lg_f);
    model();
    clear_hooks();
    flaw = F_NONE;
    memcpy(cov, save, sizeof(cov));
    pd_take(&pd_f, im_entry.ram, im_entry.scr);
    flawruns[f]++;
    if (!pd_equal(&pd_f, &pd_c) || !log_equal(&lg_f, &lg_c))
        rej[f]++;
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 off, size, val;
} Pk;
#define ANY 0xA5A5A5A5u /* a log word the row does not fix (a real callee's answer) */
typedef struct {
    const char *name;
    Pk set[40];
    Pk want[24];
    Call calls[3];
} Row;

#define B1(o, v) {o, 1, (u32)(v) & 0xFFu}
#define W4(o, v) {o, 4, (u32)(v)}
#define H2(o, v) {o, 2, (u32)(v) & 0xFFFFu}
#define CB1(o, v) B1(CAM + (o), v)
#define CW4(o, v) W4(CAM + (o), v)
#define STK 0xFFFFFFFFu
#define ONCAM (CAM + 0x48)
#define BASE CB1(4, 1), CB1(6, 0), W4(W668, 0), W4(D70, 0), CB1(2, 0), CB1(3, 0), CB1(7, 0)

static const Row rows[] = {
    {"mode off", {CB1(4, 0), W4(W668, 5), W4(D70, 0)}, {W4(W668, 0)}, {{L_1E550, {0}}}},
    {"hold", {CB1(4, 1), CB1(6, 3), W4(W668, 0), W4(D70, 0)}, {W4(W668, 1), W4(W66C, 3)}, {{L_392CC, {0}}}},
    {"state 1, the button",
     {BASE, CB1(5, 1), H2(BTN, 0x400), CW4(0x10, 0x100), CW4(0x1C, 0x10), CW4(0xC, 0x200), CW4(0x14, 0x30), CW4(0x20, 5), CW4(0x4C, 0x40)},
     {W4(W668, 1), CB1(5, 2)},
     {{L_AIM, {ONCAM, ANY, 0x40, ANY, 0x200, 0x110, 0x35}}}},
    {"state 1, shaking 25",
     {BASE, CB1(5, 1), H2(BTN, 0x3FF), CB1(7, 25), CW4(0x10, 0x100), CW4(0x1C, 0x10), CW4(0xC, 0x200), CW4(0x14, 0x30), CW4(0x20, 5), CW4(0x4C, 0x40), CW4(0x48, 7), CW4(0x50, 9)},
     {W4(W668, 1), CW4(0x4C, 0x27), CB1(7, 15)},
     {{L_AIM, {ONCAM, 7, 0x27, 9, 0x200, 0x110, 0x35}}}},
    {"state 9, the blended aim",
     {BASE, CB1(5, 9), H2(BTN, 0), CB1(7, 7), H2(PX, 0x100), H2(PY, 0x80), H2(PZ, -0x50), CW4(0x5C, 0x20), H2(YAW, 0x300), CB1(3, 0x80), CB1(2, 0x40), CW4(0x34, 0x200), CW4(0x78, 0x300),
      CW4(0x7C, 0x20), CW4(0x30, 0x100), CW4(0xC, 0x300), CW4(0x38, 0x10), CW4(0x14, 0x30), CW4(0x80, 0x150)},
     {W4(W668, 1), CW4(0x48, 0x100), CW4(0x4C, 0x60), CW4(0x50, -0x50), CW4(0x10, 0xB00)},
     {{L_AIM, {STK, 0x200, 0x40, 0x80, 0x200, (u32)-0x180, 0x20}}}},
    {"state 0, a blend step",
     {BASE, CB1(5, 0), CB1(0xA, 0x20), CB1(9, 0x10), B1(SCENE, 1), CB1(8, 0), CW4(0x24, 0x100), CW4(0x3C, 0x200), CW4(0x2C, 0x40), CW4(0x44, 0x80), CW4(0x6C, 0x10), CW4(0x8C, 0x20),
      CW4(0x28, 0x400), CW4(0x40, 0x800), CW4(0x68, 0x80), CW4(0x88, 0x40), CW4(0x70, -0x40), CW4(0x90, -0x80), CW4(0x1C, 8), CW4(0x20, 4)},
     {W4(W668, 1), CB1(0xA, 0x30), CW4(0xC, 0x140), CW4(0x14, 0x50), CW4(0x4C, 0x14), CW4(0x10, 0x500), CW4(0x48, 0x70), CW4(0x50, -0x50)},
     {{L_AIM, {ONCAM, 0x70, 0x14, (u32)-0x50, 0x140, 0x508, 0x54}}}},
    {"state 0, settled, the goal from the player",
     {BASE, CB1(5, 0), CB1(0xA, 0), B1(SCENE, 0), W4(PX, 0x00200010), W4(PW1DC, 0x00200010), H2(PZ, 0x30), H2(PH1E0, 0x31), CW4(0x5C, 4), CB1(8, 3), H2(YAW, 0x100), CB1(1, 2),
      CW4(0x3C, 0x111), CW4(0x44, 0x222), CW4(0x8C, 0x333), CW4(0x90, 0x444), CW4(0x88, 0x555), CW4(0x1C, 0), CW4(0x20, 0)},
     {W4(W668, 1), CW4(0x88, 0x10), CW4(0x8C, 0x1C), CW4(0x90, 0x30), CB1(0xA, 0xFF), CW4(0xC, 0x111), CW4(0x14, 0x222), CW4(0x4C, 0x1C), CW4(0x10, 0x900), CW4(0x50, 0x30), CW4(0x48, 0x10),
      CB1(1, 0)},
     {{L_AIM, {ONCAM, 0x10, 0x1C, 0x30, 0x111, 0x900, 0x222}}}},
    {"state 0, the follow, fast, the probe clear",
     {BASE, W4(W668, 4), CB1(5, 0), CB1(0xA, 0xFF), CB1(1, 0), CB1(8, 0), H2(PX, 0x10), H2(PY, 0x20), H2(PZ, 0x30), CW4(0x5C, 8), H2(SPEED, -0x50), W4(D28, 0x40), H2(YAW, 0x100),
      CW4(0x10, 0x900), B1(P5FD, 1), CW4(0x98, 0x1234), CW4(0x9C, 0x10005), CW4(0xA0, -2), W4(D48, 7), W4(D2C, 0x250), CW4(0x14, 0x77), CW4(0x1C, 0), CW4(0x20, 0)},
     {W4(W668, 5), CW4(0x48, 0x10), CW4(0x4C, 0x18), CW4(0x50, 0x30), W4(W694, 0x50), W4(D28, 0x46), CW4(0x10, 0x900), H2(H660, 0x1234), H2(H660 + 2, 5), H2(H660 + 4, -2), W4(D48, 0x3C),
      W4(D2C, 0x25A), CW4(0xC, 0x25A)},
     {{L_PROBE, {H660, H660, D60, 0xFFFF, 0x1234, 5, (u32)-2}}, {L_AIM, {ONCAM, 0x10, 0x18, 0x30, 0x25A, 0x900, 0x77}}}},
    {"state 4, the far way",
     {BASE, CB1(5, 4), CW4(0x10, 0x100), H2(YAW, 0x100), H2(PX, 1), H2(PY, 2), H2(PZ, 3), CW4(0x5C, 1), CW4(0xC, 0x22), CW4(0x14, 0x33), CW4(0x1C, 0), CW4(0x20, 0)},
     {W4(W668, 1), CW4(0x10, 0xA0), CW4(0x48, 1), CW4(0x4C, 1), CW4(0x50, 3)},
     {{L_AIM, {ONCAM, 1, 1, 3, 0x22, 0xA0, 0x33}}}},
    {"state 2, the target",
     {BASE, CB1(5, 2), H2(BTN, 0x400), CW4(0xE0, SGN + OBJ), H2(OBJ + 0x14, 0x11), H2(OBJ + 0x16, 0x22), H2(OBJ + 0x18, 0x33), H2(OBJ + 0x56, 0x44), CW4(0x5C, 2), CW4(0xC, 1),
      CW4(0x14, 2), CW4(0x1C, 3), CW4(0x20, 4)},
     {W4(W668, 1), CB1(5, 3), CW4(0x48, 0x11), CW4(0x4C, 0x20), CW4(0x50, 0x33), CW4(0x10, 0x844)},
     {{L_AIM, {ONCAM, 0x11, 0x20, 0x33, 1, 0x847, 6}}}},
};

static void apply_img(FmImg *im, const Pk *k) {
    u32 b;

    for (b = 0; b < k->size; b++)
        im->ram[k->off + b] = (u8)(k->val >> (8 * b));
}

static int calls_match(const Call *want, const Log *got) {
    int i, n = 0, k;

    while (n < 3 && want[n].kind != 0)
        n++;
    if (got->n != n)
        return 0;
    for (i = 0; i < n; i++) {
        if (got->c[i].kind != want[i].kind)
            return 0;
        for (k = 0; k < 7; k++)
            if (want[i].v[k] != ANY && got->c[i].v[k] != want[i].v[k])
                return 0;
    }
    return 1;
}

static int row_run(const Row *r, unsigned idx) {
    unsigned k;
    int ok, f;

    load_base();
    fx7 = -1;
    r49 = 0;
    for (k = 0; k < sizeof(r->set) / sizeof(r->set[0]); k++)
        if (r->set[k].size != 0) {
            u32 b;

            for (b = 0; b < r->set[k].size; b++)
                ps1ram[r->set[k].off + b] = (u8)(r->set[k].val >> (8 * b));
        }
    run_both();
    full_results();
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->want) / sizeof(r->want[0]); k++)
        if (r->want[k].size != 0)
            apply_img(&im_want, &r->want[k]);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    if (!calls_match(r->calls, &lg_c) || !calls_match(r->calls, &lg_m)) {
        log_print("the C", &lg_c);
        log_print("the model", &lg_m);
        ok = 0;
    }
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Camera_scene_step: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the random cases ---- */
static u32 pick(const u32 *set, unsigned n) {
    return rng() % 5 == 0 ? rng() : set[rng() % n];
}
static s32 smallw(void) {
    return (s32)(rng() % 0x4000) - 0x2000;
}

static void run_case(void) {
    static const u32 mode[] = {1, 1, 1, 1, 1, 1, 1, 0, 2};
    static const u32 hold[] = {0, 0, 0, 0, 0, 0, 0, 1, 0x80};
    static const u32 state[] = {0, 0, 0, 0, 0, 1, 2, 3, 4, 4, 5, 6, 7, 0xFF};
    static const u32 blendb[] = {0xFF, 0xFF, 0x80, 0, 0, 0x10, 0x40, 0x3F, 1};
    static const u32 stepb[] = {0x10, 0xF0, 0x80, 0x7F, 1, 0, 0xC0};
    static const u32 speed[] = {0, 0, 0, 0, 0x48, 0x47, 0xFFB8, 0xFFB9, 1, 0xFFFF, 0x8000, 0x7FFF};
    static const u32 d28[] = {0x40, 0x42, 0x43, 0x48, 0, 0x7FFFFFFF};
    static const u32 d2c[] = {0x200, 0x209, 0x2F7, 0x2F6, 0x300, 0x301, 0x1F0, 0x310};
    static const u32 d48[] = {0, 0, 1, 0x3C};
    static const u32 two[] = {0, 0, 0, 0x40, 0x80, 0xFF, 1};
    static const u32 three[] = {0, 0, 0x80, 0xFF, 1, 0x40};
    static const u32 shake[] = {0, 0, 9, 10, 11, 0xFF, 1};
    static const u32 w668[] = {0, 1, 5, 7, 0x10};
    static const s32 delta[] = {0x1FF, 0x200, 0x1FE, -0x1FF, -0x200, 0x60, 0x61, 0x62, -0x60, -0x61, -0x62, 0, 0x800};
    int ok, f, i;
    u32 o;

    load_base();
    wr32(D70, 0);
    CB(4) = (u8)(rng() % 8 == 0 ? pick(mode, 9) : 1);
    CB(6) = (u8)(rng() % 8 == 0 ? pick(hold, 9) : 0);
    CB(5) = (u8)pick(state, 14);
    CB(0xA) = (u8)pick(blendb, 9);
    CB(9) = (u8)pick(stepb, 7);
    CB(1) = (u8)(rng() % 3 == 0 ? rng() % 3 : 0);
    CB(8) = (u8)(rng() % 4 == 0 ? 3 : rng() % 8);
    CB(2) = (u8)pick(two, 7);
    CB(3) = (u8)pick(three, 6);
    CB(7) = (u8)pick(shake, 7);
    for (i = 0xC; i < 0xA4; i += 4)
        SETW(i, rng() % 3 == 0 ? rng() : (u32)smallw());
    SETW(0x10, rng() % 0x3000);
    SETW(0x34, rng() % 0x3000);
    o = rng() % 3 == 0 ? 0 : SGN + OBJ + (rng() % 64) * 4;
    SETW(0xE0, o);
    for (i = 0; i < 0x60; i += 2)
        put16(OBJ + (o & 0xFFu) + i, rng());
    ps1ram[SCENE] = (u8)(rng() % 3 == 0 ? rng() : 0);
    wr32(PX, rng());
    wr32(PW1DC, rng() % 2 == 0 ? rd32(PX) : rng());
    put16(PZ, rng());
    put16(PH1E0, rng() % 2 == 0 ? (u32)rds16(PZ) : rng());
    put16(YAW, rng());
    put16(SPEED, pick(speed, 12));
    ps1ram[P5FD] = (u8)(rng() % 3 == 0 ? rng() : 1);
    put16(BTN, rng() % 2 == 0 ? (rng() | 0x400) : (rng() & ~0x400u));
    if (rng() % 2 == 0) /* the yaw edges: Camera_yaw_distance at 0x1FF / 0x200, state 4's step at 0x60 / 0x61 */
        SETW(0x10, (u32)(rds16(YAW) + 0x800 + delta[rng() % 13]) & 0xFFFFu);
    wr32(W668, pick(w668, 5));
    wr32(D28, pick(d28, 6));
    wr32(D2C, pick(d2c, 8));
    wr32(D48, pick(d48, 4));
    r49 = rng() % 2 == 0 ? 0 : (rng() % 2 == 0 ? 1 : rng());
    fx7 = rng() % 4 == 0 ? (int)(rng() % 256) : -1;
    run_both();
    ok = pd_equal(&pd_c, &pd_m) && log_equal(&lg_c, &lg_m);
    if (!ok) {
        full_results();
        fprintf(stderr, "Camera_scene_step: random case %u: the C and the model differ\n", n_cases);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        log_print("the C", &lg_c);
        log_print("the model", &lg_m);
        n_bad++;
    }
    FT_CHECK(ok);
    if (n_cases % 8 == 0) {
        full_results();
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    n_cases++;
}

void functest_Camera_scene_step(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    memset(cov, 0, sizeof(cov));
    ch_seed(0x38894u);
    for (i = 0; i < 20000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "80038894 counts:");
        for (i = 0; i < P_N; i++)
            fprintf(stderr, " %s %u", cov_name[i], cov[i]);
        fprintf(stderr, "\n");
    }
    FT_CHECK(n_bad == 0);
    for (i = 0; i < P_N; i++) {
        if (cov[i] < 40)
            fprintf(stderr, "Camera_scene_step: path %s ran only %u times\n", cov_name[i], cov[i]);
        FT_CHECK(cov[i] >= 40);
    }
    FT_CHECK(n_far > 2000 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Camera_scene_step: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Camera_scene_step: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    pd_end();
    fm_load(&saved);
    FT_CHECK(memcmp(ps1ram, saved.ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, saved.scr, PS1_SCRATCH_SIZE) == 0);
}
