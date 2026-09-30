#ifndef PSYQ_LIBGPU_H
#define PSYQ_LIBGPU_H

#include "common.h"

/* Psy-Q LIBGPU: GPU, display and drawing environments, ordering tables, VRAM transfers.
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} LogoRect;

/* DRAWENV and DISPENV are not declared yet: callers pass them as raw buffers */
void ResetGraph(s32 mode);
void SetDispMask(s32 mask);
s32 DrawSync(s32 mode);
void PutDispEnv(void *env);
void PutDrawEnv(void *env);
void SetDefDrawEnv(void *env, s32 x, s32 y, s32 w, s32 h);
void SetDefDispEnv(void *env, s32 x, s32 y, s32 w, s32 h);
void ClearOTag(u32 *ot, s32 n);
void DrawOTag(u32 *ot);
void ClearImage(LogoRect *rect, u8 r, u8 g, u8 b);
void LoadImage(LogoRect *rect, u8 *p);
void SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, LogoRect *tw);

#endif /* PSYQ_LIBGPU_H */
