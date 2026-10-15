#ifndef OVL_ST05OBJ_H
#define OVL_ST05OBJ_H

#include "objhdr.h"
#include "ovl/stgrec.h"

/* The st05 overlay's stage-object init and per-frame step (src/ovl/st05/text_8010C8A0.c): handlers of the state tables D_80131320 (func_8010FE10) and D_8013132C (func_8010FF58), so StgFn.
 * One declaration for the production file and the tests (the PC build's overlay symbols carry the `st05__` prefix; src/pc/functest/wraps.c asserts the double of the step and
 * st05_func_8010FE4C.c the init against these). */
void func_8010FE4C(StgRec *obj);
void func_8010FF58(StgRec *obj);
/* The init of the stage object that the Item Development / Leave choices of the SUPPORT screen start (src/ovl/st05/text_80113E6C.c) and the step it ends with. */
void func_80116A2C(StgRec *obj);
void func_80116B70(StgRec *obj);
/* The st05 object run loop (src/ovl/st05/text.c): runs the pending objects named by the bit mask D_8012F454 once (class 0x20 / 0x60 by the tables in the scratchpad words 0x58 / 0x60). */
void func_80105D08(void);
/* The per-frame wrapper of the stage objects with the sub-record at +0x348 (src/ovl/st05/text_801060D4.c): an entry of the dispatch table D_8012D8C4, so ObjCall (it views the slot as an StgRec inside;
 * src/pc/functest/wraps.c asserts this declaration against ObjCall). */
void func_80107E08(ObjHdr *h);
/* The per-frame wrapper of the stage objects with the sub-record at +0x308 (src/ovl/st05/text_80111F80.c): an entry of the dispatch table D_8012D960, so ObjCall (same assert). */
void func_801137AC(ObjHdr *h);

#endif
