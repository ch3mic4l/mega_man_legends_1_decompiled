/* DATA-OK: test file, not game data (offsets, flag bits, format strings of our own and synthetic values only). */
/* Equivalence test of `Debug_text_append` (src/main/debug_text_append.c; asm: asm/us/main/nonmatchings/debug_text_append/Debug_text_append.s of the matching build's
 * split, 1,348 bytes): the debug-text formatter, a variadic function that appends a record to the buffer at Debug_text_queue through the cursor Debug_text_queue_end (m7-card-t8h).
 * The expectation is the asm read instruction by instruction, written as `model()` below with its registers (v0, v1, a0..a3, s0 = the variadic walk, s1 = 0x10000000, the
 * stack slot 0x24(sp) = the format pointer) and its labels over a shadow image of the windows, in the asm's load/store order:
 *   - gates: D_80098A58 & 0x400000, Frame_skip_scene_draw != 0, Debug_text_page (signed byte) != 0 and != Debug_text_page_shown, the cursor not below 0x800BEF88 (unsigned): nothing is written;
 *   - the cursor is stored BEFORE each byte is (the cursor may point at itself); four header bytes: (arg0 & 0x100) >> 8, arg0, arg0 >> 9, (arg0 >> 17) & 7; the first format
 *     byte is read AFTER them (the format may lie over the buffer); a 0 byte ends the record;
 *   - `%`: flag one of - + space 0 (one at most: 0x80000000, 0x2B0, 0x200, 0x40000000), `%%` writes a `%`; width: digits (value), `*` (the next argument), else -1 and
 *     0x80000000 cleared; `l` (0x10000000); conversion x X (flags & 0xF7FFF00F, | 0xF), d i (| 0x08000000; negative: & 0xFFFFF00F | 0x2D0; | 9), u (| 9), o (& .., | 7),
 *     b (& .., | 1): Debug_text_format_number(flags, value, cursor, width) then the cursor (loaded again) += its result; c (the argument's low byte); s (the argument is a PS1 address:
 *     chars up to the 0 with the width counting down, then the cursor back one and spaces while the width is positive); any other character: the format pointer steps back;
 *   - `$$` writes a `$`, `$` + a character in 0x41..0x5C writes character + 0x3E, any other `$` writes nothing; every other character is copied.
 * Three independent views: (1) literal rows (below): each a complete expected image of the windows worked out by hand from the asm (no model) and the callee's calls;
 * (2) `model()`; (3) the C. The model is checked against every literal row, the C against both; ALL of ps1ram and the scratchpad are compared after every call (sf_diff, whose
 * stray-byte controls go through the same detection). Flawed models (FLAW_MAX) must each be rejected by the literal rows and by the seeded sweep. The sweep has families:
 * 0 plain (the format, the arguments' strings and the buffer apart), 1 the format over the buffer (ahead of, at and behind the cursor), 2 the cursor over its own variable,
 * 3 the cursor over the globals' window, 4 the `%s` source over the buffer or the cursor, 5 the cursor at the buffer's end; a family 1..5 case is kept only if the model's
 * run is valid (it stays in the windows and dereferences KSEG0/KSEG1 pointers only: sf_oob; and ends within a step bound), counted.
 * Debug_text_format_number (the number formatter, MATCHING since m7-card-t9a) is replaced by a test double (tools/pc/configure_pc.py, FUNCTEST_DOUBLES: the object that defines it goes into
 * this link with the symbol weakened, the definition below is the strong one): it records its four arguments, returns the next value of a script and writes that many bytes
 * (0x30 + i) at its buffer argument; the model has the same double. The real formatter is not tested here: it is byte-identical to the original (make check). */
#include "functest.h"
#include "screenfix.h"
#include "debugtext.h"
#include "wraps.h"

#include <stdlib.h>

#define A_FLAGS SF_FLAGS         /* D_80098A58 */
#define A_BLOCK SF_BLOCK         /* Frame_skip_scene_draw */
#define A_87D4 0x000987D4u       /* Debug_text_page */
#define A_87DC 0x000987DCu       /* Debug_text_page_shown */
#define A_CUR 0x0009893Cu        /* Debug_text_queue_end */
#define BUF 0x000BEAD8u          /* Debug_text_queue */
#define BEND 0x000BEF88u         /* Debug_text_buffer_end */
#define BUF_LEN 0x6C0u           /* the buffer, the bound and room to run past it */
#define GLOB 0x000987C0u         /* the globals' window */
#define GLOB_LEN 0x2A0u
#define FS 0x00130000u           /* the format strings */
#define FS_LEN 0x300u
#define STR 0x00131000u          /* the %s sources */
#define STR_LEN 0x300u
#define FLAW_MAX 24
#define MAXARG 16
#define STEP_MAX 30000u

static u32 lit_detect[FLAW_MAX + 1];
static int g_cov;
static u32 c_gate[6], c_hdr, c_lit, c_dollar[4], c_pct, c_flag[5], c_wnum, c_wstar, c_wnone, c_l, c_conv[9], c_s_pad, c_s_nul, c_dflt, c_try[6], c_valid[6];

#define CV(x)         \
    do {              \
        if (g_cov)    \
            (x)++;    \
    } while (0)

static u32 kp(u32 off) {
    return PS1_KSEG0_BASE | off;
}
static u32 po(u32 a) {
    if ((a >> 29) != 4u && (a >> 29) != 5u) {
        sf_oob++;
    }
    return a & 0x1FFFFFFFu;
}

static void add_windows(SfImg *m) {
    sf_add(m, GLOB, GLOB_LEN);
    sf_add(m, BUF, BUF_LEN);
    sf_add(m, FS, FS_LEN);
    sf_add(m, STR, STR_LEN);
}

/* ---- the number formatter's double: records, returns the script, writes ---- */
#define NCALL 24
typedef struct {
    u32 n;
    u32 a[NCALL][4];
} CallLog;
static CallLog log_c, log_m;
static s32 g_script[NCALL];

