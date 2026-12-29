#ifndef PSYQ_LIBAPI_H
#define PSYQ_LIBAPI_H

#include "common.h"

/* Psy-Q LIBAPI: kernel calls (controller buffers, program loading, threads, events, critical sections).
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

void InitPAD(void *buf0, s32 len0, void *buf1, s32 len1);
void StartPAD(void);
void StopPAD(void);
void SendPAD(void);
void ChangeClearPAD(s32 mode);
void LoadExec(char *path, u32 stack, u32 argc);
void _96_init(void);

/* Kernel thread switch (B0 call). A thread handle is 0xFF000000 plus the thread number (psx-spx, "BIOS Threads"): the BIOS
 * encoding, top byte 0xFF, thread number below. The game only ever passes the handle of thread 0 to ChangeTh; OpenTh and
 * CloseTh are the rest of the thread calls (the PC build's kernel HLE, src/pc/psyq/libkernel.c, defines them; docs/pc-port/kernel-and-events.md,
 * "Kernel and events"). An entry is a function (the PS1 code address, a plain function pointer on both builds: the PC build's
 * R4 conversion of an address read from data is not done here). */
#define TH_HANDLE(n) ((0xFFu << 24) | (n))
s32 ChangeTh(u32 thread);
u32 OpenTh(void (*entry)(void), u32 sp, u32 gp);
s32 CloseTh(u32 handle);

/* FlushCache (A0 call 44h): the game's two code loaders call it after copying code. __main: the start-up hook `main` calls first
 * (it runs static constructors; the game has none). Both are no-ops on the PC build (src/pc/psyq/libsys.c). */
void FlushCache(void);
void __main(void);

/* Memory card BIOS calls (A0 calls; psx-spx, "BIOS Memory Card Functions": InitCard(pad_enable), StartCard, _bu_init): the
 * game's start-up opens its events first, then initialises the card driver and starts it. The game ignores the returns; the PC build's HLE
 * (src/pc/psyq/libcard.c) gives the measured ones (include/psyq/libcard.h has the rest of the card calls). */
s32 InitCARD(s32 pad_enable);
s32 StartCARD(void);
s32 _bu_init(void);

/* Kernel events (A0/B0 calls; psx-spx, "BIOS Event Functions") and critical sections (syscalls, not A0/B0 calls;
 * psx-spx, "Interrupt/Exception Handling"). The game's one use is an OpenEvent on class 0xF0000010 with a callback,
 * then EnableEvent, inside a critical section. An event handle is 0xF1000000 plus its index. */
s32 OpenEvent(u32 desc, u32 spec, u32 mode, s32 (*func)(void));
s32 EnableEvent(s32 event);
s32 DisableEvent(s32 event);
s32 CloseEvent(s32 event);
s32 TestEvent(s32 event);
void DeliverEvent(u32 desc, u32 spec);
void UnDeliverEvent(u32 desc, u32 spec);
s32 EnterCriticalSection(void);
void ExitCriticalSection(void);

#endif /* PSYQ_LIBAPI_H */
