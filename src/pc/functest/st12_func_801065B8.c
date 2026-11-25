/* DATA-OK: test fixtures, not game data (the shared asm model of walkturnback.h).
 * Equivalence test of st12's func_801065B8 (the C symbol of the PC build is st12__func_801065B8), family 255's copy whose PLAIN MATCHES
 * `(s16)` cast m7-stgapply63 r1 dropped (tools/diff.py MATCH). */
#include "common.h"
#include "ovl/stgrec.h"
void st12__func_801065B8(StgRec *rec, s32 active);
#define WT_TARGET st12__func_801065B8
#define WT_TEST functest_st12_func_801065B8
#define WT_LABEL "st12 func_801065B8"
#include "walkturnback.h"
