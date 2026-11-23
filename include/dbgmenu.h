#ifndef DBGMENU_H
#define DBGMENU_H

#include "common.h"
#include "ps1ptr.h"

/* The cursor part of the debug menu record (PS1-layout, at +0x18): state, selected row, previous row. */
typedef struct {
    s8 state;
    u8 pad01[3];
    u8 cur;
    u8 pad05;
    s16 prev;
} DbgMenuSub;
PS1_LAYOUT(DbgMenuSub, 8);

/* The record of the debug menu step (PS1-layout): pad buttons at +4, the byte at +0xC (nonzero: no input handling), the row copy at +0xD, then the cursor part. */
typedef struct {
    u8 pad00[4];
    u16 buttons;
    u8 pad06[6];
    s8 hold;
    s8 sel;
    u8 pad0E[10];
    DbgMenuSub sub[4];
} DbgMenuRec;
PS1_LAYOUT(DbgMenuRec, 0x38);

/* The cursor part of the 14-row menu record (PS1-layout, at +0x10): step, selected row, previous row. */
typedef struct {
    s8 step;
    u8 pad01[3];
    u8 sel;
    u8 pad05;
    s16 prev;
} ModeMenuSub;
PS1_LAYOUT(ModeMenuSub, 8);

/* The record of the 14-row menu step (PS1-layout): pad edges at +4 (repeat bits in the high half), the active byte at +0xC, the row copy at +0xD. */
typedef struct {
    u8 pad00[4];
    union {
        u16 buttons;
        u32 word;
    } pad;
    u8 pad08[4];
    s8 active;
    s8 sel;
    u8 pad0E[2];
    ModeMenuSub sub;
} ModeMenuRec;
PS1_LAYOUT(ModeMenuRec, 0x18);

s32 Dbg_menu_step_special_weapon(ModeMenuRec *rec);
s32 Dbg_menu_step_normal_weapon(DbgMenuRec *rec);
s32 Dbg_menu_step_headgear(DbgMenuRec *rec);
s32 Dbg_menu_step_pad_layout(DbgMenuRec *rec);
s32 Dbg_menu_step_size_choice(DbgMenuRec *rec);

#endif
