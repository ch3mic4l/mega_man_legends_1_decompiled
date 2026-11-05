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


/* The cursor-menu steps of the debug menu; built at -G0 like the original (scalar externs get their own lui, not $gp). */
extern u32 D_8008DCD4[][4]; /* extent: two rows; flags of row i at [i][0] (bit 0x40000: selected); [] keeps lui addressing */
extern u8 D_8008DCD8[][16]; /* extent: two rows; format string of row i; [i][0] is the cursor mark */
extern s8 D_800987D4;
extern s8 D_800B5321;
extern s8 D_800B5323;

/*
 * Cursor step of a two-row menu: sub-record 0 of the menu record (state 0 marks the row held in Player_work f171, 2 takes the
 * cursor from rec->sel, 1 moves it with the pad and prints both rows, 3 writes the checked row back and resyncs the sound).
 * The next three are the same step for sub-records 1..3 (their own tables, hold values 2..4 and synced bytes); the menu itself is not identified.
 */
s32 func_80063058(DbgMenuRec *rec) {
    s32 i;
    s8 sel; /* NEEDED: an s8 (the field's type): s32 gives 33 differing lines, 732 -> 728 B */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[0];

    switch (rec->sub[0].state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DCD4[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = pl->f171;
        D_8008DCD4[sub->prev][0] |= 0x40000; /* NEEDED: sub->prev is reread, not cached: caching changes 17 listing lines */
    case 2:
        sel = rec->sel;
        if (sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = sel;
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
                sub->prev = (s8)sub->cur; /* NEEDED: the (s8) narrowing: without it 15 differing lines, 732 -> 724 B */
                break;
            }
            rec->sel = sub->cur;
            D_8008DCD8[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4 = 0;
            func_8001FE38(D_8008DCD4[i][0], D_8008DCD8[i]);
        }
        return 0;
    case 3:
        if (rec->sub[0].prev != D_800B5321) {
            D_800B5321 = D_800B5323 = rec->sub[0].prev;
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
extern s8 D_800B531A;

/* Steps the second two-row debug-menu cursor and syncs its checked row with Player_work f16A.
 * Handles held pad input, prints both rows, and applies a changed selection through
 * func_8001F5E4/Cd_wait_idle. Returns 0. The option controlled by f16A is unidentified,
 * so the address name stays. */
/* The independent row-colour stores run in ascending order (11-01 ruling), which gives
 * the original hold-immediate scheduling without a parked constant. Shared fixture: Dbg_menu_step. */
s32 func_80063334(DbgMenuRec *menu) {
    s32 row;
    s8 selection; /* the field's type; s32 gives 33 differing lines, 720 -> 716 B */
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    DbgMenuSub *cursor = &menu->sub[1];

    switch (cursor->state) {
    case 0:
        for (row = 0; row < 2; row++) {
            D_8008DCF4[row][0] &= 0xFFFBFFFF;
        }
        cursor->prev = (s8)player->f16A; /* the (s8) narrowing; without it 31 differing lines, 720 -> 708 B */
        D_8008DCF4[cursor->prev][0] |= 0x40000;
    case 2:
        selection = menu->sel;
        if (selection >= 2) {
            cursor->cur = 1;
        } else {
            cursor->cur = selection;
        }
        cursor->state = 1;
    case 1:
        for (row = 0; row < 2; row++) {
            D_8008DCF8[row][0] = 0x20;
        }
        if (menu->hold == 2) {
            switch (menu->buttons) {
            case 0x10:
                cursor->cur--;
                if ((s8)cursor->cur < 0) {
                    cursor->cur = 1;
                }
                break;
            case 0x40:
                cursor->cur++;
                if ((s8)cursor->cur >= 2) {
                    cursor->cur = 0;
                }
                break;
            case 0x2000:
                D_8008DCF4[cursor->prev][0] &= 0xFFFBFFFF;
                D_8008DCF4[(s8)cursor->cur][0] |= 0x40000;
                cursor->prev = (s8)cursor->cur; /* the (s8) narrowing; without it 15 differing lines, 720 -> 712 B */
                break;
            }
            menu->sel = cursor->cur;
            D_8008DCF8[(s8)cursor->cur][0] = 0x3E;
        }
        for (row = 0; row < 2; row++) {
            D_800987D4 = 0;
            func_8001FE38(D_8008DCF4[row][0], D_8008DCF8[row]);
        }
        return 0;
    case 3:
        if (cursor->prev != D_800B531A) {
            D_800B531A = cursor->prev;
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

/* Sub-record 2 of the cursor step above (hold value 3; state 3 reloads the corner record through func_800425FC). */
s32 func_80063604(DbgMenuRec *rec) {
    s32 i;
    s8 sel; /* the field's type; s32 gives 33 differing lines, 724 -> 720 B */
    DbgMenuSub *sub = &rec->sub[2];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DD14[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = D_800C1B64[0];
        D_8008DD14[(u16)sub->prev][0] |= 0x40000;
    case 2:
        sel = rec->sel;
        if (sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = sel;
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
                sub->prev = (s8)sub->cur; /* the (s8) narrowing; without it 15 differing lines, 724 -> 716 B */
                break;
            }
            rec->sel = sub->cur;
            D_8008DD18[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4 = 0;
            func_8001FE38(D_8008DD14[i][0], D_8008DD18[i]);
        }
        return 0;
    case 3:
        if ((u16)sub->prev != D_800C1B64[0]) {
            func_800425FC((CornerRec *)D_800B51B0, (u16)sub->prev);
            D_800C1B64[0] = sub->prev;
        }
        return 0;
    default:
        return 0;
    }
}


extern u32 D_8008DD34[][4];
extern u8 D_8008DD38[][16];
extern u8 D_800B531B; /* read signed (lb) */

/* Sub-record 3 of the cursor step above (hold value 4, checked row synced with Player_work f16B). */
s32 func_800638D8(DbgMenuRec *rec) {
    s32 i;
    s8 sel; /* the field's type; s32 gives 33 differing lines, 720 -> 716 B */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    DbgMenuSub *sub = &rec->sub[3];

    switch (sub->state) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_8008DD34[i][0] &= 0xFFFBFFFF;
        }
        sub->prev = (s8)pl->f16B; /* NEEDED: the (s8) narrowing: without it 31 differing lines, 720 -> 708 B */
        D_8008DD34[sub->prev][0] |= 0x40000;
    case 2:
        sel = rec->sel;
        if (sel >= 2) {
            sub->cur = 1;
        } else {
            sub->cur = sel;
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
                sub->prev = (s8)sub->cur; /* the (s8) narrowing; without it 15 differing lines, 720 -> 712 B */
                break;
            }
            rec->sel = sub->cur;
            D_8008DD38[(s8)sub->cur][0] = 0x3E;
        }
        for (i = 0; i < 2; i++) {
            D_800987D4 = 0;
            func_8001FE38(D_8008DD34[i][0], D_8008DD38[i]);
        }
        return 0;
    case 3:
        if (sub->prev != (s8)D_800B531B) {
            D_800B531B = sub->prev;
            func_8001F5E4();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}
