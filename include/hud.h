#ifndef HUD_H
#define HUD_H

#include "common.h"

/* The HUD block Hud_work (six 0x24-byte records, src/main/collide_moji_hud.c) and the routines its per-frame step Hud_step hands the records to, declared once for that unit
 * and for pc_functest (src/pc/functest/Hud_step.c replaces the seven by recording doubles: FUNCTEST_DOUBLES). */
void Hud_step(void);
void Hud_life_gauge_dispatch(u8 *rec); /* record 0's update: its handler in Hud_life_gauge_handlers by the kind byte +4 */
void Hud_weapon_charge_dispatch(u8 *rec); /* record 1's update: its handler in Hud_weapon_charge_handlers */
void Hud_row_update(u8 *rec); /* the update of records 2..4: their handler in Hud_row_handlers */
void Hud_draw_life_gauge(u8 *rec); /* record 0's draw: the gauge */
void Hud_draw_weapon_gauge(u8 *rec); /* record 1's draw: the second gauge */
void Hud_draw_object_bar(u8 *rec); /* the draw of records 2..4: an object's bar */
void Hud_draw_stage_health_bar(u8 *rec); /* record 5's draw: the bar of D_800C1B6C / D_800C1B6E */

#endif
