/* DATA-OK: synthetic row bytes, addresses and format strings of our own.
 * Model: main/game/func_80012A5C.s (360 bytes): Debug_text_page = 0 (byte); then by the mode a1: 0 = 16 rows of Debug_text_append(pos | 0x10, Debug_memory_word_row_format, row, lw 0(row),
 * lw 4(row)); 1 = 16 rows of Debug_text_append(pos | 0x10, Debug_memory_halfword_row_format, row, lhu 0, 2, 4, 6); 2 = 16 rows of Debug_text_append(pos | 0x10, D_80010040, row, lbu 0..7); any other
 * mode nothing more. pos starts at 0x5000 and steps by 0x1000, the row by 8. The model makes the asm's calls itself, through the same (real) Debug_text_append, so the C and
 * the model leave the same text only if every call's position, format, row and values agree in order: the two row-format symbols hold formats of our own ("A%xB%xC%x", ...),
 * the Debug_text_format_number double hands every number to a recorder here (ft_hook_numfmt: flags, value, width logged, two bytes of the value written into the text), and
 * ps1ram, the scratchpad and the log must equal the model's. The formatter's gates are open (Debug_text_page set before the call: 0, unequal to Debug_text_page_shown (the text is
 * dropped unless the clear comes first) or equal). Model-only controls (each must differ from the asm on at least three cases): no clear, 15 rows, the position step
 * 0x800, the row step 4, the words swapped, halfwords sign-extended, bytes sign-extended, mode 3 taken as 2, mode 1 with the word format. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "debugtext.h"
#include <stdint.h>
#include <string.h>
void Debug_mem_view_draw(u32 addr, u32 mode);
extern u8 Debug_memory_word_row_format[];
extern u8 Debug_memory_halfword_row_format[];
#define NFLAW 9
#define NLOG 160
#define BUF 0xBEAD8u
typedef struct { u32 n; u32 a[NLOG][3]; } NumLog;
static NumLog *cur, got;
static u8 saved[PS1_RAM_SIZE], start_img[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_s[PS1_SCRATCH_SIZE], start_s[PS1_SCRATCH_SIZE], expected_s[PS1_SCRATCH_SIZE];
static NumLog want, alt_log;
static const char fmt_w[] = "A%xB%xC%x", fmt_h[] = "H%xI%xJ%xK%xL%x";
static const char fmt_b[] = "%08x %02x %02x %02x %02x %02x %02x %02x %02x";
static void word(u8 *ram, unsigned o, u32 v) { memcpy(ram + o, &v, 4); }
static s32 numfmt(u32 flags, u32 value, u32 buf, s32 width) {
    u8 *p = PS1_P(u8, buf);
    FT_CHECK(cur->n < NLOG);
    if (cur->n < NLOG) {
        cur->a[cur->n][0] = flags;
        cur->a[cur->n][1] = (u32)value;
        cur->a[cur->n][2] = (u32)width;
    }
    cur->n++;
    /* PS1-layout: two bytes of the text buffer */
    p[0] = (u8)value;
    p[1] = (u8)((u32)value >> 8);
    return 2;
}
/* the byte at a PS1 address of the test (KSEG0 RAM or the scratchpad), read without PS1_P */
static u8 *at(u32 a) {
    if (a >= PS1_SCRATCH_BASE && a < PS1_SCRATCH_BASE + PS1_SCRATCH_SIZE) return g_scratch + (a - PS1_SCRATCH_BASE);
    return ps1ram + (a & 0x1FFFFFu);
}
static u32 rd32(u32 a) { u32 v; memcpy(&v, at(a), 4); return v; }
static u16 rd16(u32 a) { u16 v; memcpy(&v, at(a), 2); return v; }
/* the asm's calls on ps1ram; flaw 0 is the asm, 1.. the model-only controls */
static void model(u32 addr, s32 mode, unsigned flaw) {
    unsigned i, rows = flaw == 2 ? 15 : 16;
    u32 step = flaw == 3 ? 0x800 : 0x1000, rstep = flaw == 4 ? 4 : 8;

    if (flaw != 1) ps1ram[0x987D4] = 0;
    if (flaw == 8 && mode == 3) mode = 2;
    for (i = 0; i < rows; i++) {
        u32 pos = (0x5000 + i * step) | 0x10, a = addr + i * rstep;
        if (mode == 0 || (mode == 1 && flaw == 9)) {
            u32 w0 = rd32(a), w1 = rd32(a + 4);
            if (flaw == 5) Debug_text_append(pos, Debug_memory_word_row_format, (s32)a, (s32)w1, (s32)w0);
            else Debug_text_append(pos, Debug_memory_word_row_format, (s32)a, (s32)w0, (s32)w1);
        } else if (mode == 1) {
            if (flaw == 6)
                Debug_text_append(pos, Debug_memory_halfword_row_format, (s32)a, (s16)rd16(a), (s16)rd16(a + 2), (s16)rd16(a + 4), (s16)rd16(a + 6));
            else
                Debug_text_append(pos, Debug_memory_halfword_row_format, (s32)a, rd16(a), rd16(a + 2), rd16(a + 4), rd16(a + 6));
        } else if (mode == 2) {
            u8 *b = at(a);
            /* PS1-layout: the row's bytes 0..7 */
            if (flaw == 7)
                Debug_text_append(pos, (const u8 *)fmt_b, (s32)a, (s8)b[0], (s8)b[1], (s8)b[2], (s8)b[3], (s8)b[4], (s8)b[5], (s8)b[6], (s8)b[7]);
            else /* PS1-layout */
                Debug_text_append(pos, (const u8 *)fmt_b, (s32)a, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
        }
    }
}
static void reset(void) {
    memcpy(ps1ram, start_img, PS1_RAM_SIZE);
    memcpy(g_scratch, start_s, PS1_SCRATCH_SIZE);
}
static int same(const NumLog *g) {
    return g->n == want.n && memcmp(g->a, want.a, sizeof(want.a[0]) * (want.n < NLOG ? want.n : NLOG)) == 0 &&
           memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, expected_s, PS1_SCRATCH_SIZE) == 0;
}
void functest_Debug_mem_view_draw(void) {
    static const s32 modes[] = {0, 1, 2, 3, -1, 7};
    static const u32 addrs[] = {PS1_KSEG0_BASE + 0x100000u, PS1_KSEG0_BASE + 0x1FFF80u, PS1_SCRATCH_BASE + 0x380u, PS1_KSEG0_BASE + 0x8000u};
    static const u8 d4s[][2] = {{0, 7}, {5, 7}, {7, 7}};
    unsigned m, a, d, i, flaw, seen[NFLAW + 1] = {0};
    FtNumFmtHook *oldhook = ft_hook_numfmt;
    u32 s = 0x12A5Cu, before;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_s, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_numfmt = numfmt;
    for (m = 0; m < 6; m++) for (a = 0; a < 4; a++) for (d = 0; d < 3; d++) {
        memcpy(start_img, saved, PS1_RAM_SIZE);
        memcpy(start_s, saved_s, PS1_SCRATCH_SIZE);
        reset();
        for (i = 0; i < 0x80; i++) { s = s * 1664525u + 1013904223u; *at(addrs[a] + i) = (u8)(s >> 16); } /* the 16 rows, random */
        memcpy(ps1ram + PS1_A(Debug_memory_word_row_format) - PS1_KSEG0_BASE, fmt_w, sizeof(fmt_w));
        memcpy(ps1ram + PS1_A(Debug_memory_halfword_row_format) - PS1_KSEG0_BASE, fmt_h, sizeof(fmt_h));
        word(ps1ram, 0x98A58, 0); /* gate bit 0x400000 clear */
        word(ps1ram, 0x98824, 0);
        ps1ram[0x987D4] = d4s[d][0];
        ps1ram[0x987DC] = d4s[d][1];
        word(ps1ram, 0x9893C, PS1_KSEG0_BASE + BUF);
        memset(ps1ram + BUF, 0xEE, 0x4B0);
        memcpy(start_img, ps1ram, PS1_RAM_SIZE);
        memcpy(start_s, g_scratch, PS1_SCRATCH_SIZE);

        cur = &want; want.n = 0;
        model(addrs[a], modes[m], 0);
        memcpy(expected, ps1ram, PS1_RAM_SIZE);
        memcpy(expected_s, g_scratch, PS1_SCRATCH_SIZE);
        memcpy(&before, expected + 0x9893C, 4);
        FT_CHECK(want.n == (m == 0 ? 48u : m == 1 ? 80u : m == 2 ? 144u : 0u)); /* every row reached the text */
        FT_CHECK((before != PS1_KSEG0_BASE + BUF) == (m < 3));
        for (flaw = 1; flaw <= NFLAW; flaw++) {
            reset();
            cur = &alt_log; alt_log.n = 0;
            model(addrs[a], modes[m], flaw);
            if (!same(&alt_log)) seen[flaw]++;
        }
        reset();
        cur = &got; got.n = 0;
        Debug_mem_view_draw(addrs[a], modes[m]);
        FT_CHECK(same(&got));
    }
    for (flaw = 1; flaw <= NFLAW; flaw++) FT_CHECK(seen[flaw] >= 3);
    ft_hook_numfmt = oldhook;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_s, PS1_SCRATCH_SIZE);
}
