#ifndef PSYQ_LIBAPI_H
#define PSYQ_LIBAPI_H

#include "common.h"

/* Psy-Q LIBAPI: kernel calls (controller buffers, program loading).
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

void InitPAD(void *buf0, s32 len0, void *buf1, s32 len1);
void StartPAD(void);
void StopPAD(void);
void SendPAD(void);
void ChangeClearPAD(s32 mode);
void LoadExec(char *path, u32 stack, u32 argc);
void _96_init(void);

#endif /* PSYQ_LIBAPI_H */
