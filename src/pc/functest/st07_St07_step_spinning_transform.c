/* DATA-OK: synthetic bytes only.
 * m7-d16classe1 r1 (from m7-d16sweep8 r1): st07 St07_step_spinning_transform, the halfword adds over the byte pairs at +0x0C and +0x0E through
 * STG_SET_BYTE_PAIR_HALF / STG_GET_BYTE_PAIR_HALF (MATCHING); the fixture, the model and its negative controls are in d16pairadd.h. */
#define PA_SYM st07__St07_step_spinning_transform
#define PA_ENTRY functest_st07_St07_step_spinning_transform
#define PA_N 2
#define PA_K0 0x0C
#define PA_V0 0x18
#define PA_K1 0x0E
#define PA_V1 0x14
#include "d16pairadd.h"
