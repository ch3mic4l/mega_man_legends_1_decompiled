/* The `--wrap` entry points of pc_functest and their hooks (wraps.h). */
#include "wraps.h"

#include <stdint.h>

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

s32 __real_func_8001DA58(u32 n);
void __real_func_80022FD4(u32 *tab);
s32 __real_func_80048C60(s16 *p);
s32 __real_func_8003AC9C(s32 slot, s32 key);
void __real_func_8002EA50(u8 *list, s32 place);
void __real_func_800371A0(u8 *src, u8 *p);
void __real_func_8005DC10(s32 arg);
void __real_func_8001E4C4(void *a, void *b);
void __real_st05__func_80107DB4(void);

s32 __wrap_func_8001DA58(u32 n) {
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

/* the callees of func_80103B10 (st05_func_80103B10.c): one generic hook, a NULL hook calls the production function */
FtGenHook *ft_gen_hook;

#define FTG_ARG(x) ((long long)(intptr_t)(x))
#define FTG_V(K, NAME, PARAMS, CALL, A, B, C)                                \
    void __real_##NAME PARAMS;                                               \
    void __wrap_##NAME PARAMS {                                              \
        if (ft_gen_hook != NULL) {                                           \
            ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C));              \
        } else {                                                             \
            __real_##NAME CALL;                                              \
        }                                                                    \
    }
#define FTG_D(K, NAME, PARAMS, CALL, A, B, C)                                \
    void __real_##NAME PARAMS;                                               \
    void NAME PARAMS {                                                       \
        if (ft_gen_hook != NULL) {                                           \
            ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C));              \
        } else {                                                             \
            __real_##NAME CALL;                                              \
        }                                                                    \
    }
#define FTG_R(K, NAME, PARAMS, CALL, A, B, C)                                \
    s32 __real_##NAME PARAMS;                                                \
    s32 __wrap_##NAME PARAMS {                                               \
        return ft_gen_hook != NULL ? (s32)ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C)) : __real_##NAME CALL; \
    }

FTG_R(FTG_42238, func_80042238, (u8 * p), (p), p, 0, 0)
FTG_V(FTG_42314, func_80042314, (u8 * p), (p), p, 0, 0)
FTG_V(FTG_1F1DC, func_8001F1DC, (void), (), 0, 0, 0)
FTG_V(FTG_E6C0, func_8001E6C0, (s32 a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_A008, func_8001A008, (s16 a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_30150, func_80030150, (s32 *a, s16 *b), (a, b), a, b, 0)
FTG_R(FTG_DE84, func_8001DE84, (void), (), 0, 0, 0)
FTG_V(FTG_63BA8, func_80063BA8, (void), (), 0, 0, 0)
FTG_V(FTG_ENQ2, Cd_enqueue_2, (s32 a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_B314, func_8001B314, (void), (), 0, 0, 0)
FTG_R(FTG_53A08, func_80053A08, (s32 a, u8 b), (a, b), a, b, 0)
FTG_V(FTG_53A30, func_80053A30, (void), (), 0, 0, 0)
FTG_V(FTG_DA8C, func_8001DA8C, (u32 n), (n), n, 0, 0)
FTG_V(FTG_DCD0, func_8001DCD0, (u32 n), (n), n, 0, 0)
FTG_V(FTG_F158, func_8001F158, (void), (), 0, 0, 0)
FTG_V(FTG_5C18, st05__func_80105C18, (s32 a), (a), a, 0, 0)
FTG_V(FTG_6098, st05__func_80106098, (void), (), 0, 0, 0)
/* C functions called from func_80103B10's own translation unit: no --wrap reaches them (tools/pc/configure_pc.py, FUNCTEST_OVL_DOUBLES); the weakened
 * original is `__real_<name>`, this definition replaces the symbol */
FTG_D(FTG_602C, st05__func_8010602C, (s32 a, s32 b), (a, b), a, b, 0)
FTG_D(FTG_6074, st05__func_80106074, (s32 a), (a), a, 0, 0)
FTG_V(FTG_5D08, st05__func_80105D08, (void), (), 0, 0, 0)
FTG_V(FTG_5F2C, st05__func_80105F2C, (s32 a), (a), a, 0, 0)

/* the callees of func_80118DE0 (st05_func_80118DE0.c): the generic hook again, and func_800341BC's own */
FTG_R(FTG_RAND, psyq_rand, (void), (), 0, 0, 0)
FTG_V(FTG_22A8, func_800322A8, (u8 * a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_2304, func_80032304, (u8 * a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_2488, func_80032488, (void *a), (a), a, 0, 0)
FTG_V(FTG_2538, func_80032538, (u8 * a), (a), a, 0, 0)
FTG_V(FTG_346C, func_8003346C, (u8 * a), (a), a, 0, 0)
FTG_R(FTG_B414, func_8004B414, (u8 * a), (a), a, 0, 0)
FTG_R(FTG_8E6C, func_80048E6C, (u8 * a), (a), a, 0, 0)

/* the callees of func_80118FF8 (st05_func_80118FF8.c) */
FTG_V(FTG_6478, func_80036478, (u8 * a, u8 b, u32 c), (a, b, c), a, b, c)
FTG_V(FTG_F9C4, func_8002F9C4, (u8 * a, u8 * b), (a, b), a, b, 0)

FtEffect41BC *ft_hook_func_800341BC;
s32 __real_func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
s32 __wrap_func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    return ft_hook_func_800341BC != NULL ? ft_hook_func_800341BC(a, b, c, d, e, f, g, h, i) : __real_func_800341BC(a, b, c, d, e, f, g, h, i);
}