FtNumFmtHook *ft_hook_numfmt;
s32 Debug_text_format_number(u32 flags, u32 value, u32 buf, s32 width) {
    s32 r = g_script[log_c.n % NCALL];
    s32 i;

    if (ft_hook_numfmt) {
        return ft_hook_numfmt(flags, value, buf, width);
    }
    if (log_c.n < NCALL) {
        log_c.a[log_c.n][0] = flags;
        log_c.a[log_c.n][1] = (u32)value;
        log_c.a[log_c.n][2] = buf;
        log_c.a[log_c.n][3] = (u32)width;
    }
    log_c.n++;
    for (i = 0; i < r; i++) {
        ps1ram[(buf & 0x1FFFFFFFu) + (u32)i] = (u8)(0x30 + i);
    }
    return r;
}
static s32 m_callee(SfImg *m, u32 flags, s32 value, u32 buf, s32 width) {
    s32 r = g_script[log_m.n % NCALL];
    s32 i;

    if (log_m.n < NCALL) {
        log_m.a[log_m.n][0] = flags;
        log_m.a[log_m.n][1] = (u32)value;
        log_m.a[log_m.n][2] = buf;
        log_m.a[log_m.n][3] = (u32)width;
    }
    log_m.n++;
    for (i = 0; i < r; i++) {
        sf_st8(m, po(buf) + (u32)i, (u8)(0x30 + i));
    }
    return r;
}

/* ---- the model: the asm, with its registers, on the image ---- */
static u32 steps;
#define STEP()               \
    do {                     \
        if (++steps > STEP_MAX) { \
            sf_oob++;        \
            return;          \
        }                    \
    } while (0)

