/* Hooks for the callees pc_functest links with `--wrap` (tools/pc/configure_pc.py, rule `linkfunctest`): func_80049C54 (the move probe), func_80030628 (C now; it calls SetRotMatrix, SetTransMatrix and RotTrans, which have an HLE since m7-gtemat2, so the double stays only for the recorded calls) and
 * func_80033F04 (FUNCTIONAL since m7-userpath18, its own test; a recording double in func_800364B0.c and func_80036D40.c; a FUNCTEST_DOUBLES entry, wraps.c) and func_80047228 (asm; st00_func_80102600.c). A game call of one of them goes to `__wrap_<name>` (wraps.c): with the hook NULL it calls `__real_<name>`, the
 * production function, so a test that sets no hook sees the callee unchanged; a test that sets one replaces the callee for
 * its own run and puts the hook back to NULL at its end. */
#ifndef FT_WRAPS_H
#define FT_WRAPS_H

#include "common.h"
#include "psyq/libgte.h"

typedef s32 FtMoveProbe(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask);
typedef s32 FtObjProbe(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s32 c);
typedef void FtSteer(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);
typedef void FtFx47228(void *rec, void *pos, s32 arg);

/* st05_func_801008F4_dbl.c's callees of func_801008F4 and of func_80106B28 (recording doubles; the hooks are NULL outside that test) */
typedef s32 FtFlagQuery(s32 n);                  /* func_8001DA58 */
typedef void FtStore54(u32 *tab);                /* func_80022FD4 */
typedef s32 FtCell(s16 *p);                      /* func_80048C60 */
typedef s32 FtSwap(s32 slot, s32 key);           /* func_8003AC9C */
typedef void FtSpawn(u8 *list, s32 place);       /* func_8002EA50 */
typedef void FtEnv(u8 *src, u8 *p);              /* func_800371A0 */
typedef void FtMode(s32 arg);                    /* func_8005DC10 */
typedef void FtRow(void *a, void *b);            /* func_8001E4C4 */
typedef void FtNone(void);                       /* st05__func_80107DB4 */

extern FtFlagQuery *ft_hook_func_8001DA58;
extern FtStore54 *ft_hook_func_80022FD4;
extern FtCell *ft_hook_func_80048C60;
extern FtSwap *ft_hook_func_8003AC9C;
extern FtSpawn *ft_hook_func_8002EA50;
extern FtEnv *ft_hook_func_800371A0;
extern FtMode *ft_hook_func_8005DC10;
extern FtRow *ft_hook_func_8001E4C4;
extern FtNone *ft_hook_st05__func_80107DB4;

/* the callees of st00's func_80102FC0 (st00_func_80102FC0.c): recording doubles, NULL outside that test */
typedef void FtMove(u8 *rec, s32 a, s32 b, s32 c);  /* func_8002FEA4 */
typedef s32 FtProbeRec(u8 *rec);                   /* func_8004B414, func_80048E6C */
typedef void FtSound(s16 id, void *pos);           /* func_8001A050 */
typedef void FtRecFn(void *rec);                   /* st00__func_80104078 */
extern FtMove *ft_hook_func_8002FEA4;
extern FtProbeRec *ft_hook_func_8004B414;
extern FtProbeRec *ft_hook_func_80048E6C;
extern FtSound *ft_hook_func_8001A050;
extern FtRecFn *ft_hook_st00__func_80104078;

/* func_8003AC24 (the HED lookup) is defined in the object of its caller func_8003AC9C: pc_functest links a -fno-inline, weakened copy of that object (FUNCTEST_DOUBLES) and wraps.c defines
 * the strong func_8003AC24, which calls the hook when set and else ft_real_func_8003AC24, the copy's own body under a second name. Not in pc_game. */
typedef s32 FtLookup(s32 key);
extern FtLookup *ft_hook_func_8003AC24;
s32 ft_real_func_8003AC24(s32 key);

extern FtMoveProbe *ft_hook_func_80049C54;
extern FtObjProbe *ft_hook_func_80030628;
extern FtSteer *ft_hook_func_80033F04;
extern FtFx47228 *ft_hook_func_80047228;

#endif
