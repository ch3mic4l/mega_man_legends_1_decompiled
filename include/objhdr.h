#ifndef OBJHDR_H
#define OBJHDR_H

#include "ps1ptr.h"

/* The slot header the object loops of main (src/main/game_800155A4.c) share (flag bit 0 = live, mask bit 0 = enabled). Every
 * pool slot those loops walk (actors, effects, ...) starts with it, and its handlers are called with the slot's address as an
 * ObjHdr: a handler reached that way is defined as ObjCall and views the slot as its own record type inside. */
typedef struct {
    s8 flag;
    u8 pool_id; /* pool class in the high bits, slot index in the low bits */
    u8 kind;
    u8 pad3;
    u8 sub;
    u8 pad5;
    u8 mask;
} ObjHdr;
PS1_LAYOUT(ObjHdr, 7);

/* A handler a dispatch table of those loops holds (called through PS1_FN, which see in ps1ptr.h). */
typedef void ObjCall(ObjHdr *);

/* The call type of main's one dispatcher whose calls cc1 would otherwise merge with ObjCall's (src/main/game_800155A4.c, Actor_step_pool_60: the identical
 * indirect calls share one tail). On the PS1 build it is `s32 (ObjHdr *)`, a call whose result is never used, which keeps the two calls apart and the
 * bytes of the original; no handler returns a value, so every handler is defined `void (ObjHdr *)`, and the native build (and tools/tablecheck.py,
 * which preprocesses with M2CTX) sees the same `void (ObjHdr *)` as ObjCall: a call through a function type the handler does not have is undefined. */
#if defined(VERSION_PC) || defined(M2CTX)
typedef void ObjCallR(ObjHdr *);
#else
typedef s32 ObjCallR(ObjHdr *);
#endif

#endif /* OBJHDR_H */
