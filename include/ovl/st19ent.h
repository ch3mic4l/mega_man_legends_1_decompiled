#ifndef OVL_ST19ENT_H
#define OVL_ST19ENT_H

#include "common.h"
#include "ps1ptr.h"

typedef struct {
    s16 f00;
    s16 f02;
    s16 f04;
    s16 f06;
    s16 f08;
    s16 f0A;
    s32 f0C;
    s32 f10;
} St19Ent;
PS1_LAYOUT(St19Ent, 0x14);

#endif
