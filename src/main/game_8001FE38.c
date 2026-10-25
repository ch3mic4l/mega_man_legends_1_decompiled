#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"

/* func_8001FE38 alone (0x8001FE38..0x8002037C), cut out of game_8001F23C.c: -G0, D1 amendment 2026-10-25 (twelfth, user), docs/compiler.md. It reaches the
 * cursor D_8009893C and the debug switches D_800987D4/D_800987DC by lui/%lo per access, which only -G0 produces for these scalars of the gp window. */

#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/func_8001FE38.c. Structured from the asm (m7-lane6big5: 1,180 of 1,348 bytes, docs/hard-m7-lane6.md);
 * m7-lane6big9 took it from 243 differing lines, score 9,310 to 172 lines, score 6,155, 1,180 B (tools/diff.py --nonmatching on a built tree; at -G0, symbols
 * compared by name: 209 lines, 5,798 -> 104 lines, 2,610, 1,308 B): each append a post-increment of the cursor (the asm's register changes from one append to the next), the string and %c arguments read as bytes
 * through a pointer that is not const (the asm loads the character after the cursor store), a number's argument read inside the call, the `$` test first,
 * flags cleared before the argument walk starts, the range tests as two compares. m7-lane6big11, in the -G0 block (D1 amendment 2026-10-25): 132 lines,
 * score 2,750, 1,308 B -> 88 lines, 835, 1,340 B: a number's argument read as a `long` after %l (VA_LONG; the test of the 0x10000000 bit is what keeps that
 * constant in s1, and it folds away since both reads are the same word), the argument and the conversion flags in locals before one shared call (`number`),
 * %u joining %d's tail (`decimal`), the width loop on a pointer of its own, multiply then add; then (the farm permuter's lead) -> 73 lines, 475, 1,344 B:
 * the digit read through a pointer to it (`digit`, the pointer before the step). Left: one register copy in the width loop (4 bytes) and the offsets after it.
 * The debug-text formatter: unless the debug text is switched off (D_80098A58 bit 0x400000, D_80098824,
 * or D_800987D4 set and different from D_800987DC) and the buffer is not full (the cursor D_8009893C below D_800BEF88), it appends to the buffer a record of
 * four header bytes taken from arg0 (bit 8, the low byte, bits 9..16, bits 17..19), then fmt formatted, then a 0 byte. In the format: `%` [flag - + space 0]
 * [width digits or *] [l] then b c d i o s u x X (numbers through func_800207F8, which writes at the cursor and returns the length), `%%`, `$$` (a `$`) and `$A`..`$\`
 * (the character +0x3E, so 0x7F..0x9A); any other `$` is dropped. */
extern s32 D_80098A58[];
extern s32 D_80098824[];
extern s8 D_800987D4, D_800987DC;
extern u32 D_8009893C;
extern s8 D_800BEF88[]; /* the end of the buffer: an incomplete array, only its address is used */
s32 func_800207F8(u32 flags, u32 value, u32 buf, s32 width);

/* append a byte at the cursor (the cursor is stored before the byte) */
#define DBG_PUT(v) (*PS1_P(u8, D_8009893C++) = (v))

void func_8001FE38(u32 arg0, const u8 *fmt, ...) {
    VaList ap;
    u32 flags, nflags;
    s32 width, n;
    const u8 *p, *digit;
    u8 *s;

    if ((D_80098A58[0] & 0x400000) != 0 || D_80098824[0] != 0) {
        return;
    }
    if (D_800987D4 != 0 && D_800987D4 != D_800987DC) {
        return;
    }
    if (D_8009893C >= PS1_A(D_800BEF88)) {
        return;
    }
    DBG_PUT((arg0 & 0x100) >> 8);
    DBG_PUT(arg0);
    DBG_PUT(arg0 >> 9);
    DBG_PUT((arg0 >> 17) & 7);
    flags = 0;
    VA_START(ap, fmt);
    while (*fmt != 0) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt++) {
            case '-':
                flags |= 1u << 31; /* left-justify */
                break;
            case '+':
                flags |= 0x2B0;
                break;
            case ' ':
                flags |= 0x200;
                break;
            case '0':
                flags |= 0x40000000;
                break;
            case '%':
                DBG_PUT('%');
                continue;
            default:
                fmt--;
                break;
            }
            /* the width: digits, or * (the next argument), or none (-1, and the left-justify bit cleared) */
            if (*fmt >= '0' && *fmt <= '9') {
                p = fmt;
                width = 0;
                do {
                    width *= 10;
                    digit = p++;
                    width += *digit - '0';
                    fmt = p;
                } while ((u32)(*fmt - '0') < 10);
            } else {
                width = -1;
                if (*fmt == '*') {
                    width = VA_S32(ap);
                    fmt++;
                } else {
                    flags &= 0x7FFFFFFF;
                }
            }
            if (*fmt++ == 'l') {
                flags |= 0x10000000;
            } else {
                fmt--;
            }
            /* a number: its argument (a `long` after %l) and the conversion flags, then func_800207F8 writes it at the cursor */
            switch (*fmt++) {
            case 'X':
            case 'x':
                flags &= 0xF7FFF00F;
                n = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                nflags = flags | 0xF;
                goto number;
            case 'd':
            case 'i':
                flags |= 0x08000000;
                n = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                if (n < 0) {
                    flags &= 0xFFFFF00F;
                    flags |= 0x2D0;
                }
            decimal:
                nflags = flags | 9;
                goto number;
            case 'u':
                n = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                goto decimal;
            case 'o':
                flags &= 0xF7FFF00F;
                n = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                nflags = flags | 7;
                goto number;
            case 'b':
                flags &= 0xF7FFF00F;
                n = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                nflags = flags | 1;
            number:
                D_8009893C += func_800207F8(nflags, n, D_8009893C, width);
                break;
            case 'c':
                DBG_PUT(VA_U8(ap));
                break;
            case 's':
                /* at most `width` bytes (all of them with -1), then spaces up to the width */
                s = PS1_P(u8, VA_S32(ap));
                while ((DBG_PUT(*s++)) != 0) {
                    if (width-- == 0) {
                        break;
                    }
                }
                D_8009893C--;
                while (width-- > 0) {
                    DBG_PUT(' ');
                }
                break;
            default:
                fmt--;
                break;
            }
            flags = 0;
        } else {
            if (*fmt == '$') {
                if (fmt[1] == '$') { /* PS1-layout: fmt[1], the next character of the string */
                    fmt++;
                    DBG_PUT('$');
                } else if (fmt[1] >= 'A' && fmt[1] <= '\\') { /* PS1-layout: fmt[1], the next character of the string */
                    fmt++;
                    DBG_PUT(*fmt + 0x3E);
                }
            } else {
                DBG_PUT(*fmt);
            }
            fmt++;
        }
    }
    DBG_PUT(0);
    VA_END(ap);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001FE38", func_8001FE38);
#endif
