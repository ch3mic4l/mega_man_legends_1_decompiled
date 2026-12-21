/* Equivalence test of the FUNCTIONAL `Nearobj_pick_screen_centre` (src/main/nearobj_collide.c): the near-object pick for the player's record. It runs `Nearobj_project_and_clear_vertices` (the real
 * C function: it projects and then clears the two words at +0xBC / +0xC0 of every marked object in Nearobj_slot_records[]) and only then reads the record count
 * Nearobj_count (asm: `jal Nearobj_project_and_clear_vertices`, then `lw s5, Nearobj_count`; the pre-fix C read it at the top). The expectation comes from the original asm (Nearobj_pick_screen_centre.s
 * of the matching build's split), by construction:
 *
 *   - the player's record (Player_work) has bit 0 of its first byte set, flag byte (+0x174) 0x20: the loop over the near records runs n times;
 *   - a record passes the class mask (Nearobj_class_mask_mode0 = 0x80, flags 0), its link word's object word has bit 7 clear, the projection (identity matrix, TR = (0, 0, 0x400),
 *     H 0x100, OFX 0xA0 << 16, OFY 0x78 << 16: the record at (0, 0, 0x300) against the player at the origin) puts it at depth 0x1C0 (> the player's 0x100 + 0x32, < 0x500)
 *     at screen (0xA0, 0x78), inside the first window: found = 1, index 0;
 *   - after the loop Player_start_hit_effect is told: (found, rec, index, side 0) when the flag byte has 0x20; with no record found it is (0, rec, -1, 0);
 *   - the layout that shows the order: Nearobj_slot_records[0] = 0x80098820 and bit 31 of Nearobj_slot_mask set, so Nearobj_project_and_clear_vertices zeroes the words at 0x800988DC and **0x800988E0, the
 *     record count itself**: the asm then has n = 0 and finds nothing (Player_start_hit_effect(0, rec, -1, 0)), the pre-fix C kept n = 1 and found record 0.
 *
 * Player_start_hit_effect is a FUNCTIONAL C function of the same translation unit now (its own test is Player_start_hit_effect.c); this test replaces it through the hook of wraps.c by a **labelled stand-in, not the production callee**: it records each call's
 * arguments. Everything else is real (Nearobj_project_and_clear_vertices, the GTE). The second case (the object elsewhere: the count stays 1) shows the scene does find the record.
 * Data is synthetic, in `ps1ram` and the scratchpad. */
#include "functest.h"

#include "common.h"
#include "gte.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

void Nearobj_pick_screen_centre(void);

#define PLAYER 0x000B51B0u
#define CNT 0x000988E0u     /* Nearobj_count */
#define MARK 0x00098798u    /* Nearobj_slot_mask */
#define SLOTS 0x000BE478u   /* Nearobj_slot_records */
#define NEAR 0x000A2F48u    /* Nearobj_table: 12-byte records */
#define CLS2 0x00097D02u    /* Nearobj_class_mask_mode0 */
#define OBJ_A 0x00098820u   /* an "object" whose +0xC0 is the counter */
#define OBJ_B 0x000E2000u   /* an object elsewhere */
#define LINKED 0x000E1000u  /* the object word of the record's link */

static int calls;
static int have_cur;       /* the vector was live (found path) when the stand-in ran */
static s16 snap_vx, snap_vy, snap_vz; /* its components, copied while `cur` is still in the caller's frame */
static s32 last_found, last_index, last_side;
static u8 *last_rec;
static s32 log_found[4], log_index[4], log_side[4]; /* every call, in order (the pick case) */

/* stand-in (not the production callee): records the call; installed as ft_hook_Player_start_hit_effect (wraps.c) while this test runs */
static void standin_80035724(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side) {
    calls++;
    have_cur = 0;
    if (found) {
        have_cur = 1;
        snap_vx = vec->vx;
        snap_vy = vec->vy;
        snap_vz = vec->vz;
    }
    if (calls <= 4) {
        log_found[calls - 1] = found;
        log_index[calls - 1] = index;
        log_side[calls - 1] = side;
    }
    last_found = found;
    last_rec = rec;
    last_index = index;
    last_side = side;
}