/* fl: a flaw to build in (0 = the faithful model); V: the variadic words; fs: the format pointer (a PS1 address) */
static void model(SfImg *m, u32 arg0, u32 fs, const s32 *V, int fl) {
    u32 v0, v1, a0 = arg0, a1, a2, a3, s0 = 0, pre22;
    const u32 s1 = 0x10000000u;

    steps = 0;
    log_m.n = 0;
    v0 = sf_ld32(m, A_FLAGS);
    if ((v0 & 0x400000u) != 0) {
        CV(c_gate[0]);
        return;
    }
    v0 = sf_ld32(m, A_BLOCK);
    if (v0 != 0) {
        CV(c_gate[1]);
        return;
    }
    v1 = (u32)(s32)(s8)sf_ld8(m, A_87D4);
    if (v1 != 0) {
        v0 = (u32)(s32)(s8)sf_ld8(m, A_87DC);
        if (v1 != v0) {
            CV(c_gate[2]);
            return;
        }
    }
    v1 = sf_ld32(m, A_CUR);
    v0 = kp(BEND);
    if (fl == 1 ? !(v1 <= v0) : !(v1 < v0)) {
        CV(c_gate[3]);
        return;
    }
    CV(c_hdr);
    pre22 = 0;
    if (fl == 22) {
        pre22 = sf_ld8(m, po(fs)); /* only flawed model 22 reads the format byte before the header stores; the asm's first load of it is at 0x8001FF40 */
    }
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    v0 = (a0 & (fl == 2 ? 0x300u : 0x100u)) >> 8;
    sf_st8(m, po(v1), (u8)v0);
    v1 = sf_ld32(m, A_CUR);
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    sf_st8(m, po(v1), (u8)a0);
    v1 = sf_ld32(m, A_CUR);
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    v0 = a0 >> (fl == 3 ? 8 : 9);
    sf_st8(m, po(v1), (u8)v0);
    v1 = sf_ld32(m, A_CUR);
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    v0 = (a0 >> 17) & (fl == 4 ? 3u : 7u);
    sf_st8(m, po(v1), (u8)v0);
    v1 = fs;
    a2 = 0;
    v0 = fl == 22 ? pre22 : sf_ld8(m, po(v1));
    if (v0 == 0) {
        goto L20348;
    }
    s0 = 0;
L1FF54:
    STEP();
    a1 = sf_ld8(m, po(v1));
    v0 = 0x25;
    a0 = a1 & 0xFFu;
    if (a0 != v0) {
        goto L2028C;
    }
    CV(c_pct);
    v0 = sf_ld8(m, po(v1) + 1);
    v1 = v1 + 2;
    fs = v1;
    v1 = v0 - 0x20;
    v0 = v1 < 0x11u;
    if (v0 == 0) {
        goto L1FFE8;
    }
    switch (v1) {
    case 0:
        goto L1FFB0;
    case 5:
        goto L1FFC4;
    case 11:
        goto L1FFA8;
    case 13:
        goto L1FF9C;
    case 16:
        goto L1FFB8;
    default:
        goto L1FFE8;
    }
L1FF9C:
    CV(c_flag[0]);
    a2 |= fl == 6 ? 0x40000000u : (1u << 31);
    goto L1FFF8;
L1FFA8:
    CV(c_flag[1]);
    a2 |= fl == 5 ? 0x2D0u : 0x2B0u;
    goto L1FFF8;
L1FFB0:
    CV(c_flag[2]);
    a2 |= 0x200u;
    goto L1FFF8;
L1FFB8:
    CV(c_flag[3]);
    a2 |= fl == 7 ? (1u << 31) : 0x40000000u;
    goto L1FFF8;
L1FFC4:
    v0 = sf_ld32(m, A_CUR);
    v1 = v0 + 1;
    sf_st32(m, A_CUR, v1);
    v1 = 0x25;
    sf_st8(m, po(v0), (u8)v1);
    goto L20330;
L1FFE8:
    CV(c_flag[4]);
    v0 = fs;
    v0 = v0 - 1;
    fs = v0;
L1FFF8:
    a0 = fs;
    v1 = sf_ld8(m, po(a0));
    v0 = v1 - 0x30;
    v0 = v0 < 0xAu;
    a1 = a0;
    if (v0 == 0) {
        goto L2005C;
    }
    CV(c_wnum);
    a3 = 0;
L2001C:
    STEP();
    v0 = a3 << 2;
    v0 = v0 + a3;
    a3 = v0 << 1;
    v0 = a1;
    v1 = v0 + 1;
    a0 = sf_ld8(m, po(v0));
    a1 = v1;
    v0 = sf_ld8(m, po(v0) + 1);
    v1 = a3 - 0x30;
    fs = a1;
    v0 = v0 - 0x30;
    v0 = v0 < 0xAu;
    a3 = v1 + a0;
    if (v0 != 0) {
        goto L2001C;
    }
    goto L2008C;
L2005C:
    v1 = v1 & 0xFFu;
    v0 = 0x2A;
    a3 = 0xFFFFFFFFu;
    if (v1 != v0) {
        goto L20080;
    }
    CV(c_wstar);
    if (fl != 8) {
        s0 += 1;
    }
    a3 = (u32)V[s0 - (fl == 8 ? 0 : 1)];
    v0 = a0 + 1;
    fs = v0;
    goto L2008C;
L20080:
    CV(c_wnone);
    if (fl != 9) {
        a2 = a2 & 0x7FFFFFFFu;
    }
L2008C:
    a0 = fs;
    v1 = sf_ld8(m, po(a0));
    v0 = a0 + 1;
    fs = v0;
    v0 = 0x6C;
    if (v1 != v0) {
        goto L200B4;
    }
    CV(c_l);
    a2 = a2 | s1;
    goto L200B8;
L200B4:
    if (fl != 10) {
        fs = a0;
    }
L200B8:
    v0 = fs;
    v1 = sf_ld8(m, po(v0));
    v0 = v0 + 1;
    fs = v0;
    v1 = v1 - 0x58;
    v0 = v1 < 0x21u;
    if (v0 == 0) {
        goto L20274;
    }
    switch (v1) {
    case 0:
    case 32:
        goto L200F4;
    case 10:
        goto L20168;
    case 11:
        goto L201B0;
    case 12:
    case 17:
        goto L20110;
    case 23:
        goto L2014C;
    case 27:
        goto L201D4;
    case 29:
        goto L2013C;
    default:
        goto L20274;
    }
L200F4:
    CV(c_conv[0]);
    a2 = a2 & (fl == 13 ? 0xF7FFF00Fu : 0xF7FFF00Fu);
    s0 += 1;
    a1 = (u32)V[s0 - 1];
    a0 = a2 | (fl == 13 ? 0xEu : 0xFu);
    goto L20180;
L20110:
    CV(c_conv[1]);
    v0 = 0x08000000u;
    s0 += 1;
    a1 = (u32)V[s0 - 1];
    a2 = a2 | v0;
    if ((s32)a1 >= 0) {
        goto L20134;
    }
    v0 = 0xFFFFF00Fu;
    a2 = a2 & (fl == 11 ? 0xFFFFF0FFu : v0);
    a2 = a2 | 0x2D0u;
L20134:
    a0 = a2 | 9u;
    goto L20180;
L2013C:
    CV(c_conv[2]);
    s0 += 1;
    a1 = (u32)V[s0 - 1];
    a0 = a2 | 9u;
    if (fl == 12) {
        a0 |= 0x08000000u;
    }
    goto L20180;
L2014C:
    CV(c_conv[3]);
    a2 = a2 & 0xF7FFF00Fu;
    s0 += 1;
    a1 = (u32)V[s0 - 1];
    a0 = a2 | (fl == 14 ? 6u : 7u);
    goto L20180;
L20168:
    CV(c_conv[4]);
    a2 = a2 & 0xF7FFF00Fu;
    s0 += 1;
    a1 = (u32)V[s0 - 1];
    a0 = a2 | 1u;
L20180:
    a2 = sf_ld32(m, A_CUR);
    {
        s32 r = m_callee(m, a0, (s32)a1, a2, (s32)a3);
        v0 = (u32)r;
    }
    v1 = sf_ld32(m, A_CUR);
    if (fl == 21) {
        v1 = a2;
    }
    v1 = v1 + v0;
    sf_st32(m, A_CUR, v1);
    if (fl != 16) {
        a2 = 0;
    }
    goto L20330;
L201B0:
    CV(c_conv[5]);
    v0 = sf_ld32(m, A_CUR);
    s0 += 1;
    v1 = v0 + 1;
    if (fl != 15) {
        sf_st32(m, A_CUR, v1);
    }
    v1 = (u8)V[s0 - 1];
    sf_st8(m, po(v0), (u8)v1);
    if (fl == 15) {
        sf_st32(m, A_CUR, v0 + 1);
    }
    if (fl == 23) {
        goto L20330;
    }
    goto L20284;
L201D4:
    CV(c_conv[6]);
    s0 += 1;
    v0 = sf_ld32(m, A_CUR);
    a0 = (u32)V[s0 - 1];
    v1 = v0 + 1;
    goto L20208;
L201EC:
    STEP();
    v0 = a3;
    if (v0 == 0) {
        a3 = a3 - 1;
        goto L20220;
    }
    a3 = a3 - 1;
    v0 = sf_ld32(m, A_CUR);
    v1 = v0 + 1;
L20208:
    if (fl == 24) {
        /* flawed: the source byte before the cursor's store */
        a1 = sf_ld8(m, po(a0));
        sf_st32(m, A_CUR, v1);
        v1 = a1;
    } else {
        sf_st32(m, A_CUR, v1);
        v1 = sf_ld8(m, po(a0));
    }
    a0 = a0 + 1;
    sf_st8(m, po(v0), (u8)v1);
    if (v1 != 0) {
        goto L201EC;
    }
L20220:
    v1 = a3;
    v0 = sf_ld32(m, A_CUR);
    v0 = v0 - 1;
    sf_st32(m, A_CUR, v0);
    if ((s32)v1 <= 0) {
        CV(c_s_nul);
        a3 = a3 - 1;
        goto L20284;
    }
    a3 = a3 - 1;
    a1 = 0x20;
L20248:
    STEP();
    CV(c_s_pad);
    a0 = a3;
    v1 = sf_ld32(m, A_CUR);
    a3 = a3 - 1;
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    sf_st8(m, po(v1), (u8)a1);
    if ((s32)a0 > 0) {
        goto L20248;
    }
    a2 = 0;
    goto L20330;
L20274:
    CV(c_dflt);
    v0 = fs;
    v0 = v0 - 1;
    fs = v0;
L20284:
    a2 = 0;
    goto L20330;
L2028C:
    v0 = 0x24;
    if (a0 != v0) {
        goto L20304;
    }
    a1 = sf_ld8(m, po(v1) + 1);
    if (a1 != a0) {
        goto L202D0;
    }
    CV(c_dollar[0]);
    v0 = v1 + 1;
    fs = v0;
    v1 = sf_ld32(m, A_CUR);
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    v0 = fl == 17 ? 0x25u : 0x24u;
    sf_st8(m, po(v1), (u8)v0);
    goto L20320;
L202D0:
    v0 = a1 - 0x41;
    v0 = v0 < (fl == 18 ? 0x1Du : 0x1Cu);
    if (v0 == 0) {
        CV(c_dollar[1]);
        goto L20320;
    }
    CV(c_dollar[2]);
    v0 = v1 + 1;
    fs = v0;
    v1 = sf_ld32(m, A_CUR);
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    v0 = a1 + (fl == 19 ? 0x3Du : 0x3Eu);
    sf_st8(m, po(v1), (u8)v0);
    goto L20320;
L20304:
    CV(c_lit);
    v1 = sf_ld32(m, A_CUR);
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    sf_st8(m, po(v1), (u8)a1);
L20320:
    v0 = fs;
    v0 = v0 + 1;
    fs = v0;
L20330:
    v1 = fs;
    v0 = sf_ld8(m, po(v1));
    if (v0 != 0) {
        goto L1FF54;
    }
L20348:
    v1 = sf_ld32(m, A_CUR);
    v0 = v1 + 1;
    sf_st32(m, A_CUR, v0);
    if (fl != 20) {
        sf_st8(m, po(v1), 0);
    }
}

