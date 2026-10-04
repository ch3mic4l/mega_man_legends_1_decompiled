#ifndef OBJHDR_H
#define OBJHDR_H

#include "ps1ptr.h"

/* The slot header the object loops of main (src/main/game_800155A4.c) share (flag bit 0 = live, mask bit 0 = enabled). Every
 * pool slot those loops walk (actors, effects, ...) starts with it, and its handlers are called with the slot's address as an
 * ObjHdr: a handler reached that way is defined as ObjCall and views the slot as its own record type inside. */
typedef struct {
    s8 flag;
    u8 pad1;
    u8 kind;
    u8 pad3;
    u8 sub;
    u8 pad5;
    u8 mask;
} ObjHdr;
PS1_LAYOUT(ObjHdr, 7);

/* A handler a dispatch table of those loops holds (called through PS1_FN, which see in ps1ptr.h). */
typedef void ObjCall(ObjHdr *);

#endif /* OBJHDR_H */
