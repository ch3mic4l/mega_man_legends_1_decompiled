#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "mojislot.h"
#include "debugtext.h"
#include "playerpos.h"
#include "scene.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgqueue.h"
#include "actorhit.h"
#include "stgmove.h"
#include "startscr.h"
#include "islandmap.h"
#include "cdqueue.h"
#include "dbgmenu.h"
#include "cornerrec.h"


#ifdef NON_MATCHING
/* FUNCTIONAL (the original was built with -G0: its scalar externs are $gp-relative at the main unit's -G32): the four cursor-menu steps of the debug menu,
 * equiv: src/pc/functest/Dbg_menu_step.c */
extern u32 D_8008DCD4[][4]; /* extent: two rows; flags of row i at [i][0] (bit 0x40000: selected); [] keeps lui addressing */
extern u8 D_8008DCD8[][16]; /* extent: two rows; format string of row i; [i][0] is the cursor mark */
extern s8 D_800987D4[];
extern s8 D_800B5321[];
extern s8 D_800B5323;

s32 func_80063058(DbgMenuRec *rec) {
    s32 i;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[0];

    switch (rec->sub[0].state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DCD4[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = pl->f171;
        D_8008DCD4[sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DCD8[i][0] = 0x20;
        }
        if (rec->hold == 0) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DCD4[sub->prev][0] &= 0xFFFBFFFF;
                D_8008DCD4[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DCD8[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DCD4[i][0], D_8008DCD8[i]);
        }
        return 0;
    case 3:
        if (rec->sub[0].prev != D_800B5321[0]) {
            D_800B5321[0] = D_800B5323 = rec->sub[0].prev;
            func_8001F5E4();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}
extern u32 D_8008DCF4[][4]; /* extent: two rows, as D_8008DCD4 */
extern u8 D_8008DCF8[][16]; /* extent: two rows, as D_8008DCD8 */
extern s8 D_800B531A[];

s32 func_80063334(DbgMenuRec *rec) {
    s32 i;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[1];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DCF4[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = (s8)pl->f16A;
        D_8008DCF4[sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DCF8[i][0] = 0x20;
        }
        if (rec->hold == 2) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DCF4[sub->prev][0] &= 0xFFFBFFFF;
                D_8008DCF4[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DCF8[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DCF4[i][0], D_8008DCF8[i]);
        }
        return 0;
    case 3:
        if (sub->prev != D_800B531A[0]) {
            D_800B531A[0] = sub->prev;
            func_8001F5E4();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}


extern u32 D_8008DD14[][4]; /* extent: two rows, as D_8008DCD4 */
extern u8 D_8008DD18[][16]; /* extent: two rows, as D_8008DCD8 */
extern u8 D_800C1B64[]; /* inside Game_work: one byte, read signed (lb) */

s32 func_80063604(DbgMenuRec *rec) {
    s32 i;
    DbgMenuSub *sub = &rec->sub[2];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DD14[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = (s8)D_800C1B64[0];
        D_8008DD14[(u16)sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DD18[i][0] = 0x20;
        }
        if (rec->hold == 3) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DD14[(u16)sub->prev][0] &= 0xFFFBFFFF;
                D_8008DD14[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DD18[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DD14[i][0], D_8008DD18[i]);
        }
        return 0;
    case 3:
        if ((u16)sub->prev != (s8)D_800C1B64[0]) {
            func_800425FC((CornerRec *)D_800B51B0, (u16)sub->prev);
            D_800C1B64[0] = (u16)sub->prev;
        }
        return 0;
    default:
        return 0;
    }
}


extern u32 D_8008DD34[][4];
extern u8 D_8008DD38[][16];
extern u8 D_800B531B[]; /* read signed (lb) */

s32 func_800638D8(DbgMenuRec *rec) {
    s32 i;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[3];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DD34[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = (s8)pl->f16B;
        D_8008DD34[sub->prev][0] |= 0x40000;
    case 2:
        if (rec->sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = rec->sel;
        }
        sub->state = 1;
    case 1:
        for (i = 1; i >= 0; i--) {
            D_8008DD38[i][0] = 0x20;
        }
        if (rec->hold == 4) {
            switch (rec->buttons) {
            case 0x10:
                sub->cur--;
                if ((s8)sub->cur < 0) {
                    sub->cur = 1;
                }
                break;
            case 0x40:
                sub->cur++;
                if ((s8)sub->cur >= 2) {
                    sub->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DD34[sub->prev][0] &= 0xFFFBFFFF;
                D_8008DD34[(s8)sub->cur][0] |= 0x40000;
                sub->prev = (s8)sub->cur;
                break;
            }
            rec->sel = sub->cur;
            D_8008DD38[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4[0] = 0;
            func_8001FE38(D_8008DD34[i][0], D_8008DD38[i]);
        }
        return 0;
    case 3:
        if (sub->prev != (s8)D_800B531B[0]) {
            D_800B531B[0] = sub->prev;
            func_8001F5E4();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80063058", func_80063058);
INCLUDE_ASM("asm/us/main/nonmatchings/game_80063058", func_80063334);
INCLUDE_ASM("asm/us/main/nonmatchings/game_80063058", func_80063604);
INCLUDE_ASM("asm/us/main/nonmatchings/game_80063058", func_800638D8);
#endif
