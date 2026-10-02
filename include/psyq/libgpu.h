#ifndef PSYQ_LIBGPU_H
#define PSYQ_LIBGPU_H

#include "common.h"
#include "memmap.h"

/* Psy-Q LIBGPU: GPU, display and drawing environments, ordering tables, VRAM transfers.
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} RECT;

/* DRAWENV and DISPENV are not declared yet: callers pass them as raw buffers */
void ResetGraph(s32 mode);
void SetDispMask(s32 mask);
s32 DrawSync(s32 mode);
void PutDispEnv(void *env);
void PutDrawEnv(void *env);
void SetDefDrawEnv(void *env, s32 x, s32 y, s32 w, s32 h);
void SetDefDispEnv(void *env, s32 x, s32 y, s32 w, s32 h);
void ClearOTag(u32 *ot, s32 n);
void ClearOTagR(u32 *ot, s32 n);
void DrawOTag(u32 *ot);
void ClearImage(RECT *rect, u8 r, u8 g, u8 b);
void LoadImage(RECT *rect, u8 *p);
void SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw);

/* Ordering tables (docs/PLAN.md 2.7, "Ordering tables"; convention C6: game code builds and walks them only through
 * these macros). A primitive starts with a P_TAG: the low 24 bits link to the next one, the top byte is the number of
 * words that follow the tag. The 24-bit field is where the platforms differ:
 *   PS1: the physical address of the next tag (the KSEG0 address with bit 31 cleared);
 *   PC:  its byte offset into the arena (g_arena: ps1ram at offset 0, then the PRIM_BUF buffers), so a link to a
 *        buffer in ps1ram is that buffer's PS1 physical address on both.
 * PSX_OT_END ends a chain. The tag is 4 bytes everywhere, so no primitive changes size. getaddr/setaddr read and write
 * the raw link value; a link to an object is made with addPrim/addPrims/catPrim, never setaddr(p, pointer). The
 * walker (src/pc/gpu/gpu_classic.c) takes the same three constants. */
#define PSX_TAG_ADDR_MASK 0xFFFFFF
#define PSX_TAG_LEN_SHIFT 24
#define PSX_OT_END 0xFFFFFF

typedef struct {
    u32 addr : 24;
    u32 len : 8;
} P_TAG;

STATIC_ASSERT(sizeof(P_TAG) == 4, p_tag_size);

#define getaddr(p) ((u32)(((P_TAG *)(p))->addr))
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u32)(_addr))
#define getlen(p) ((u8)(((P_TAG *)(p))->len))
#define setlen(p, _len) (((P_TAG *)(p))->len = (u32)(_len))
/* the GPU command byte: the top byte of the first word after the tag (r0, g0, b0, code) */
#define getcode(p) (((u8 *)(p))[7])
#define setcode(p, _code) (((u8 *)(p))[7] = (u8)(_code))
#define isendprim(p) (getaddr(p) == PSX_OT_END)
#define termPrim(p) setaddr(p, PSX_OT_END)

#ifdef VERSION_PC
#include "ps1ptr.h"

#define nextPrim(p) ((void *)(g_arena + getaddr(p)))
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, PS1_ARENA_OFF(p)))
#define addPrims(ot, p0, p1) (setaddr(p1, getaddr(ot)), setaddr(ot, PS1_ARENA_OFF(p0)))
#define catPrim(p0, p1) setaddr(p0, PS1_ARENA_OFF(p1))
#else
/* the classic Psy-Q expansions (LOGO's three were here first): a link is the pointer itself */
#define nextPrim(p) ((void *)(getaddr(p) | PS1_KSEG0_BASE))
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p))
#define addPrims(ot, p0, p1) (setaddr(p1, getaddr(ot)), setaddr(ot, p0))
#define catPrim(p0, p1) setaddr(p0, p1)
#endif

#endif /* PSYQ_LIBGPU_H */
