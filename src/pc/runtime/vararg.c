#include "vararg.h"

/* The next variadic argument of a FUNCTIONAL game function, one 32-bit word (include/vararg.h). */
s32 pc_va_s32(VaList *ap) {
    return va_arg(*ap, s32);
}
