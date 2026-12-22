#ifndef PC_VK_PRIM_H
#define PC_VK_PRIM_H

#include "common.h"

typedef struct {
    s32 x, y;
    u32 r, g, b;
    u32 u, v;
} Vtx;

void vk_line_segment(Vtx a, Vtx b, u32 mode);
void vk_line_pixel(Vtx p, u32 mode);

typedef struct {
    u32 x, y, w, remaining, index, latch;
    int valid;
    u16 pixels[1024 * 512];
} VkReadPort;

void vk_copy_words(u16 *pixels, u16 *out, u32 src, u32 dst, u32 w, u32 h, u32 set, u32 check);
u32 vk_read_word(VkReadPort *port);

#endif
