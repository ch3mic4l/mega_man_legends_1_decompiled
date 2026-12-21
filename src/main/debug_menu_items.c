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
extern u32 Debug_menu_normal_weapon_row_flags[][4]; /* extent: two rows; flags of row i at [i][0] (bit 0x40000: selected); [] keeps lui addressing */
extern u8 Debug_menu_normal_weapon_row_texts[][16]; /* extent: two rows; format string of row i; [i][0] is the cursor mark */
extern s8 Debug_text_page;
extern s8 D_800B5321;
extern s8 D_800B5323;

/* Handles the two normal-weapon rows in Debug_menu_normal_weapon_row_texts from slot 0 of Debug_menu_panel_handlers.
 * Draws and moves the cursor and applies the checked row to the active and saved weapon
 * selections, then syncs the sound requests. Returns 0. */
s32 Dbg_menu_step_normal_weapon(DbgMenuRec *rec) {
    s32 row;
    s8 selection; /* NEEDED: an s8 (the field's type): s32 gives 33 differing lines, 732 -> 728 B */
    PL_WORK *player = PS1_P(PL_WORK, PS1_A(Player_work));
    DbgMenuSub *cursor = &rec->sub[0];

    switch (rec->sub[0].state) {
    case 0:
        for (row = 0; row < 2; row++) {
            Debug_menu_normal_weapon_row_flags[row][0] &= 0xFFFBFFFF;
        }
        cursor->prev = player->f171;
        Debug_menu_normal_weapon_row_flags[cursor->prev][0] |= 0x40000; /* NEEDED: cursor->prev is reread, not cached: caching changes 17 listing lines */
    case 2:
        selection = rec->sel;
        if (selection >= 2) {
            cursor->cur = 1;
        } else {
            cursor->cur = selection;
        }
        cursor->state = 1;
    case 1:
        for (row = 1; row >= 0; row--) {
            Debug_menu_normal_weapon_row_texts[row][0] = 0x20;
        }
        if (rec->hold == 0) {
            switch (rec->buttons) {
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
                Debug_menu_normal_weapon_row_flags[cursor->prev][0] &= 0xFFFBFFFF;
                Debug_menu_normal_weapon_row_flags[(s8)cursor->cur][0] |= 0x40000;
                cursor->prev = (s8)cursor->cur; /* NEEDED: the (s8) narrowing: without it 15 differing lines, 732 -> 724 B */
                break;
            }
            rec->sel = cursor->cur;
            Debug_menu_normal_weapon_row_texts[(s8)cursor->cur][0] = 0x3E;
        }
        for (row = 0; row < 2; row++) {
            Debug_text_page = 0;
            Debug_text_append(Debug_menu_normal_weapon_row_flags[row][0], Debug_menu_normal_weapon_row_texts[row]);
        }
        return 0;
    case 3:
        if (rec->sub[0].prev != PS1_RAM_REF(s8, D_800B5321)) {
            PS1_RAM_REF(s8, D_800B5321) = PS1_RAM_REF(s8, D_800B5323) = rec->sub[0].prev;
            Stage_sync_player_sounds();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}
extern u32 Debug_menu_headgear_row_flags[][4]; /* extent: two rows, as Debug_menu_normal_weapon_row_flags */
extern u8 Debug_menu_headgear_row_texts[][16]; /* extent: two rows, as Debug_menu_normal_weapon_row_texts */
extern s8 Player_headgear_setting;

/* Handles the two headgear rows in Debug_menu_headgear_row_texts from slot 2 of Debug_menu_panel_handlers.
 * Draws and moves the cursor, writes the checked row to Player_work and requests
 * the corresponding sound entry when the setting changes. Returns 0. */
/* Both row colours are independent writes with no intervening read or call.
 * Their order follows the 11-01 independent-store ruling; shared fixture: Dbg_menu_step. */
s32 Dbg_menu_step_headgear(DbgMenuRec *menu) {
    s32 row;
    s8 selection; /* the field's type; s32 gives 33 differing lines, 720 -> 716 B */
    PL_WORK *player = PS1_P(PL_WORK, PS1_A(Player_work));
    DbgMenuSub *cursor = &menu->sub[1];

    switch (cursor->state) {
    case 0:
        for (row = 0; row < 2; row++) {
            Debug_menu_headgear_row_flags[row][0] &= 0xFFFBFFFF;
        }
        cursor->prev = (s8)player->f16A; /* the (s8) narrowing; without it 31 differing lines, 720 -> 708 B */
        Debug_menu_headgear_row_flags[cursor->prev][0] |= 0x40000;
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
            Debug_menu_headgear_row_texts[row][0] = 0x20;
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
                Debug_menu_headgear_row_flags[cursor->prev][0] &= 0xFFFBFFFF;
                Debug_menu_headgear_row_flags[(s8)cursor->cur][0] |= 0x40000;
                cursor->prev = (s8)cursor->cur; /* the (s8) narrowing; without it 15 differing lines, 720 -> 712 B */
                break;
            }
            menu->sel = cursor->cur;
            Debug_menu_headgear_row_texts[(s8)cursor->cur][0] = 0x3E;
        }
        for (row = 0; row < 2; row++) {
            Debug_text_page = 0;
            Debug_text_append(Debug_menu_headgear_row_flags[row][0], Debug_menu_headgear_row_texts[row]);
        }
        return 0;
    case 3:
        if (cursor->prev != PS1_RAM_REF(s8, Player_headgear_setting)) {
            PS1_RAM_REF(s8, Player_headgear_setting) = cursor->prev;
            Stage_sync_player_sounds();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}


extern u32 Debug_menu_pad_layout_row_flags[][4]; /* extent: two rows, as Debug_menu_normal_weapon_row_flags */
extern u8 Debug_menu_pad_layout_row_texts[][16]; /* extent: two rows, as Debug_menu_normal_weapon_row_texts */

/* Handles the two layout choices in Debug_menu_pad_layout_row_texts from slot 3 of Debug_menu_panel_handlers.
 * Draws and moves the cursor. On apply, reloads the controller masks and records
 * the selected layout in Game_work. Returns 0. */
s32 Dbg_menu_step_pad_layout(DbgMenuRec *rec) {
    s32 row;
    s8 selection; /* the field's type; s32 gives 33 differing lines, 724 -> 720 B */
    DbgMenuSub *cursor = &rec->sub[2];

    switch (cursor->state) {
    case 0:
        for (row = 0; row < 2; row++) {
            Debug_menu_pad_layout_row_flags[row][0] &= 0xFFFBFFFF;
        }
        cursor->prev = Game_pad_mask_selection[0];
        Debug_menu_pad_layout_row_flags[(u16)cursor->prev][0] |= 0x40000;
    case 2:
        selection = rec->sel;
        if (selection >= 2) {
            cursor->cur = 1;
        } else {
            cursor->cur = selection;
        }
        cursor->state = 1;
    case 1:
        for (row = 1; row >= 0; row--) {
            Debug_menu_pad_layout_row_texts[row][0] = 0x20;
        }
        if (rec->hold == 3) {
            switch (rec->buttons) {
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
                Debug_menu_pad_layout_row_flags[(u16)cursor->prev][0] &= 0xFFFBFFFF;
                Debug_menu_pad_layout_row_flags[(s8)cursor->cur][0] |= 0x40000;
                cursor->prev = (s8)cursor->cur; /* the (s8) narrowing; without it 15 differing lines, 724 -> 716 B */
                break;
            }
            rec->sel = cursor->cur;
            Debug_menu_pad_layout_row_texts[(s8)cursor->cur][0] = 0x3E;
        }
        for (row = 0; row < 2; row++) {
            Debug_text_page = 0;
            Debug_text_append(Debug_menu_pad_layout_row_flags[row][0], Debug_menu_pad_layout_row_texts[row]);
        }
        return 0;
    case 3:
        if ((u16)cursor->prev != Game_pad_mask_selection[0]) {
            Actor_pad_masks_load((CornerRec *)Player_work, (u16)cursor->prev);
            Game_pad_mask_selection[0] = cursor->prev;
        }
        return 0;
    default:
        return 0;
    }
}


extern u32 Debug_menu_size_choice_row_flags[][4]; /* extent: two rows (SMALL, BIG), as Debug_menu_normal_weapon_row_flags */
extern u8 Debug_menu_size_choice_row_texts[][16]; /* extent: two rows, as Debug_menu_normal_weapon_row_texts */
extern u8 Player_start_setting_flags; /* read signed (lb) */

/* Slot 4 of the debug menu dispatches the SMALL and BIG rows.
 * The cursor moves independently of the checked row until confirm.
 * On exit, a changed choice updates the player setting and queues sound
 * files before waiting for the CD drive. */
s32 Dbg_menu_step_size_choice(DbgMenuRec *rec) {
    s32 row;
    s8 selected_row; /* the field's type; s32 gives 33 differing lines, 720 -> 716 B */
    PL_WORK *player = PS1_P(PL_WORK, PS1_A(Player_work));
    DbgMenuSub *cursor = &rec->sub[3];

    switch (cursor->state) {
    case 0:
        for (row = 0; row < 2; row++) {
            Debug_menu_size_choice_row_flags[row][0] &= 0xFFFBFFFF;
        }
        cursor->prev = (s8)player->f16B; /* NEEDED: the (s8) narrowing: without it 31 differing lines, 720 -> 708 B */
        Debug_menu_size_choice_row_flags[cursor->prev][0] |= 0x40000;
    case 2:
        selected_row = rec->sel;
        if (selected_row >= 2) {
            cursor->cur = 1;
        } else {
            cursor->cur = selected_row;
        }
        cursor->state = 1;
    case 1:
        for (row = 1; row >= 0; row--) {
            Debug_menu_size_choice_row_texts[row][0] = 0x20;
        }
        if (rec->hold == 4) {
            switch (rec->buttons) {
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
                Debug_menu_size_choice_row_flags[cursor->prev][0] &= 0xFFFBFFFF;
                Debug_menu_size_choice_row_flags[(s8)cursor->cur][0] |= 0x40000;
                cursor->prev = (s8)cursor->cur; /* the (s8) narrowing; without it 15 differing lines, 720 -> 712 B */
                break;
            }
            rec->sel = cursor->cur;
            Debug_menu_size_choice_row_texts[(s8)cursor->cur][0] = 0x3E;
        }
        for (row = 0; row < 2; row++) {
            Debug_text_page = 0;
            Debug_text_append(Debug_menu_size_choice_row_flags[row][0], Debug_menu_size_choice_row_texts[row]);
        }
        return 0;
    case 3:
        if (cursor->prev != (s8)PS1_RAM_REF(s8, Player_start_setting_flags)) {
            PS1_RAM_REF(s8, Player_start_setting_flags) = cursor->prev;
            Stage_sync_player_sounds();
            Cd_wait_idle();
        }
        return 0;
    default:
        return 0;
    }
}
