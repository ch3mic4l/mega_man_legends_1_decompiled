/* The `--wrap` entry points of pc_functest and their hooks (wraps.h). */
#include "wraps.h"
#include "stgmove.h"
#include "stgqueue.h"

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

/* the callees of st05's func_801008F4 (and, through func_80106B28, func_8001E4C4 and func_80107DB4): same rule, a NULL hook calls the production function */
FtFlagQuery *ft_hook_func_8001DA58;
FtStore54 *ft_hook_func_80022FD4;
FtCell *ft_hook_func_80048C60;
FtSwap *ft_hook_func_8003AC9C;
FtSpawn *ft_hook_func_8002EA50;
FtEnv *ft_hook_func_800371A0;
FtMode *ft_hook_func_8005DC10;
FtRow *ft_hook_func_8001E4C4;
FtNone *ft_hook_st05__func_80107DB4;

s32 __real_func_8001DA58(s32 n);
void __real_func_80022FD4(u32 *tab);
s32 __real_func_80048C60(s16 *p);
s32 __real_func_8003AC9C(s32 slot, s32 key);
void __real_func_8002EA50(u8 *list, s32 place);
void __real_func_800371A0(u8 *src, u8 *p);
void __real_func_8005DC10(s32 arg);
void __real_func_8001E4C4(void *a, void *b);
void __real_st05__func_80107DB4(void);

s32 __wrap_func_8001DA58(s32 n) {
    return ft_hook_func_8001DA58 != NULL ? ft_hook_func_8001DA58(n) : __real_func_8001DA58(n);
}

void __wrap_func_80022FD4(u32 *tab) {
    if (ft_hook_func_80022FD4 != NULL) {
        ft_hook_func_80022FD4(tab);
    } else {
        __real_func_80022FD4(tab);
    }
}

s32 __wrap_func_80048C60(s16 *p) {
    return ft_hook_func_80048C60 != NULL ? ft_hook_func_80048C60(p) : __real_func_80048C60(p);
}

s32 __wrap_func_8003AC9C(s32 slot, s32 key) {
    return ft_hook_func_8003AC9C != NULL ? ft_hook_func_8003AC9C(slot, key) : __real_func_8003AC9C(slot, key);
}

void __wrap_func_8002EA50(u8 *list, s32 place) {
    if (ft_hook_func_8002EA50 != NULL) {
        ft_hook_func_8002EA50(list, place);
    } else {
        __real_func_8002EA50(list, place);
    }
}

void __wrap_func_800371A0(u8 *src, u8 *p) {
    if (ft_hook_func_800371A0 != NULL) {
        ft_hook_func_800371A0(src, p);
    } else {
        __real_func_800371A0(src, p);
    }
}

void __wrap_func_8005DC10(s32 arg) {
    if (ft_hook_func_8005DC10 != NULL) {
        ft_hook_func_8005DC10(arg);
    } else {
        __real_func_8005DC10(arg);
    }
}

void __wrap_func_8001E4C4(void *a, void *b) {
    if (ft_hook_func_8001E4C4 != NULL) {
        ft_hook_func_8001E4C4(a, b);
    } else {
        __real_func_8001E4C4(a, b);
    }
}

void __wrap_st05__func_80107DB4(void) {
    if (ft_hook_st05__func_80107DB4 != NULL) {
        ft_hook_st05__func_80107DB4();
    } else {
        __real_st05__func_80107DB4();
    }
}

/* the HED lookup: the strong definition over the weakened one of the functest-only copy of game_80037534.c (tools/pc/configure_pc.py, FUNCTEST_DOUBLES); NULL hook = the production body */
FtLookup *ft_hook_func_8003AC24;

s32 func_8003AC24(s32 key) {
    return ft_hook_func_8003AC24 != NULL ? ft_hook_func_8003AC24(key) : ft_real_func_8003AC24(key);
}

/* the callees of st00's func_80102FC0: same rule, a NULL hook calls the production function (func_80031518: the actor allocation inside the real func_80104078) */
FtMove *ft_hook_func_8002FEA4;
FtProbeRec *ft_hook_func_8004B414;
FtProbeRec *ft_hook_func_80048E6C;
FtSound *ft_hook_func_8001A050;
FtAlloc *ft_hook_func_80031518;

void __real_func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
s32 __real_func_8004B414(u8 *rec);
s32 __real_func_80048E6C(u8 *rec);
void __real_func_8001A050(s16 id, StgPos *pos);
u8 *__real_func_80031518(void);

void __wrap_func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c) {
    if (ft_hook_func_8002FEA4 != NULL) {
        ft_hook_func_8002FEA4(rec, a, b, c);
    } else {
        __real_func_8002FEA4(rec, a, b, c);
    }
}

s32 __wrap_func_8004B414(u8 *rec) {
    return ft_hook_func_8004B414 != NULL ? ft_hook_func_8004B414(rec) : __real_func_8004B414(rec);
}

s32 __wrap_func_80048E6C(u8 *rec) {
    return ft_hook_func_80048E6C != NULL ? ft_hook_func_80048E6C(rec) : __real_func_80048E6C(rec);
}

void __wrap_func_8001A050(s16 id, StgPos *pos) {
    if (ft_hook_func_8001A050 != NULL) {
        ft_hook_func_8001A050(id, pos);
    } else {
        __real_func_8001A050(id, pos);
    }
}

/* the wrapper and __real_ entry points have the production type: the compiler checks them against the shared headers (the FtMove / FtSound hooks are their own interface) */
_Static_assert(__builtin_types_compatible_p(__typeof__(__wrap_func_8002FEA4), __typeof__(func_8002FEA4)), "__wrap_func_8002FEA4 vs stgmove.h");
_Static_assert(__builtin_types_compatible_p(__typeof__(__real_func_8002FEA4), __typeof__(func_8002FEA4)), "__real_func_8002FEA4 vs stgmove.h");
_Static_assert(__builtin_types_compatible_p(__typeof__(__wrap_func_8001A050), __typeof__(func_8001A050)), "__wrap_func_8001A050 vs stgqueue.h");
_Static_assert(__builtin_types_compatible_p(__typeof__(__real_func_8001A050), __typeof__(func_8001A050)), "__real_func_8001A050 vs stgqueue.h");

u8 *__wrap_func_80031518(void) {
    return ft_hook_func_80031518 != NULL ? ft_hook_func_80031518() : __real_func_80031518();
}
