#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"

/* func_8001FE38 alone (0x8001FE38..0x8002037C), cut out of game_8001F23C.c: -G0, D1 amendment 2026-10-25 (twelfth, user), docs/compiler.md. It reaches the
 * cursor D_8009893C and the debug switches D_800987D4/D_800987DC by lui/%lo per access, which only -G0 produces for these scalars of the gp window. */

#ifdef NON_MATCHING
/* The debug-text formatter appends a header, formatted text and a terminator at D_8009893C unless the debug gates disable it or the buffer is full.
 * It handles width, flags, numbers through func_800207F8, strings and the debug `$` escapes. The cursor is stored before each byte and reloaded after the number call.
 * FUNCTIONAL; asm-model equivalence test: src/pc/functest/func_8001FE38.c. m7-mainbig5: 73 -> 1 differing line, score 5, 1,348/1,348 B.
 * All instructions match; C's final jump table lacks the original four-byte tail padding, so promotion shifts later sections and fails make check. */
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
                    digit = p;
                    fmt = digit + 1; /* PS1-layout: the next byte of the format string */
                    width += *digit - '0';
                    p = fmt;
                } while ((u32)(digit[1] - '0') < 10); /* PS1-layout: the next format character */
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
