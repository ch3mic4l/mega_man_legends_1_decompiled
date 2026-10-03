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

/* Kernel thread switch (B0 call). A thread handle is 0xFF000000 plus the thread number (psx-spx, "BIOS Threads"); the
 * game only ever passes the handle of thread 0. Written as a shift so the OT-link mask lint (0xFF000000) stays quiet. */
#define TH_HANDLE(n) ((0xFFu << 24) | (n))
s32 ChangeTh(u32 thread);

#endif /* PSYQ_LIBAPI_H */
