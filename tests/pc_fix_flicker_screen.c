/* Linked into the real game by tests/test_fix_flicker_screen.py, behind tools/pc/wrap_probe.c, which compares each picture with one drawn by a
 * second GPU that never tears. This part adds, to the same report, one line whenever something of it changes:
 *
 *     AT pass=P main=M step=S title=T free=F options=O page=G row=R option=V wrap=W
 *
 * free: Mega Man answers the buttons. options, page, row: the Options screen is up, and where in it. option: what the table says of "Fix flicker";
 * wrap: what the game's GPU does. */
#include "mojislot.h"
#include "plwork.h"
#include "taskrec.h"
#include "../src/pc/features/options/options_menu.h"

extern u8 Game_work[], D_800C4C48[];
extern MojiSlot Moji_work[];
extern u32 Start_menu_step[], Pad_layout_message[];

void __real_pc_hook_pads_update(void);
void __wrap_pc_hook_pads_update(void);
void __wrap_pc_hook_pads_update(void) {
    static char before[200];
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    char line[200];
    int up;

    __real_pc_hook_pads_update();
    if (out == NULL) return;
    up = (Moji_work[0].flags >> 31) != 0 && Moji_work[0].w48 == (s32)Pad_layout_message[0];
    snprintf(line, sizeof(line), "main=%d step=%08x title=%d free=%d options=%d page=%d row=%d option=%d wrap=%d", Game_work[0],
             (unsigned)Start_menu_step[0], Title_task_rec.b.state, Game_work[0] == 3 && D_800C4C48[0] == 0 && (pl->f00 & pl->f06 & 1) != 0, up,
             pc_options_menu_page(), pc_options_menu_row(), pc_option(PC_OPT_FIX_FLICKER), gpu_soft_offset_wrap());
    if (strcmp(line, before) == 0) return;
    memcpy(before, line, sizeof(before));
    fprintf(out, "AT pass=%u %s\n", (unsigned)pass, line);
}