static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void scene(u32 obj, u32 count) {
    u8 *pl = ps1ram + PLAYER;
    u32 k;

    memset(pl, 0, 0x5F4);
    pl[0] = 1;                    /* bit 0: the record is live */
    pl[0x174] = 0x20;             /* PS1-layout: the flag byte: tell Player_start_hit_effect about the first choice */
    put16(pl + 0x14, 0);
    put16(pl + 0x16, 0);
    put16(pl + 0x18, 0);
    put32(ps1ram + MARK, 1u << 31);
    for (k = 0; k < 24; k++)
        put32(ps1ram + SLOTS + 4 * k, 0);
    put32(ps1ram + SLOTS, PS1_KSEG0_BASE + obj);
    memset(ps1ram + obj + 0xB0, 0, 0x20); /* the object's vertex words */
    put32(ps1ram + obj + 0xBC, 0x00010002u);
    put32(ps1ram + obj + 0xC0, 0x00000003u);
    put32(ps1ram + CNT, count); /* last: for OBJ_A the word at +0xC0 is the counter */
    ps1ram[CLS2] = 0x80;
    /* the near record 0: (0, 0, 0x300), flags 0, link: id 5, the object word at LINKED */
    memset(ps1ram + NEAR, 0, 12 * 4);
    put16(ps1ram + NEAR + 0, 0);
    put16(ps1ram + NEAR + 2, 0);
    put16(ps1ram + NEAR + 4, 0x300);
    put16(ps1ram + NEAR + 6, 0);
    put32(ps1ram + NEAR + 8, (5u << 24) | LINKED);
    put32(ps1ram + LINKED + 4, 0);
    /* the scratchpad words 0x08..0x27 the function loads into control registers 0..7: an identity rotation and TR = (0, 0, 0x400) */
    memset(g_scratch + 8, 0, 0x20);
    put32(g_scratch + 8, 0x1000);      /* r11 = 0x1000, r12 = 0 */
    put32(g_scratch + 8 + 4, 0);       /* r13, r21 */
    put32(g_scratch + 8 + 8, 0x1000);  /* r22 = 0x1000, r23 = 0 */
    put32(g_scratch + 8 + 12, 0);      /* r31, r32 */
    put32(g_scratch + 8 + 16, 0x1000); /* r33 */
    put32(g_scratch + 8 + 20, 0);      /* TRX */
    put32(g_scratch + 8 + 24, 0);      /* TRY */
    put32(g_scratch + 8 + 28, 0x400);  /* TRZ */
    gte_ctc2(24, 0xA0u << 16);         /* OFX */
    gte_ctc2(25, 0x78u << 16);         /* OFY */
    gte_ctc2(26, 0x100);               /* H */
    calls = 0;
    have_cur = 0;
    snap_vx = snap_vy = snap_vz = 0;
    last_found = last_index = last_side = 99;
    last_rec = NULL;
}

static void cleanup(void) {
    memset(ps1ram + PLAYER, 0, 0x5F4);
    put32(ps1ram + CNT, 0);
    put32(ps1ram + MARK, 0);
    memset(ps1ram + SLOTS, 0, 24 * 4);
    ps1ram[CLS2] = 0;
    memset(ps1ram + NEAR, 0, 12 * 4);
    memset(ps1ram + OBJ_A + 0xB0, 0, 0x20);
    memset(ps1ram + OBJ_B + 0xB0, 0, 0x20);
    put32(ps1ram + LINKED + 4, 0);
    memset(g_scratch + 8, 0, 0x20);
}

#define WIN 0x0008994Cu /* Nearobj_pick_windows: mode 0's row (depth limit, x min, x max, y min, y max) */

/* near record k at (x, y, z), flags 0, linked to the object word at LINKED (bit 7 clear) */
static void put_near(u32 k, s32 x, s32 y, s32 z) {
    u8 *r = ps1ram + NEAR + 12 * k;

    /* PS1-layout: the record's x, y, z at 0, 2, 4, flags at 6, link at 8 */
    put16(r + 0, (u32)x);
    put16(r + 2, (u32)y);
    put16(r + 4, (u32)z);
    put16(r + 6, 0);
    put32(r + 8, (5u << 24) | LINKED);
}

