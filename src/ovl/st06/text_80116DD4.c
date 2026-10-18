#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80116DD4", func_80116DD4);

extern u32 D_80125884[];

typedef void StgU8Fn(u8 *); /* the D_80125884 handlers take the record as a byte pointer */

void func_8011710C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgU8Fn, D_80125884[arg0->f08])((u8 *)h);
    *(u32 *)((u8 *)arg0 + 0x458) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4A0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4B0) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80116DD4", func_80117160);
