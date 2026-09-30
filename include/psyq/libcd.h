#ifndef PSYQ_LIBCD_H
#define PSYQ_LIBCD_H

#include "common.h"

/* Psy-Q LIBCD: CD-ROM drive.
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

typedef void (*CdlCB)(u8 intr, u8 *result);

typedef struct {
    u8 val0;
    u8 val1;
    u8 val2;
    u8 val3;
} CdlATV;

s32 CdInit(void);
s32 CdReset(s32 mode);
s32 CdControl(u8 cmd, u8 *param, u8 *result);
s32 CdControlB(u8 cmd, u8 *param, u8 *result);
s32 CdSync(s32 mode, u8 *result);
CdlCB CdSyncCallback(CdlCB func);
CdlCB CdReadyCallback(CdlCB func);
void CdMix(CdlATV *vol);
u8 *CdIntToPos(s32 i, u8 *p);
s32 CdPosToInt(u8 *p);
void CdGetSector(void *madr, s32 size);

#endif /* PSYQ_LIBCD_H */