/* ---- running the C ---- */
static void call_c(u32 arg0, u32 fo, const s32 *V) {
    Debug_text_append(arg0, ps1ram + fo, (s32)V[0], (s32)V[1], (s32)V[2], (s32)V[3], (s32)V[4], (s32)V[5], (s32)V[6], (s32)V[7],
                  (s32)V[8], (s32)V[9], (s32)V[10], (s32)V[11], (s32)V[12], (s32)V[13], (s32)V[14], (s32)V[15]);
}

typedef struct {
    SfImg pre;
    u32 arg0, fo;
    s32 V[MAXARG];
    s32 script[NCALL];
} Case;

static void load_script(const s32 *sc) {
    memcpy(g_script, sc, sizeof(g_script));
}

/* the C against the model `fl` on the case: nonzero = a difference (any byte of RAM, the scratchpad, the callee's calls) */
static int mismatch(Case *c, int fl, u32 *at) {
    SfImg fw = c->pre;
    u32 d, k;
    int bad = 0;

    load_script(c->script);
    sf_to_ram(&c->pre);
    log_c.n = 0;
    call_c(c->arg0, c->fo, c->V);
    sf_quiet = 1;
    sf_oob = 0;
    model(&fw, c->arg0, kp(c->fo), c->V, fl);
    sf_quiet = 0;
    d = sf_diff(&fw);
    if (at != NULL) {
        *at = d;
    }
    if (d != 0 || log_c.n != log_m.n) {
        return 1;
    }
    for (k = 0; k < log_c.n && k < NCALL; k++) {
        if (memcmp(log_c.a[k], log_m.a[k], sizeof(log_c.a[k])) != 0) {
            bad = 1;
        }
    }
    return bad;
}

