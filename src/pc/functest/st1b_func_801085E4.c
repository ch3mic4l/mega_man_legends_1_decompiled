/* DATA-OK: test fixtures, not game data (the shared asm model of walkturnback.h).
 * Equivalence test of st1b's func_801085E4 (the C symbol of the PC build is st1b__func_801085E4), family 255's copy whose PLAIN MATCHES
 * `(s16)` cast m7-stgapply63 r1 dropped (tools/diff.py MATCH). */
#include "common.h"
#include "ovl/stgrec.h"
void st1b__func_801085E4(StgRec *rec, s32 active);
#define WT_TARGET st1b__func_801085E4
#define WT_TEST functest_st1b_func_801085E4
#define WT_LABEL "st1b func_801085E4"
#include "walkturnback.h"
