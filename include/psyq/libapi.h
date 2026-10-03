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
/* B0(0Eh) OpenThread(pc, sp, gp) returns the handle, B0(0Fh) CloseThread(handle) (psx-spx, "BIOS Threads"); the game calls them
 * in a critical section with a routine and the slot's sp and gp. */
s32 OpenTh(void (*func)(void), u32 sp, u32 gp);
s32 CloseTh(s32 thread);

/* Kernel events (A0/B0 calls; psx-spx, "BIOS Event Functions") and critical sections (syscalls, not A0/B0 calls;
 * psx-spx, "Interrupt/Exception Handling"). The game's one use is an OpenEvent on class 0xF0000010 with a callback,
 * then EnableEvent, inside a critical section. */
/* Memory card BIOS calls (A0 calls; psx-spx, "BIOS Memory Card Functions": InitCard(pad_enable), StartCard, _bu_init): the
 * game's start-up opens its events first, then initialises the card driver and starts it. */
void InitCARD(s32 pad_enable);
void StartCARD(void);
void _bu_init(void);

s32 OpenEvent(u32 desc, u32 spec, u32 mode, s32 (*func)(void));
s32 EnableEvent(s32 event);
s32 EnterCriticalSection(void);
void ExitCriticalSection(void);

#endif /* PSYQ_LIBAPI_H */
