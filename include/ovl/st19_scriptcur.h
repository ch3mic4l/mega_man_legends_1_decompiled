#ifndef OVL_ST19_SCRIPTCUR_H
#define OVL_ST19_SCRIPTCUR_H
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

/* st19's two message-script cursors at +0x4E0 of the scene-script kinds (func_801141F4, func_801158C4): a step counter, two
 * script pointers, and for each script the byte shown last, the byte shown before it and the signed byte index into the
 * script. The initialisers (func_80114668 / func_80116060 for the first script, func_80114690 / func_80116038 for the
 * second) and the steppers (Stg_step_model_row_script_pair_rows_10_12 / Stg_step_model_row_script_pair_2A_40) take this type; nothing else of these kinds touches 0x4E0..0x4F3. */
typedef struct {
    s16 frame;        /* 0x00, a step counter: cleared at init, incremented after each step (wraps as a halfword) */
    s16 f02;        /* 0x02, cleared at init */
    u32 first_script;        /* 0x04, first script (PS1 address) */
    u32 second_script;        /* 0x08, second script (PS1 address) */
    u8 first_value;          /* 0x0C, first script: byte shown */
    s8 first_previous;          /* 0x0D, first script: byte shown last (-1 at init) */
    s8 first_index;          /* 0x0E, first script: signed byte index */
    u8 second_value;          /* 0x0F, second script: byte shown */
    s8 second_previous;         /* 0x10, second script: byte shown last (-1 at init) */
    s8 second_index;         /* 0x11, second script: signed byte index */
} St19ScriptCur;
PS1_LAYOUT(St19ScriptCur, 0x14);

/* The scene-script kind's record: the generic stage record to 0x4DF, then its cursors as a real member. */
typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_PREFIX
    St19ScriptCur cur; /* 0x4E0 */
} St19ScriptRec;
PS1_LAYOUT(St19ScriptRec, 0x4F4);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St19ScriptRec, cur) == 0x4E0, st19scriptrec_off_cur);
STATIC_ASSERT(STG_OFF(St19ScriptCur, first_index) == 0x0E, st19scriptcur_off_fE);
#endif
#endif