static void report(const char *what, u32 d) {
    fprintf(stderr, "Debug_text_append: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

/* ---- the base image and the literal rows ---- */
static void base_image(SfImg *m) {
    sf_reset(m);
    add_windows(m);
    memset(m->buf, 0xA5, m->used);
    sf_st32(m, A_FLAGS - 0, 0x10); /* D_80098A58: no bit 0x400000 */
    sf_st32(m, A_BLOCK, 0);
    sf_st8(m, A_87D4, 0);
    sf_st8(m, A_87DC, 0);
}

typedef struct {
    SfImg pre, want;
    u32 arg0, fo;
    s32 V[MAXARG];
    s32 script[NCALL];
    u32 ncall;
    u32 calls[8][4];
} Row;

static void su8(Row *R, u32 off, u32 v) {
    sf_st8(&R->pre, off, (u8)v);
    sf_st8(&R->want, off, (u8)v);
}
static void su32(Row *R, u32 off, u32 v) {
    sf_st32(&R->pre, off, v);
    sf_st32(&R->want, off, v);
}
static void e8(Row *R, u32 off, u32 v) {
    sf_st8(&R->want, off, (u8)v);
}
static void e32(Row *R, u32 off, u32 v) {
    sf_st32(&R->want, off, v);
}
/* the expected bytes of a string (no 0 byte) at off */
static void es(Row *R, u32 off, const char *s) {
    while (*s != 0) {
        e8(R, off++, (u8)*s++);
    }
}

#define C0 (BUF + 0x20u) /* the cursor's start */
#define A0 0x0002A5C3u   /* arg0 of the rows: the header bytes 01 C3 52 01 */

/* a row: format text at FS, cursor at off, header A0; the wanted image starts as "nothing happened" */
static void row_init(Row *R, const char *fmt, u32 cur) {
    u32 i;

    base_image(&R->pre);
    R->want = R->pre;
    R->arg0 = A0;
    R->fo = FS;
    memset(R->V, 0, sizeof(R->V));
    memset(R->script, 0, sizeof(R->script));
    R->ncall = 0;
    for (i = 0; fmt[i] != 0; i++) {
        su8(R, FS + i, (u8)fmt[i]);
    }
    su8(R, FS + i, 0);
    su32(R, A_CUR, kp(cur));
}
/* the expected effect: the header at p, the text bytes after it, a 0 byte, the cursor after the 0 */
static u32 e_record(Row *R, u32 p, const char *text) {
    u32 n = (u32)strlen(text);

    e8(R, p, 1);
    e8(R, p + 1, 0xC3);
    e8(R, p + 2, 0x52);
    e8(R, p + 3, 1);
    es(R, p + 4, text);
    e8(R, p + 4 + n, 0);
    e32(R, A_CUR, kp(p + 5 + n));
    return p + 4 + n;
}
static void expect_call(Row *R, u32 flags, s32 value, u32 buf, s32 width) {
    R->calls[R->ncall][0] = flags;
    R->calls[R->ncall][1] = (u32)value;
    R->calls[R->ncall][2] = buf;
    R->calls[R->ncall][3] = (u32)width;
    R->ncall++;
}

static u32 nrows;

static void row_run(Row *R, const char *name) {
    SfImg mi = R->pre;
    u32 d, k, fl;
    Case c;

    nrows++;
    load_script(R->script);
    /* the model against the literal row */
    sf_quiet = 1;
    sf_oob = 0;
    model(&mi, R->arg0, kp(R->fo), R->V, 0);
    sf_quiet = 0;
    {
        int calls_ok = log_m.n == R->ncall;

        for (k = 0; calls_ok && k < R->ncall; k++) {
            calls_ok = memcmp(log_m.a[k], R->calls[k], sizeof(log_m.a[k])) == 0;
        }
        if (sf_oob != 0 || !calls_ok || sf_diff_img(&mi, &R->want) != 0) {
            fprintf(stderr, "Debug_text_append: row %s: the model differs from the literal row (oob %u, calls %u/%u ok %d, at 0x%X)\n", name, sf_oob, log_m.n, R->ncall, calls_ok,
                    sf_diff_img(&mi, &R->want));
        }
        FT_CHECK(sf_oob == 0 && calls_ok && sf_diff_img(&mi, &R->want) == 0);
    }
    /* the C against the literal row */
    sf_to_ram(&R->pre);
    log_c.n = 0;
    call_c(R->arg0, R->fo, R->V);
    d = sf_diff(&R->want);
    if (d != 0) {
        report(name, d);
    }
    FT_CHECK(d == 0);
    {
        int calls_ok = log_c.n == R->ncall;

        for (k = 0; calls_ok && k < R->ncall; k++) {
            calls_ok = memcmp(log_c.a[k], R->calls[k], sizeof(log_c.a[k])) == 0;
        }
        if (!calls_ok) {
            fprintf(stderr, "Debug_text_append: row %s: the callee's calls differ (%u calls, want %u)\n", name, log_c.n, R->ncall);
        }
        FT_CHECK(calls_ok);
    }
    /* collateral-store controls: one stray byte in the buffer window beyond the record, one in the globals, two in the scratchpad */
    sf_to_ram(&R->pre);
    log_c.n = 0;
    call_c(R->arg0, R->fo, R->V);
    ps1ram[BUF + BUF_LEN - 1u] ^= 0x01u;
    FT_CHECK(sf_diff(&R->want) == BUF + BUF_LEN);
    sf_to_ram(&R->pre);
    log_c.n = 0;
    call_c(R->arg0, R->fo, R->V);
    ps1ram[GLOB + 0x10u] ^= 0x01u;
    FT_CHECK(sf_diff(&R->want) == GLOB + 0x10u + 1u);
    for (k = 0; k < 2; k++) {
        static const u32 SP_AT[2] = {0x40, 0x1FFF};

        sf_to_ram(&R->pre);
        log_c.n = 0;
        call_c(R->arg0, R->fo, R->V);
        g_scratch[SP_AT[k]] ^= 0x01u;
        FT_CHECK(sf_diff(&R->want) == PS1_RAM_SIZE + SP_AT[k] + 1u);
    }
    /* the flawed models: each must differ from the row (the image or the calls) */
    c.pre = R->pre;
    c.arg0 = R->arg0;
    c.fo = R->fo;
    memcpy(c.V, R->V, sizeof(c.V));
    memcpy(c.script, R->script, sizeof(c.script));
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (mismatch(&c, (int)fl, NULL)) {
            lit_detect[fl]++;
        }
    }
}

/* ---- the literal rows (worked out by hand from the asm; the model and the C must both reproduce them) ---- */
static Row rw;

/* one directive `fmt` with the value V[0], script[0] = nd: expects the call (flags, value, the cursor after the header, width) and the digits '0'.. as the text */
static void num_row(const char *name, const char *fmt, s32 v, u32 flags, s32 width, s32 nd) {
    char txt[16];
    s32 i;

    row_init(&rw, fmt, C0);
    rw.V[0] = v;
    rw.script[0] = nd;
    expect_call(&rw, flags, v, kp(C0 + 4), width);
    for (i = 0; i < nd; i++) {
        txt[i] = (char)(0x30 + i);
    }
    txt[nd] = 0;
    e_record(&rw, C0, txt);
    row_run(&rw, name);
}

static void text_row(const char *name, const char *fmt, const char *want) {
    row_init(&rw, fmt, C0);
    e_record(&rw, C0, want);
    row_run(&rw, name);
}

/* nothing happens: the gate row `name` (the setup is done by `setup`) */
static void gate_row(const char *name, u32 flags, u32 block, u32 d7d4, u32 d7dc, u32 cur) {
    row_init(&rw, "ab", C0);
    su32(&rw, A_FLAGS, flags);
    su32(&rw, A_BLOCK, block);
    su8(&rw, A_87D4, d7d4);
    su8(&rw, A_87DC, d7dc);
    su32(&rw, A_CUR, kp(cur));
    row_run(&rw, name);
}

static void literal_rows(void) {
    /* the gates: nothing written when off; written when on */
    gate_row("gate flags 0x400000", 0x400000, 0, 0, 0, C0);
    gate_row("gate block", 0x10, 1, 0, 0, C0);
    gate_row("gate 87D4 != 87DC", 0x10, 0, 2, 3, C0);
    gate_row("gate 87D4 = -1, 87DC = 1", 0x10, 0, 0xFF, 1, C0);
    gate_row("gate cursor at the end", 0x10, 0, 0, 0, BEND);
    gate_row("gate cursor above the end", 0x10, 0, 0, 0, BEND + 0x40);
    row_init(&rw, "", C0);
    su32(&rw, A_FLAGS, 0xFFBFFFFFu); /* every flag bit but 0x400000: on */
    e_record(&rw, C0, "");
    row_run(&rw, "gate flags all but 0x400000");
    row_init(&rw, "", C0);
    su32(&rw, A_BLOCK, 0);
    su8(&rw, A_87D4, 0xFF);
    su8(&rw, A_87DC, 0xFF);
    e_record(&rw, C0, "");
    row_run(&rw, "gate 87D4 = 87DC = -1 on");
    row_init(&rw, "", C0);
    su8(&rw, A_87D4, 0);
    su8(&rw, A_87DC, 7);
    e_record(&rw, C0, "");
    row_run(&rw, "gate 87D4 = 0, 87DC = 7 on");
    text_row("empty format", "", "");
    text_row("trailing percent", "a%", "a");
    text_row("trailing percent flag", "%+", "");
    text_row("trailing percent width", "%1", "");
    text_row("trailing percent length", "%l", "");
    text_row("trailing dollar", "a$", "a");
    text_row("literals", "AB c", "AB c");
    text_row("percent", "a%%b", "a%b");
    text_row("dollar forms", "$$$A$z$[", "$\x7Fz\x99");
    text_row("dollar forms 2", "$\\$]", "\x9A]");
    text_row("unknown conversion", "%q", "q");
    text_row("unknown flag position", "%zz", "zz");
    text_row("colon is not a digit", "%:", ":"); /* ':' is 0x3A, one past '9' */
    text_row("slash is not a digit", "%/", "/"); /* '/' is 0x2F, one below '0' */
    text_row("colon after a flag", "%+:", ":");
    num_row("d", "%d", 5, 0x08000009, -1, 1);
    num_row("-d (no width clears the flag)", "%-d", 4, 0x08000009, -1, 1);
    num_row("-5d negative", "%-5d", -3, 0x880002D9, 5, 2);
    num_row("+ld", "%+ld", 7, 0x180002B9, -1, 3);
    num_row("space i", "% i", 9, 0x08000209, -1, 1);
    num_row("05x", "%05x", 0x1234, 0x4000000F, 5, 4);
    num_row("X", "%X", 0x1234, 0x0000000F, -1, 2);
    num_row("lu", "%lu", 12, 0x10000009, -1, 1);
    num_row("o", "%o", 8, 0x00000007, -1, 1);
    num_row("b", "%b", 6, 0x00000001, -1, 1);
    num_row("12d two digits", "%12d", 1, 0x08000009, 12, 1);
    num_row("d with no digits produced", "%d", 5, 0x08000009, -1, 0);
    /* two directives */
    row_init(&rw, "%+d%d", C0);
    rw.V[0] = 1;
    rw.V[1] = 2;
    rw.script[0] = 1;
    rw.script[1] = 1;
    expect_call(&rw, 0x080002B9, 1, kp(C0 + 4), -1);
    expect_call(&rw, 0x08000009, 2, kp(C0 + 5), -1);
    e_record(&rw, C0, "00");
    row_run(&rw, "two directives");
    row_init(&rw, "%+c%d", C0);
    rw.V[0] = 0x41;
    rw.V[1] = 5;
    rw.script[0] = 1;
    expect_call(&rw, 0x08000009, 5, kp(C0 + 5), -1);
    e_record(&rw, C0, "A0");
    row_run(&rw, "flags reset after c");
    /* the star width */
    row_init(&rw, "%*d", C0);
    rw.V[0] = 9;
    rw.V[1] = 100;
    rw.script[0] = 1;
    expect_call(&rw, 0x08000009, 100, kp(C0 + 4), 9);
    e_record(&rw, C0, "0");
    row_run(&rw, "star width");
    row_init(&rw, "%c%c", C0);
    rw.V[0] = 0x141;
    rw.V[1] = 0x42;
    e_record(&rw, C0, "AB");
    row_run(&rw, "c c");
    /* %s */
    row_init(&rw, "%s", C0);
    su8(&rw, STR, 'h');
    su8(&rw, STR + 1, 'i');
    su8(&rw, STR + 2, 0);
    rw.V[0] = (s32)kp(STR);
    e_record(&rw, C0, "hi");
    row_run(&rw, "s");
    row_init(&rw, "%6s", C0);
    su8(&rw, STR, 'h');
    su8(&rw, STR + 1, 'i');
    su8(&rw, STR + 2, 0);
    rw.V[0] = (s32)kp(STR);
    e_record(&rw, C0, "hi    ");
    row_run(&rw, "6s pads");
    row_init(&rw, "%3s", C0);
    su8(&rw, STR, 'a');
    su8(&rw, STR + 1, 'b');
    su8(&rw, STR + 2, 'c');
    su8(&rw, STR + 3, 'd');
    su8(&rw, STR + 4, 'e');
    su8(&rw, STR + 5, 0);
    rw.V[0] = (s32)kp(STR);
    e_record(&rw, C0, "abc");
    e8(&rw, STR + 5, 0);
    row_run(&rw, "3s cut");
    row_init(&rw, "%s", C0);
    su8(&rw, STR, 0);
    rw.V[0] = (s32)kp(STR);
    e_record(&rw, C0, "");
    row_run(&rw, "s empty");
    row_init(&rw, "%-4sX", C0);
    su8(&rw, STR, 'z');
    su8(&rw, STR + 1, 0);
    rw.V[0] = (s32)kp(STR);
    e_record(&rw, C0, "z   X");
    row_run(&rw, "-4s pads");
    /* the header: another arg0 */
    row_init(&rw, "", C0);
    rw.arg0 = 0xFFFFFFFFu;
    e_record(&rw, C0, "");
    e8(&rw, C0, 1);
    e8(&rw, C0 + 1, 0xFF);
    e8(&rw, C0 + 2, 0xFF);
    e8(&rw, C0 + 3, 7);
    row_run(&rw, "header all ones");
    row_init(&rw, "", C0);
    rw.arg0 = 0x00010000u;
    e_record(&rw, C0, "");
    e8(&rw, C0, 0);
    e8(&rw, C0 + 1, 0);
    e8(&rw, C0 + 2, 0x80);
    e8(&rw, C0 + 3, 0);
    row_run(&rw, "header bit 16");
    /* aliases: the cursor over its own variable */
    row_init(&rw, "", A_CUR);
    rw.arg0 = A0;
    rw.want = rw.pre;
    e8(&rw, 0x98901, 0xC3);
    e8(&rw, 0x98902, 0x52);
    e8(&rw, 0x98903, 0x01);
    e8(&rw, 0x98904, 0x00);
    e32(&rw, A_CUR, kp(0x98905));
    row_run(&rw, "cursor over itself");
    /* the format over the header: arg0 = 0 makes the byte under the format 0 */
    row_init(&rw, "", C0);
    rw.arg0 = 0;
    rw.fo = C0 + 1;
    su8(&rw, C0 + 1, 'A');
    su8(&rw, C0 + 2, 'B');
    su8(&rw, C0 + 3, 0);
    e8(&rw, C0, 0);
    e8(&rw, C0 + 1, 0);
    e8(&rw, C0 + 2, 0);
    e8(&rw, C0 + 3, 0);
    e8(&rw, C0 + 4, 0);
    e32(&rw, A_CUR, kp(C0 + 5));
    row_run(&rw, "format under the header");
    /* the callee's bytes over the cursor variable: the reload */
    row_init(&rw, "%d", A_CUR - 4);
    rw.V[0] = 3;
    rw.script[0] = 1;
    expect_call(&rw, 0x08000009, 3, kp(A_CUR), -1);
    e8(&rw, A_CUR - 4, 1);
    e8(&rw, A_CUR - 3, 0xC3);
    e8(&rw, A_CUR - 2, 0x52);
    e8(&rw, A_CUR - 1, 1);
    e32(&rw, A_CUR, kp(A_CUR - 0xC + 2));
    e8(&rw, A_CUR - 0xC + 1, 0);
    row_run(&rw, "callee over the cursor");
    num_row("+d negative", "%+d", -5, 0x080002D9, -1, 1);
    /* the cursor variable as the target of a conversion: after the header the cursor is kp(A_CUR) */
    row_init(&rw, "%c", A_CUR - 4);
    rw.V[0] = 0x77;
    e8(&rw, A_CUR - 4, 1);
    e8(&rw, A_CUR - 3, 0xC3);
    e8(&rw, A_CUR - 2, 0x52);
    e8(&rw, A_CUR - 1, 1);
    e8(&rw, 0x98977, 0);
    e32(&rw, A_CUR, kp(0x98978));
    row_run(&rw, "c over the cursor variable");
    row_init(&rw, "%s", A_CUR - 4);
    su8(&rw, 0x98940, 'Q');
    su8(&rw, 0x98941, 0);
    rw.V[0] = (s32)kp(A_CUR);
    e8(&rw, A_CUR - 4, 1);
    e8(&rw, A_CUR - 3, 0xC3);
    e8(&rw, A_CUR - 2, 0x52);
    e8(&rw, A_CUR - 1, 1);
    e32(&rw, A_CUR, kp(0x98942));
    row_run(&rw, "s over the cursor variable");
    /* the buffer's last bytes: a record past the bound */
    row_init(&rw, "xyz", BEND - 1);
    e_record(&rw, BEND - 1, "xyz");
    row_run(&rw, "past the bound");
}

/* ---- the sweep ---- */

/* a random format string of our own grammar at FS + fpos (NUL-terminated, at most 0x80 bytes) */
static void gen_format(SfImg *m, u32 at, u32 maxlen) {
    u32 n = 0, k, tokens = 1 + sf_rng() % 6u, x;
    static const char LIT[] = "abcXYZ 0123.-+*lqz#:/";
    static const char CONV[] = "bcdioqsuxXz5%";

    while (tokens-- > 0 && n + 24 < maxlen) {
        x = sf_rng() % 100u;
        if (x < 30) {
            sf_st8(m, at + n++, (u8)LIT[sf_rng() % (sizeof(LIT) - 1)]);
        } else if (x < 40) {
            sf_st8(m, at + n++, '$');
            x = sf_rng() % 5u;
            sf_st8(m, at + n++, x == 0 ? '$' : x == 1 ? (u8)(0x41 + sf_rng() % 0x1Cu) : x == 2 ? (u8)(0x41 + 0x1C + sf_rng() % 4u) : x == 3 ? (u8)(sf_rng() % 0x41u) : (u8)(0x61 + sf_rng() % 8u));
        } else if (x < 44) {
            sf_st8(m, at + n++, '%');
            sf_st8(m, at + n++, '%');
        } else {
            sf_st8(m, at + n++, '%');
            x = sf_rng() % 8u;
            if (x < 3) {
                sf_st8(m, at + n++, "-+ 0"[sf_rng() % 4u]);
            }
            x = sf_rng() % 8u;
            if (x < 3) {
                u32 digits = 1 + sf_rng() % 3u;

                for (k = 0; k < digits; k++) {
                    sf_st8(m, at + n++, (u8)('0' + sf_rng() % 10u));
                }
            } else if (x == 3) {
                sf_st8(m, at + n++, '*');
            }
            if ((sf_rng() & 3u) == 0) {
                sf_st8(m, at + n++, 'l');
            }
            sf_st8(m, at + n++, (u8)CONV[sf_rng() % (sizeof(CONV) - 1)]);
        }
    }
    sf_st8(m, at + n, 0);
}

/* a %s source: a short text, NUL-terminated, in the STR window */
static u32 gen_source(SfImg *m) {
    u32 at = STR + (sf_rng() % 0x40u) * 8u, n = sf_rng() % 7u, k;

    for (k = 0; k < n; k++) {
        sf_st8(m, at + k, (u8)('a' + sf_rng() % 26u));
    }
    sf_st8(m, at + n, 0);
    return at;
}

static void gen_case(Case *c, u32 fam) {
    SfImg *pre = &c->pre;
    u32 i, x, cur, fo = FS;

    sf_reset(pre);
    add_windows(pre);
    sf_random(pre);
    sf_st32(pre, A_FLAGS, (sf_rng() % 16u == 0) ? 0x400000u : (sf_rng() & ~0x400000u));
    sf_st32(pre, A_BLOCK, (sf_rng() % 16u == 0) ? 1u : 0u);
    x = sf_rng() % 16u;
    sf_st8(pre, A_87D4, x == 0 ? 3u : x == 1 ? 0xFFu : 0u);
    sf_st8(pre, A_87DC, x == 0 ? 4u : x == 1 ? 0xFFu : 0u);
    gen_format(pre, FS, 0x80);
    c->arg0 = sf_rng();
    cur = BUF + (sf_rng() % 0x180u) * 4u + (sf_rng() & 3u);
    for (i = 0; i < MAXARG; i++) {
        x = sf_rng() % 8u;
        c->V[i] = x < 3 ? (s32)(sf_rng() % 40u) - 10 : x < 5 ? (s32)sf_rng() : x == 5 ? (s32)kp(gen_source(pre)) : (s32)(sf_rng() % 12u);
    }
    for (i = 0; i < NCALL; i++) {
        x = sf_rng() % 4u;
        c->script[i] = x == 0 ? 0 : (s32)(sf_rng() % 9u);
    }
    switch (fam) {
    case 1: /* the format over the buffer: ahead of, at or behind the cursor */
        gen_format(pre, FS, 0x80);
        fo = (cur < BUF + 8u ? BUF + 8u : cur) + (sf_rng() % 24u) - 8u;
        {
            u32 k;
            u8 tmp[0x80];

            for (k = 0; k < 0x80; k++) {
                tmp[k] = sf_ld8(pre, FS + k);
            }
            for (k = 0; k < 0x80; k++) {
                sf_st8(pre, fo + k, tmp[k]);
            }
        }
        break;
    case 2: /* the cursor over its own variable */
        cur = A_CUR - 6u + sf_rng() % 12u;
        break;
    case 3: /* the cursor over the globals' window */
        cur = GLOB + sf_rng() % GLOB_LEN;
        break;
    case 4: /* the %s source over the buffer around the cursor */
        for (i = 0; i < MAXARG; i++) {
            if ((sf_rng() & 1u) != 0) {
                x = sf_rng() % 4u;
                c->V[i] = (s32)kp(x == 0 ? cur + (sf_rng() % 16u) : x == 1 ? cur - (sf_rng() % 16u) : x == 2 ? A_CUR - (sf_rng() % 8u) : cur + 4u + (sf_rng() % 8u));
            }
        }
        break;
    case 5: /* the cursor at the end of the buffer */
        cur = BEND - 3u + sf_rng() % 7u;
        break;
    default:
        break;
    }
    c->fo = fo;
    sf_st32(pre, A_CUR, kp(cur));
}

static u32 sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        Case c;
        SfImg f;
        u32 x = sf_rng() % 100u, fam, oob0, d;

        fam = x < 40 ? 0u : x < 55 ? 1u : x < 67 ? 2u : x < 77 ? 3u : x < 90 ? 4u : 5u;
        gen_case(&c, fam);
        f = c.pre;
        load_script(c.script);
        sf_quiet = 1;
        sf_oob = 0;
        g_cov = fl == 0;
        model(&f, c.arg0, kp(c.fo), c.V, 0);
        g_cov = 0;
        sf_quiet = 0;
        oob0 = sf_oob;
        if (fl == 0) {
            c_try[fam]++;
        }
        if (oob0 != 0) {
            continue;
        }
        if (fl == 0) {
            c_valid[fam]++;
        }
        if (fl == 0) {
            if (mismatch(&c, 0, &d)) {
                report("sweep", d);
                bad++;
            }
        } else if (mismatch(&c, fl, NULL)) {
            bad++;
        }
    }
    return bad;
}

