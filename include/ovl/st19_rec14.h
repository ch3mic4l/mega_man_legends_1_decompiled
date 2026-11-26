#ifndef OVL_ST19_REC14_H
#define OVL_ST19_REC14_H
#include "common.h"
#include "ps1ptr.h"

/* st19's 0x14-byte record at +0x4E0, consumed by Stg_init_script_pair_cursor. */
typedef struct {
    s16 f00, f02, f04, f06, f08, f0A;
    s32 f0C, f10;
} St19Rec14;
PS1_LAYOUT(St19Rec14, 0x14);
#endif