/* the pick over five records, flag byte 0x30 (both sides). The projection puts (x, y, 0x400) at depth (0x800 >> 2) = 0x200 and screen (0xA0 + x / 8,
 * 0x78 + y / 8); the player's depth gate is 0x100 + 0x32. Expectations from the asm (Nearobj_pick_screen_centre.s), each choice with a margin of at least 2 pixels:
 *   0 (0x40, 0, 0x400): x 0xA8, distance 8: first window (depth < 0x500, x 0x83..0xBD, y 1..0xEF) and the mode window (depth < 0x300, 0x80 < x < 0xC0,
 *     0x40 < y < 0xB0): kept by both (the best distances start at |0xA0 - 0x7FFFFFFF|);
 *   1 (-0x80, 0, 0x400): x 0x90, distance 0x10: in both windows, nearer to neither best (the mode side compares with the kept x, 0xA8: distance 8;
 *     against the kept y, 0x78, it would win);
 *   2 (0x30, 0x200, 0x400): x 0xA6, y 0xB8: distance 6 < 8 in the first window; above the mode window's y max: first side index 2;
 *   3 (8, -0x400, 0x400): x 0xA1, y -8: y outside the first window (unsigned y - 1), outside the mode window: kept by neither;
 *   4 (0, 0, -0x2E0): depth 0x120 >> 2 = 0x48, under the gate: kept by neither, though it lies on the centre column. It is the last tested point, so it
 *     is the vector both calls get.
 * So Player_start_hit_effect(&cur, 1, rec, 2, 0), then Player_start_hit_effect(&cur, 1, rec, 0, 1). */
static void pick_case(void) {
    u8 win_save[12];
    u8 *pl = ps1ram + PLAYER;

    memcpy(win_save, ps1ram + WIN, sizeof win_save);
    scene(OBJ_B, 5);
    pl[0x174] = 0x30; /* PS1-layout: the flag byte, both sides */
    put16(ps1ram + WIN + 0, 0x300);
    put16(ps1ram + WIN + 2, 0x80);
    put16(ps1ram + WIN + 4, 0xC0);
    put16(ps1ram + WIN + 6, 0x40);
    put16(ps1ram + WIN + 8, 0xB0);
    memset(ps1ram + NEAR, 0, 12 * 5);
    put_near(0, 0x40, 0, 0x400);
    put_near(1, -0x80, 0, 0x400);
    put_near(2, 0x30, 0x200, 0x400);
    put_near(3, 8, -0x400, 0x400);
    put_near(4, 0, 0, -0x2E0);
    Nearobj_pick_screen_centre();
    FT_CHECK(calls == 2);
    FT_CHECK(log_found[0] == 1 && log_index[0] == 2 && log_side[0] == 0);
    FT_CHECK(log_found[1] == 1 && log_index[1] == 0 && log_side[1] == 1);
    FT_CHECK(last_rec == ps1ram + PLAYER);
    FT_CHECK(have_cur && snap_vx == 0 && snap_vy == 0 && snap_vz == -0x2E0);
    memset(ps1ram + NEAR, 0, 12 * 5);
    memcpy(ps1ram + WIN, win_save, sizeof win_save);
}

void functest_Nearobj_pick_screen_centre(void) {
    u32 cnt;

    ft_hook_Player_start_hit_effect = standin_80035724;
    /* the object elsewhere: the count stays 1, the record is found: Player_start_hit_effect(&cur, 1, rec, 0, 0) once */
    scene(OBJ_B, 1);
    Nearobj_pick_screen_centre();
    memcpy(&cnt, ps1ram + CNT, 4);
    FT_CHECK(cnt == 1);
    FT_CHECK(calls == 1 && last_found == 1 && last_index == 0 && last_side == 0 && last_rec == ps1ram + PLAYER);
    FT_CHECK(have_cur && snap_vx == 0 && snap_vy == 0 && snap_vz == 0x300);
    {
        u32 w;
        memcpy(&w, ps1ram + OBJ_B + 0xBC, 4);
        FT_CHECK(w == 0);
        memcpy(&w, ps1ram + OBJ_B + 0xC0, 4);
        FT_CHECK(w == 0);
    }

    /* the marked object's +0xC0 is the counter: Nearobj_project_and_clear_vertices clears it, the asm reads n = 0 afterwards, finds nothing: Player_start_hit_effect(_, 0, rec, -1, 0) */
    scene(OBJ_A, 1);
    Nearobj_pick_screen_centre();
    memcpy(&cnt, ps1ram + CNT, 4);
    FT_CHECK(cnt == 0);
    FT_CHECK(calls == 1 && last_found == 0 && last_index == -1 && last_side == 0 && last_rec == ps1ram + PLAYER);

    pick_case();

    ft_hook_Player_start_hit_effect = NULL;
    cleanup();
}
