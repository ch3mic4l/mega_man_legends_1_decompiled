/* The `--wrap` entry points of pc_functest and their hooks (wraps.h). */
#include "wraps.h"

FtMoveProbe *ft_hook_func_80049C54;
FtObjProbe *ft_hook_func_80030628;
FtSteer *ft_hook_func_80033F04;
FtFx47228 *ft_hook_func_80047228;

s32 __real_func_80049C54(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask);
s32 __real_func_80030628(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s16 c);
SVECTOR *__real_func_80033F04(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);
void __real_func_80047228(void *rec, void *pos, s32 arg);

s32 __wrap_func_80049C54(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask) {
    return ft_hook_func_80049C54 != NULL ? ft_hook_func_80049C54(dst, src, tab, mask) : __real_func_80049C54(dst, src, tab, mask);
}

s32 __wrap_func_80030628(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s16 c) {
    return ft_hook_func_80030628 != NULL ? ft_hook_func_80030628(obj, pl, a, b, c) : __real_func_80030628(obj, pl, a, b, c);
}

/* func_80033F04 lives in its callers' translation unit (a FUNCTEST_DOUBLES entry: the functest-only copy of game_800320B8.c has the symbol weakened and the production
 * function kept as __real_func_80033F04), so this strong definition is what every caller reaches: the hook when a test sets one, else the production function */
SVECTOR *func_80033F04(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b) {
    if (ft_hook_func_80033F04 != NULL) {
        ft_hook_func_80033F04(out, dir, cur, a, b);
        return out;
    }
    return __real_func_80033F04(out, dir, cur, a, b);
}

void __wrap_func_80047228(void *rec, void *pos, s32 arg) {
    if (ft_hook_func_80047228 != NULL) {
        ft_hook_func_80047228(rec, pos, arg);
    } else {
        __real_func_80047228(rec, pos, arg);
    }
}
