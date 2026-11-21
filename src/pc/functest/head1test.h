/* DATA-OK: hand-derived face bytes, UV words and memory layout for head-1 regressions. */
#ifndef HEAD1TEST_H
#define HEAD1TEST_H
#include "rendtest.h"
#define H1_ENTRY 0x00153000u
#define H1_FACES 0x00153100u
#define H1_COLS 0x00153300u

/* These rows transcribe only the asm prefix up to a cull or a head-1 trap.
 * They compare every scratchpad byte, the full OT/primitive window, inputs,
 * all 64 GTE registers and untouched RAM. No production call builds want. */
static void h1_model(int kind, int bitfield) {
    u32 flags = lt_rd(ps1ram, H1_FACES), k, p = LT_PRIM;
    u32 clut = lt_rd(g_scratch, 0x1C8);
    s16 origin[3];

    memcpy(origin, g_scratch + 0x140, sizeof(origin));
    lt_wr(g_scratch, 0x1FC, 1);
    lt_wr(g_scratch, 0x158, clut & 0xFFFF0000u);
    lt_wr(g_scratch, 0x15C, clut << 16);
    for (k = 0; k < 4; k++) {
        const u8 *v = ps1ram + H1_FACES + 4 + 3 * k;
        s16 xyz[3] = {origin[0] + (s8)v[0], origin[1] - v[1], origin[2] + (s8)v[2]};

        /* PS1-layout: three halfwords in each eight-byte vertex record. */
        memcpy(g_scratch + 0x198 + 8 * k, xyz, sizeof(xyz));
        if (k == 2) {
            u32 j;
            for (j = 0; j < 6; j++)
                pc_gte_mtc2(j, lt_rd(g_scratch, 0x198 + 4 * j));
            pc_gte_cmd(RT_RTPT);
        }
    }
    pc_gte_cmd(RT_NCLIP);
    lt_wr(g_scratch, 0x14C, flags);
    if (kind == 0) {
        FT_CHECK(pc_gte_mfc2(24) == 0); /* the zero-NCLIP branch */
        return;
    }
    FT_CHECK((s32)pc_gte_mfc2(24) > 0);
    for (k = 0; k < 3; k++) {
        u32 xy = pc_gte_mfc2(12 + k);
        lt_wr(ps1ram, p + 8 + 8 * k, xy);
        lt_wr(g_scratch, 0x160 + 4 * k, xy);
    }
    pc_gte_mtc2(0, lt_rd(g_scratch, 0x1B0));
    pc_gte_mtc2(1, lt_rd(g_scratch, 0x1B4));
    pc_gte_cmd(RT_RTPS);
    lt_wr(g_scratch, 0x154, (flags & 0x02FFFFFFu) | 0x2C000000u);
    lt_wr(ps1ram, p + 0x20, pc_gte_mfc2(14));
    lt_wr(g_scratch, 0x16C, pc_gte_mfc2(14));
    if (kind == 1) { /* all four depths are 0xC0: after the screen test, depth culls */
        for (k = 0; k < 4; k++)
            FT_CHECK(pc_gte_mfc2(16 + k) == 0xC0);
    } else if (kind == 2) { /* all corners and both diagonal midpoints are offscreen */
        for (k = 0; k < 4; k++)
            FT_CHECK((s16)lt_rd(g_scratch, 0x160 + 4 * k) >= 320);
    } else if (kind == 3) { /* direct draw, immediately before the load through head 1 */
        lt_wr(ps1ram, p + 0x14, (lt_rd(ps1ram, H1_COLS) >> 16) | lt_rd(g_scratch, 0x15C));
        lt_wr(ps1ram, p + 0x1C, lt_rd(ps1ram, H1_COLS + 4) & 0xFFFFu);
        lt_wr(ps1ram, p + 0x24, lt_rd(ps1ram, H1_COLS + 4) >> 16);
        if (bitfield)
            lt_wr(ps1ram, p, 0x09000000); /* Model_draw_entry_mode1 stores the tag before its head load. */
    } /* kind 4: split, immediately before slot 1 would be stored at 0x13C */
}

static void h1_rows(void (*draw)(u8 *), int bitfield) {
    static const RtReg regions[] = {{"OT and primitives", LT_WIN, LT_WIN_LEN}, {"entry", H1_ENTRY, 8},
                                   {"face", H1_FACES, 16}, {"UV", H1_COLS, 0x40}, {"scratchpad", RT_SP, LT_SPAD_LEN}};
    static const char *const names[] = {"head 1 NCLIP cull", "head 1 depth cull", "head 1 screen cull", "head 1 draw load", "head 1 split slot"};
    static RtImg before, want, got, early;
    u32 kind;

    rt_use(regions, sizeof(regions) / sizeof(regions[0]));
    rt_snap_outside();
    for (kind = 0; kind < 5; kind++) {
        u8 a[4] = {0, 16, 0, 16}, b[4] = {16, 0, 0, 0}, c[4] = {0, 16, 0, 0};
        s16 origin[3] = {kind == 2 ? 512 : 0, 16, kind == 1 ? 0xC0 : 0x100};

        if (bitfield && kind == 2)
            continue; /* Model_draw_entry_mode1 has no screen cull. */
        lt_scene(1);
        lt_gte(0, 0x100, 160, 120);
        pc_gte_mtc2(30, 0); /* LZCR = 32, also after restoring this snapshot through LZCS. */
        memset(g_scratch + 0x100, 0xA5, 0xC0);
        memcpy(g_scratch + 0x140, origin, sizeof(origin));
        lt_wr(g_scratch, 0x1C8, 0x00453EF4);
        if (kind == 0) { /* first three corners collinear */
            a[3] = 8;
            b[0] = 8;
            b[2] = 16;
            b[3] = 0;
        } else if (kind == 4) { /* area 4096, above both size thresholds */
            a[1] = a[3] = b[0] = c[1] = 64;
        }
        lt_wr(ps1ram, H1_FACES, 0x10404040);
        memcpy(ps1ram + H1_FACES + 4, a, 4);
        memcpy(ps1ram + H1_FACES + 8, b, 4);
        memcpy(ps1ram + H1_FACES + 12, c, 4);
        lt_wr(ps1ram, H1_ENTRY, H1_COLS);
        lt_wr(ps1ram, H1_ENTRY + 4, (1u << 24) | H1_FACES);
        lt_wr(ps1ram, H1_COLS, 0x12345678);
        lt_wr(ps1ram, H1_COLS + 4, 0x9ABCDEF0);
        rt_grab(&before);
        h1_model((int)kind, bitfield);
        rt_grab(&want);
        FT_CHECK(rt_outside_same(names[kind], "asm prefix"));
        /* The old early-skip hand mutant performs only the three prologue stores. */
        early = before;
        rt_w32(&early, RT_SP | 0x1FC, 1);
        rt_w32(&early, RT_SP | 0x158, 0x00450000);
        rt_w32(&early, RT_SP | 0x15C, 0x3EF40000);
        FT_CHECK(rt_diff(&early, &want) != NULL);
        rt_put(&before);
        draw(ps1ram + H1_ENTRY);
        rt_grab(&got);
        if (rt_diff(&got, &want))
            fprintf(stderr, "%s: %s\n", names[kind], rt_diff(&got, &want));
        FT_CHECK(rt_diff(&got, &want) == NULL);
        FT_CHECK(rt_outside_same(names[kind], "C"));
    }
}

#endif
