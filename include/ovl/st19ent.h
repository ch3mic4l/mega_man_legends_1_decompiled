#ifndef OVL_ST19ENT_H
#define OVL_ST19ENT_H

#include "common.h"
#include "ps1ptr.h"

typedef struct {
    s16 first_value;
    s16 first_previous;
    s16 first_index;
    s16 second_value;
    s16 second_previous;
    s16 second_index;
    s32 first_script;
    s32 second_script;
} St19Ent;
PS1_LAYOUT(St19Ent, 0x14);

#endif
