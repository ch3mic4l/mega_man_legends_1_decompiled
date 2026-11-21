#ifndef HUD_H
#define HUD_H

#include "common.h"

/* The HUD block D_800BBD78 (six 0x24-byte records, src/main/game_800485E4.c) and the routines its per-frame step func_8005C2B8 hands the records to, declared once for that unit
 * and for pc_functest (src/pc/functest/func_8005C2B8.c replaces the seven by recording doubles: FUNCTEST_DOUBLES). */
void func_8005C2B8(void);
void Hud_life_gauge_dispatch(u8 *rec); /* record 0's update: its handler in D_8008D7B4 by the kind byte +4 */
void Hud_weapon_charge_dispatch(u8 *rec); /* record 1's update: its handler in D_8008D7C0 */
void func_8005C978(u8 *rec); /* the update of records 2..4: their handler in D_8008D7C4 */
void Hud_draw_life_gauge(u8 *rec); /* record 0's draw: the gauge */
void func_8005CCF4(u8 *rec); /* record 1's draw: the second gauge */
void Hud_draw_object_bar(u8 *rec); /* the draw of records 2..4: an object's bar */
void Hud_draw_stage_health_bar(u8 *rec); /* record 5's draw: the bar of D_800C1B6C / D_800C1B6E */

#endif
