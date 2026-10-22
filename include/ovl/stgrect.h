#ifndef OVL_STGRECT_H
#define OVL_STGRECT_H

#include "memmap.h"
#include "ps1ptr.h"

/* The table at STAGE_RECT_TABLE: 8-byte entries (PS1-layout) of the bytes x, y, w, h and a word. The overlays' draw set-up copies entry n
 * to scratchpad 0x40..0x47 (x, y, x + w, y + h as bytes, w and h as halfwords at 0x44 and 0x46) and 0x48 (the word). `o` is the byte
 * offset 8 * n. The table is addressed as the constant it is: cc1 then forms the sum as the original's `lui at; addu at,index,at`
 * (a symbol per field gives `addu at,at,index`). */
#define STAGE_RECT_X(o) (((u8 *)MEMMAP_PTR(STAGE_RECT_TABLE + 0))[o])
#define STAGE_RECT_Y(o) (((u8 *)MEMMAP_PTR(STAGE_RECT_TABLE + 1))[o])
#define STAGE_RECT_W(o) (((u8 *)MEMMAP_PTR(STAGE_RECT_TABLE + 2))[o])
#define STAGE_RECT_H(o) (((u8 *)MEMMAP_PTR(STAGE_RECT_TABLE + 3))[o])
#define STAGE_RECT_WORD(o) (*(u32 *)&((u8 *)MEMMAP_PTR(STAGE_RECT_TABLE + 4))[o])

#endif /* OVL_STGRECT_H */