void functest_Debug_text_append(void) {
    u32 fl, bad;

    {
        static Case C0c;

        base_image(&C0c.pre);
        sf_to_ram(&C0c.pre);
        sf_snapshot();
    }
    literal_rows();
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "Debug_text_append: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(6000, 0) == 0);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        sf_quiet = 1;
        bad = sweep(500, (int)fl);
        if (bad == 0) {
            bad = sweep(4000, (int)fl);
        }
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Debug_text_append: flaw %u not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    {
        u32 k, hit[40], nh = 0;

        hit[nh++] = c_hdr;
        hit[nh++] = c_lit;
        hit[nh++] = c_pct;
        hit[nh++] = c_wnum;
        hit[nh++] = c_wstar;
        hit[nh++] = c_wnone;
        hit[nh++] = c_l;
        hit[nh++] = c_s_pad;
        hit[nh++] = c_s_nul;
        hit[nh++] = c_dflt;
        for (k = 0; k < 4; k++) {
            hit[nh++] = c_gate[k];
        }
        for (k = 0; k < 3; k++) {
            hit[nh++] = c_dollar[k];
        }
        for (k = 0; k < 5; k++) {
            hit[nh++] = c_flag[k];
        }
        for (k = 0; k < 7; k++) {
            hit[nh++] = c_conv[k];
        }
        for (k = 0; k < nh; k++) {
            if (hit[k] == 0) {
                fprintf(stderr, "Debug_text_append: sweep coverage counter %u is 0\n", k);
            }
            FT_CHECK(hit[k] != 0);
        }
        for (k = 0; k < 6; k++) {
            FT_CHECK(c_valid[k] > 100);
        }
    }
    fprintf(stderr, "Debug_text_append: %u rows; sweep valid/tried: %u/%u %u/%u %u/%u %u/%u %u/%u %u/%u\n", nrows, c_valid[0], c_try[0], c_valid[1], c_try[1], c_valid[2], c_try[2],
            c_valid[3], c_try[3], c_valid[4], c_try[4], c_valid[5], c_try[5]);
}
