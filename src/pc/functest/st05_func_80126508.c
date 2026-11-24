/* DATA-OK: synthetic bytes only. m7-d16sweep6 r1: st05 func_80126508, the player grab that runs on every call (no step
 * switch) and steps the record's +0xC, with its STG_SET_BYTE_QUAD clear of Player_work f0C..f0F; the fixture and its
 * negative controls are in d16grab.h (DG_STEP 0xC: the byte seeded with DG_CASE and checked as DG_CASE + 1 after a grab). */
#define DG_SYM st05__func_80126508
#define DG_ENTRY functest_st05_func_80126508
#define DG_CASE 0x7E
#define DG_STEP 0xCu
#include "d16grab.h"
