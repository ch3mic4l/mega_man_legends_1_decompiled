/* DATA-OK: synthetic kernel words, TCB, exception names, label rows, format strings and frame state of our own.
 * Oracle: main/game/Debug_draw_crash_screen.s (1228 bytes), the crash screen. It copies the 16 name words at Debug_exception_name_table and the 48 words of the TCB (the PCB word at
 * 0x108, then its first word) to the frame, takes cause (+0x98) and epc (+0x88), calls ExitCriticalSection, makes the 12 display-buffer stores, clears
 * Frame_skip_scene_draw, calls func_80020A40, then loops: VSync(0); PutDispEnv/PutDrawEnv/DrawOTag of the current GameDB (D_80098934 reloaded each call);
 * Pads_update; the buffer flip (scratch +0 toggled, D_80098934, +0x3C); ClearOTagR of the db's 8 entries, then of the 0x1000-entry table chosen by the
 * scratch byte read again; scratch +0x70 = 0x801B8000 + (byte << 17); Debug_draw_text; Debug_text_page = 0; the title row with the name of the cause's code;
 * pad bit 1 pages ((page + 1) & 3), bit 0x1000 toggles the cursor; a page other than 0 steps and dumps the cursor (Debug_move_memory_cursor, Debug_mem_view_draw(page - 1))
 * and loops; page 0 prints the break code's row (0x1800 / 0x1C00, else the code at 0x3010) when the code is 9, epc, the 37 labels, r0..r31 in two
 * columns (split at 20) and the 5 rows of epc/hi/lo/sr/cause. The model makes the same calls itself, through the same real Debug_text_append, Debug_move_memory_cursor,
 * Debug_mem_view_draw and func_80020A40; every wrapped call (VSync, the four GPU calls, Pads_update, Debug_draw_text) is an event checked in order with a hash of
 * the state at it (ps1ram areas, scratch, the number log of ft_hook_numfmt). The events change state behind the C: the name words and TCB change after the
 * first VSync (the copies must be the start's), the instruction at epc changes after frame 3 (it is read each frame), D_80098934 moves at each GPU call
 * (reloaded each call), the scratch byte flips inside ClearOTagR (read again after it), and the pads walk pages 0,1,2,3,3,0 with the toggle set in frames
 * 2-3. Six frames run per case; PC_HOOK(frame) ends the loop. Model-only controls (each must differ on at least one case): toggle ignored, split at 16,
 * break rows swapped, the 0x1000 clear and +0x70 from the flipped value, page mask 1, live names, live registers, no clear of Debug_text_page, PutDrawEnv
 * first, 36 labels, the last rows at 0x100E0, no loop after a dump, isbg not stored, D_80098934 read once, the instruction read once. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "hooks.h"
#include "kernel.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "debugtext.h"
#include "psyq/libapi.h"
#include <setjmp.h>
#include <stdint.h>
#include <string.h>
s32 Debug_draw_crash_screen(void);
void func_80020A40(void);
void Debug_move_memory_cursor(u32 *cursor);
void Debug_mem_view_draw(u32 addr, u32 mode);
extern s32 (*ft_scene_vsync)(s32);
extern u8 Debug_crash_hex_format[];
extern u8 Debug_memory_word_row_format[];
extern u8 Debug_memory_halfword_row_format[];
#define K PS1_KSEG0_BASE
#define DB 0xC0C48u
#define BUF 0xB0000u
#define TCB 0x1E0100u
#define INSN 0x1E0200u
#define NAMES 0x1E0300u
#define ALTNAMES 0x1E0380u
#define LABELS 0x1E0400u
#define VSYNC 7600
#define FRAMES 6
#define NFLAW 16
#define MAXEV 96
typedef struct { int k; long long a, b; unsigned long long h; } Ev;
static Ev want[MAXEV], alt[MAXEV];
static Ev *rec;
static int nrec, checking, cursor, count, bad;
static unsigned vs;
static unsigned long long lh;
static unsigned ln;
static jmp_buf done;
static u8 saved[PS1_RAM_SIZE], start_img[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_s[PS1_SCRATCH_SIZE], start_s[PS1_SCRATCH_SIZE], expected_s[PS1_SCRATCH_SIZE];
static u32 rng;
static u32 rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static void word(u8 *ram, unsigned o, u32 v) { memcpy(ram + o, &v, 4); }
static u32 rd(unsigned o) { u32 v; memcpy(&v, ps1ram + o, 4); return v; }
static void half(unsigned o, u16 v) { memcpy(ps1ram + o, &v, 2); }
static u16 rdh(unsigned o) { u16 v; memcpy(&v, ps1ram + o, 2); return v; }
static unsigned offset(long long p) { return (unsigned)((uintptr_t)p - (uintptr_t)ps1ram); }
static long long pointer(unsigned o) { return (long long)(uintptr_t)(ps1ram + o); }
static unsigned sym(const void *p) { return PS1_A(p) - K; }
static unsigned long long mix(unsigned long long h, u32 v) { return (h ^ v) * 0x100000001B3ull; }
static unsigned long long hash_area(unsigned long long h, const u8 *m, unsigned a, unsigned b) {
    unsigned o; u32 v;
    for (o = a; o < b; o += 4) { memcpy(&v, m + o, 4); h = mix(h, v); }
    return h;
}
static unsigned long long state(void) {
    unsigned long long h = 0xCBF29CE484222325ull;
    h = hash_area(h, ps1ram, 0x97000, 0x9A000); h = hash_area(h, ps1ram, 0xA4D40, 0xACD40); h = hash_area(h, ps1ram, DB, 0xC0E00);
    h = hash_area(h, ps1ram, 0x10000, 0x10080); h = hash_area(h, ps1ram, 0x80730, 0x80870); h = hash_area(h, ps1ram, 0x1E0000, 0x1E0700);
    h = hash_area(h, ps1ram, BUF, BUF + 0x4000); h = hash_area(h, g_scratch, 0, 0x100);
    return mix(mix(h, (u32)lh ^ (u32)(lh >> 32)), ln);
}
static s32 numfmt(u32 flags, u32 value, u32 buf, s32 width) {
    u8 *p = PS1_P(u8, buf);
    lh = mix(mix(mix(lh, flags), (u32)value), (u32)width); ln++;
    /* PS1-layout: two bytes of the text buffer */
    p[0] = (u8)value; p[1] = (u8)((u32)value >> 8);
    return 2;
}
static const u16 pad_page[FRAMES] = {0, 1, 0x1001, 1, 0x1000, 1};
static const u16 pad_move[FRAMES] = {0, 0x40 | 0x8000, 0x40, 0x40, 0x40 | 0x4000, 0};
static long long effect(int k, long long a, long long b) {
    unsigned f = vs - 1, i, o, p;
    switch (k) {
    case VSYNC:
        vs++;
        if (vs == 1) {
            for (i = 0; i < 16; i++) word(ps1ram, 0x10000 + 4 * i, K + ALTNAMES + 8 * i);
            for (i = 0; i < 48; i++) if (i != 34) word(ps1ram, TCB + 4 * i, rd(TCB + 4 * i) ^ 0x5A5A0F0Fu);
        }
        if (vs == 4) {
            u32 n = rd(INSN);
            word(ps1ram, INSN, n == 0x6000D ? 0x7000D : n == 0x7000D ? 0x0012345D : 0x6000D);
        }
        return 0;
    case FTG_FRAME_DISP_ENV: case FTG_FRAME_DRAW_ENV: case FTG_FRAME_DRAW_OT:
        word(ps1ram, 0x98934, rd(0x98934) == K + DB ? K + DB + 0x90 : K + DB);
        return a;
    case FTG_FRAME_PADS:
        half(0xC0D92, pad_page[f]); half(0xC0D8E, pad_move[f]);
        return 0;
    case FTG_FRAME_CLEAR_OT:
        o = offset(a); p = o + 4 * (unsigned)(b - 1);
        word(ps1ram, o, 0xC1EA0000u + vs); word(ps1ram, p, 0xC1EB0000u + (unsigned)b);
        if ((b == 8 && f % 3 == 1) || (b == 0x1000 && f % 3 == 2)) g_scratch[0] ^= 1;
        return a;
    case FTG_FRAME_STEP203A8:
        word(ps1ram, 0x9893C, K + BUF); ps1ram[0x987D4] = 5; ps1ram[0x987DC] = 7;
        return 0;
    }
    bad++;
    return 0;
}
static long long hook(int k, long long a, long long b, long long c) {
    unsigned long long h = state();
    if (c != 0) bad++;
    if (checking) {
        Ev *e;
        if (cursor >= count) { bad++; longjmp(done, 2); }
        e = &want[cursor++];
        if (k != e->k || a != e->a || b != e->b || h != e->h) bad++;
    } else if (nrec < MAXEV) {
        rec[nrec].k = k; rec[nrec].a = a; rec[nrec].b = b; rec[nrec].h = h; nrec++;
    } else bad++;
    return effect(k, a, b);
}
static s32 sync_hook(s32 mode) { return (s32)hook(VSYNC, mode, 0, 0); }
static void stop(void) { longjmp(done, 1); }
static int run_bounded(void) { int result = setjmp(done); if (result == 0) Debug_draw_crash_screen(); return result; }
static u32 pos(unsigned row) { /* a CrashRow at 0x80730 + 8 * row: x, y, z, pad, then the label's address */
    const u8 *r = ps1ram + 0x80730 + 8 * row;
    return ((u32)r[0] << 3) | ((u32)r[1] << 12) | ((u32)r[2] << 17); /* PS1-layout: CrashRow bytes +0 x, +1 y, +2 z */
}
static const u8 *label(unsigned row) { return ps1ram + (rd(0x80730 + 8 * row + 4) - K); }
static void put(u32 p, const u8 *fmt, u32 v) { Debug_text_append(p, fmt, (s32)v); }
static void model(int flaw) {
    u32 names[16], regs[48], cursors[2], cause, epc, code, insn0, page = 0, toggle = 0, buf, s, pad, hi, col, tcb;
    unsigned f, i, n, db;
    for (i = 0; i < 16; i++) names[i] = rd(0x10000 + 4 * i);
    tcb = rd(rd(0x108) - K) - K;
    for (i = 0; i < 48; i++) regs[i] = rd(tcb + 4 * i);
    cause = regs[38]; epc = regs[34]; insn0 = rd(epc - K);
    half(DB + 0x1E, 0); half(DB + 0x16, 0); half(DB + 2, 0x100); if (flaw != 14) ps1ram[DB + 0x2C] = 1; ps1ram[DB + 0x2A] = 0; ps1ram[DB + 0x2B] = 1;
    half(DB + 0x90 + 0x1E, 0x100); half(DB + 0x90 + 0x16, 0x100); half(DB + 0x90 + 2, 0);
    ps1ram[DB + 0x90 + 0x2C] = 1; ps1ram[DB + 0x90 + 0x2A] = 0; ps1ram[DB + 0x90 + 0x2B] = 1;
    word(ps1ram, 0x98824, 0); func_80020A40();
    code = (cause >> 2) & 0xF; cursors[0] = K; cursors[1] = PS1_SCRATCH_BASE;
    for (f = 0; f < FRAMES; f++) {
        hook(VSYNC, 0, 0, 0);
        if (flaw == 15) {
            unsigned d = rd(0x98934) - K;
            hook(FTG_FRAME_DISP_ENV, pointer(d), 0, 0); hook(FTG_FRAME_DRAW_ENV, pointer(d + 0x14), 0, 0); hook(FTG_FRAME_DRAW_OT, pointer(d + 0x8C), 0, 0);
        } else {
            if (flaw == 10) { hook(FTG_FRAME_DRAW_ENV, pointer(rd(0x98934) - K + 0x14), 0, 0); hook(FTG_FRAME_DISP_ENV, pointer(rd(0x98934) - K), 0, 0); }
            else { hook(FTG_FRAME_DISP_ENV, pointer(rd(0x98934) - K), 0, 0); hook(FTG_FRAME_DRAW_ENV, pointer(rd(0x98934) - K + 0x14), 0, 0); }
            hook(FTG_FRAME_DRAW_OT, pointer(rd(0x98934) - K + 0x8C), 0, 0);
        }
        hook(FTG_FRAME_PADS, 0, 0, 0);
        buf = g_scratch[0] ^ 1; db = DB + 0x90 * buf;
        word(ps1ram, 0x98934, K + db); g_scratch[0] = (u8)buf; word(g_scratch, 0x3C, K + 0xA4D40 + (buf << 14));
        hook(FTG_FRAME_CLEAR_OT, pointer(db + 0x70), 8, 0);
        s = flaw == 4 ? buf : g_scratch[0];
        hook(FTG_FRAME_CLEAR_OT, pointer(0xA4D40 + (s << 14)), 0x1000, 0);
        s = flaw == 5 ? buf : g_scratch[0];
        word(g_scratch, 0x70, CRASH_PRIM_BUF + ((u32)s << 17));
        hook(FTG_FRAME_STEP203A8, 0, 0, 0);
        if (flaw != 9) ps1ram[0x987D4] = 0;
        Debug_text_append(pos(37), label(37), (s32)(flaw == 7 ? rd(0x10000 + 4 * code) : names[code]));
        pad = rdh(0xC0D92);
        if (pad & 1) page = (page + 1) & (flaw == 6 ? 1 : 3);
        if (pad & 0x1000) toggle ^= 1;
        if (page != 0) {
            u32 *c = &cursors[flaw == 1 ? 0 : toggle];
            Debug_move_memory_cursor(c); Debug_mem_view_draw(*c, (s32)page - 1);
            if (flaw != 13) continue;
        }
        if (code == 9) {
            hi = (flaw == 16 ? insn0 : rd(epc - K)) >> 6;
            if (hi == (flaw == 3 ? 0x1C00u : 0x1800u)) Debug_text_append(pos(39), label(39));
            else if (hi == (flaw == 3 ? 0x1800u : 0x1C00u)) Debug_text_append(pos(38), label(38));
            else put(0x3010, Debug_crash_hex_format, hi);
        }
        put(0x20B0, Debug_crash_hex_format, epc);
        n = flaw == 11 ? 36 : 37;
        for (i = 0; i < n; i++) Debug_text_append(pos(i), label(i));
        col = 0;
        for (i = 0; i < 32; i++) {
            if (i >= (flaw == 2 ? 16u : 20u)) col = 1;
            put(((col * 20 + 7) << 3) | ((i - col * 20 + 4) << 12), Debug_crash_hex_format, flaw == 8 ? rd(tcb + 4 * (2 + i)) : regs[2 + i]);
        }
        for (i = 0; i < 5; i++) put((flaw == 12 ? 0x100E0 : 0x100D8) + i * 0x1000, Debug_crash_hex_format, flaw == 8 ? rd(tcb + 4 * (34 + i)) : regs[34 + i]);
    }
}
static void build(unsigned c) {
    static const u32 insns[4] = {0x6000D, 0x7000D, 0, 0x6000D};
    static const u32 codes[4] = {9, 9, 9, 4};
    unsigned i, j, kind = c & 3;
    u32 insn;
    memcpy(ps1ram, saved, PS1_RAM_SIZE); memcpy(g_scratch, saved_s, PS1_SCRATCH_SIZE);
    rng = 0x1246C001u + c * 0x9E3779B9u;
    word(ps1ram, 0x108, K + 0x1E0000); word(ps1ram, 0x1E0000, K + TCB);
    for (i = 0; i < 48; i++) word(ps1ram, TCB + 4 * i, rnd());
    insn = insns[kind] ? insns[kind] : (rnd() & ~0x3Fu) | 0xD;
    if ((insn >> 6) == 0x1800 || (insn >> 6) == 0x1C00) insn ^= 0x40000;
    if (insns[kind]) insn = insns[kind];
    word(ps1ram, INSN, insn); word(ps1ram, TCB + 34 * 4, K + INSN);
    word(ps1ram, TCB + 38 * 4, (rnd() & ~0x3Cu) | (codes[kind] << 2));
    for (i = 0; i < 16; i++) {
        word(ps1ram, 0x10000 + 4 * i, K + NAMES + 8 * i);
        memcpy(ps1ram + NAMES + 8 * i, "Na", 2); ps1ram[NAMES + 8 * i + 2] = (u8)('a' + i); ps1ram[NAMES + 8 * i + 3] = 0;
        memcpy(ps1ram + ALTNAMES + 8 * i, "Ma", 2); ps1ram[ALTNAMES + 8 * i + 2] = (u8)('a' + i); ps1ram[ALTNAMES + 8 * i + 3] = 0;
    }
    for (i = 0; i < 40; i++) {
        u8 *r = ps1ram + 0x80730 + 8 * i, *s = ps1ram + LABELS + 16 * i;
        r[0] = (u8)(rnd() % 40); r[1] = (u8)(rnd() % 30); r[2] = (u8)(rnd() & 1); r[3] = (u8)rnd(); /* PS1-layout: CrashRow +0..+3 */
        word(ps1ram, 0x80730 + 8 * i + 4, K + LABELS + 16 * i);
        for (j = 0; j < 5; j++) s[j] = (u8)('a' + rnd() % 26);
        s[5] = 0; /* PS1-layout: the label string's terminator */
    }
    memcpy(ps1ram + LABELS + 16 * 37, "T%sU", 5);
    memcpy(ps1ram + sym(Debug_crash_hex_format), "Q%08x", 6);
    memcpy(ps1ram + sym(Debug_memory_word_row_format), "A%xB%xC%x", 10);
    memcpy(ps1ram + sym(Debug_memory_halfword_row_format), "H%xI%xJ%xK%xL%x", 16);
    word(ps1ram, 0x98A58, 0); word(ps1ram, 0x98824, 0x77); word(ps1ram, 0x97C3C, 0x55);
    for (i = 0; i < 0x120; i += 4) word(ps1ram, DB + i, rnd());
    for (i = 0; i < 2; i++) {
        unsigned d = DB + 0x90 * i;
        ps1ram[d + 0x2A] = ps1ram[d + 0x2B] = ps1ram[d + 0x2C] = 0xA5;
        half(d + 2, 0x5A5A); half(d + 0x16, 0x5A5A); half(d + 0x1E, 0x5A5A);
    }
    word(ps1ram, 0x98934, K + DB + 0x90 * ((c >> 2) & 1));
    g_scratch[0] = (u8)((c >> 3) & 1);
    for (i = 0; i < 0x80; i++) ps1ram[0x80 + i] = (u8)rnd();
    for (i = 0x80; i < 0x100; i++) g_scratch[i] = (u8)rnd();
    memcpy(start_img, ps1ram, PS1_RAM_SIZE); memcpy(start_s, g_scratch, PS1_SCRATCH_SIZE);
}
static void reset(void) { memcpy(ps1ram, start_img, PS1_RAM_SIZE); memcpy(g_scratch, start_s, PS1_SCRATCH_SIZE); vs = 0; lh = 0; ln = 0; }
void functest_Debug_draw_crash_screen(void) {
    FtGenHook *old = ft_hook_solsw105; s32 (*oldsync)(s32) = ft_scene_vsync; FtNumFmtHook *oldfmt = ft_hook_numfmt;
    unsigned seen[NFLAW + 1] = {0}, c, flaw, wantn, i;
    unsigned long long wlh;
    memcpy(saved, ps1ram, PS1_RAM_SIZE); memcpy(saved_s, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_solsw105 = hook; ft_scene_vsync = sync_hook; ft_hook_numfmt = numfmt;
    for (c = 0; c < 16; c++) {
        int result; s32 d0; u32 frames;
        build(c);
        reset(); checking = 0; bad = 0; rec = want; nrec = 0; model(0); count = nrec; wantn = ln; wlh = lh;
        FT_CHECK(bad == 0 && count == FRAMES * 8 && ln > 0);
        memcpy(expected, ps1ram, PS1_RAM_SIZE); memcpy(expected_s, g_scratch, PS1_SCRATCH_SIZE);
        for (flaw = 1; flaw <= NFLAW; flaw++) {
            reset(); rec = alt; nrec = 0; model((int)flaw);
            if (nrec != count || memcmp(alt, want, sizeof(Ev) * (unsigned)count) != 0 || ln != wantn || lh != wlh
                || memcmp(ps1ram, expected, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, expected_s, PS1_SCRATCH_SIZE) != 0) seen[flaw]++;
        }
        reset(); checking = 1; cursor = 0; bad = 0;
        EnterCriticalSection(); d0 = pc_kernel_critical_depth();
        pc_hooks_set_frame_limit(FRAMES, stop); result = run_bounded(); frames = pc_hooks_frames_completed(); pc_hooks_set_frame_limit(0, NULL);
        checking = 0;
        FT_CHECK(result == 1 && frames == FRAMES);
        FT_CHECK(bad == 0 && cursor == count);
        FT_CHECK(ln == wantn && lh == wlh);
        FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, expected_s, PS1_SCRATCH_SIZE) == 0);
        FT_CHECK(pc_kernel_critical_depth() == d0 - 1);
        if (pc_kernel_critical_depth() != d0 - 1) ExitCriticalSection();
        for (i = 0; i < 2; i++) {
            unsigned d = DB + 0x90 * i;
            FT_CHECK(rdh(d + 0x1E) == (i ? 0x100 : 0) && rdh(d + 0x16) == (i ? 0x100 : 0) && rdh(d + 2) == (i ? 0 : 0x100));
            FT_CHECK(ps1ram[d + 0x2C] == 1 && ps1ram[d + 0x2A] == 0 && ps1ram[d + 0x2B] == 1);
        }
        FT_CHECK(rd(0x98824) == 0 && rd(0x97C3C) == 0);
    }
    for (flaw = 1; flaw <= NFLAW; flaw++) FT_CHECK(seen[flaw] >= 1);
    ft_hook_solsw105 = old; ft_scene_vsync = oldsync; ft_hook_numfmt = oldfmt;
    memcpy(ps1ram, saved, PS1_RAM_SIZE); memcpy(g_scratch, saved_s, PS1_SCRATCH_SIZE);
}
