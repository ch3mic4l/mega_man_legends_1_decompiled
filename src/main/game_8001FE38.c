#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"

/* -G0 preserves absolute accesses to the cursor and debug switches (D1, docs/compiler.md). */

/* Appends a positioned text entry for Debug_draw_text while the debug gates allow it
 * and the cursor is inside the buffer. Writes x, y and palette from the packed header,
 * then the formatted bytes and a zero terminator. Uses Debug_text_format_number for numbers
 * and maps the dollar escapes to debug glyphs. */
extern s32 D_80098A58[];
extern s32 Frame_skip_scene_draw[];
extern s8 Debug_text_page, Debug_text_page_shown;
extern u32 Debug_text_queue_end;
extern s8 Debug_text_buffer_end[]; /* the end of the buffer: an incomplete array, only its address is used */
s32 Debug_text_format_number(u32 flags, u32 value, u32 buf, s32 width);

/* append a byte at the cursor (the cursor is stored before the byte) */
#define DBG_PUT(v) (*PS1_P(u8, Debug_text_queue_end++) = (v))

/* FAKEMATCH(ps1-varargs, edited body): PS1-only variadic start from the format argument's home slot (user 2026-11-19). */
void Debug_text_append(u32 header, const u8 *format, ...) {
    VaList ap;
    u32 flags, number_flags;
    s32 width, value;
    const u8 *width_cursor, *digit;
    u8 *string;

    if ((D_80098A58[0] & 0x400000) != 0 || Frame_skip_scene_draw[0] != 0) {
        return;
    }
    if (Debug_text_page != 0 && Debug_text_page != Debug_text_page_shown) {
        return;
    }
    if (Debug_text_queue_end >= PS1_A(Debug_text_buffer_end)) {
        return;
    }
    DBG_PUT((header & 0x100) >> 8);
    DBG_PUT(header);
    DBG_PUT(header >> 9);
    DBG_PUT((header >> 17) & 7);
    flags = 0;
#ifdef VERSION_PC
    VA_START(ap, format);
#else
    ap = (char *)&format + 4; /* PS1-layout: the argument word after format's home slot */
#endif
    while (*format != 0) {
        if (*format == '%') {
            format++;
            switch (*format++) {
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
                format--;
                break;
            }
            /* the width: digits, or * (the next argument), or none (-1, and the left-justify bit cleared) */
            if (*format >= '0' && *format <= '9') {
                width_cursor = format;
                width = 0;
                do {
                    width *= 10;
                    digit = width_cursor;
                    format = digit + 1; /* PS1-layout: the next byte of the format string */
                    width += *digit - '0';
                    width_cursor = format;
                } while ((u32)(digit[1] - '0') < 10); /* PS1-layout: the next format character */
            } else {
                width = -1;
                if (*format == '*') {
                    width = VA_S32(ap);
                    format++;
                } else {
                    flags &= 0x7FFFFFFF;
                }
            }
            if (*format++ == 'l') {
                flags |= 0x10000000;
            } else {
                format--;
            }
            /* a number: its argument (one word for either length) and the conversion flags, then Debug_text_format_number writes it at the cursor */
            switch (*format++) {
            case 'X':
            case 'x':
                flags &= 0xF7FFF00F;
                value = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                number_flags = flags | 0xF;
                goto number;
            case 'd':
            case 'i':
                flags |= 0x08000000;
                value = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                if (value < 0) {
                    flags &= 0xFFFFF00F;
                    flags |= 0x2D0;
                }
            decimal:
                number_flags = flags | 9;
                goto number;
            case 'u':
                value = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                goto decimal;
            case 'o':
                flags &= 0xF7FFF00F;
                value = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                number_flags = flags | 7;
                goto number;
            case 'b':
                flags &= 0xF7FFF00F;
                value = (flags & 0x10000000) ? VA_LONG(ap) : VA_S32(ap);
                number_flags = flags | 1;
            number:
                Debug_text_queue_end += Debug_text_format_number(number_flags, value, Debug_text_queue_end, width);
                break;
            case 'c':
                DBG_PUT(VA_U8(ap));
                break;
            case 's':
                /* at most `width` bytes (all of them with -1), then spaces up to the width */
                string = PS1_P(u8, VA_S32(ap));
                while ((DBG_PUT(*string++)) != 0) {
                    if (width-- == 0) {
                        break;
                    }
                }
                Debug_text_queue_end--;
                while (width-- > 0) {
                    DBG_PUT(' ');
                }
                break;
            default:
                format--;
                break;
            }
            flags = 0;
        } else {
            if (*format == '$') {
                if (format[1] == '$') { /* PS1-layout: format[1], the next character of the string */
                    format++;
                    DBG_PUT('$');
                } else if (format[1] >= 'A' && format[1] <= '\\') { /* PS1-layout: format[1], the next character of the string */
                    format++;
                    DBG_PUT(*format + 0x3E);
                }
            } else {
                DBG_PUT(*format);
            }
            format++;
        }
    }
    DBG_PUT(0);
    VA_END(ap);
}
