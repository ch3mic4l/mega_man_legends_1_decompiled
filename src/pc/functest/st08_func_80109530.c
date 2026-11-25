/* DATA-OK: test fixtures, not game data (the shared asm model of walkturnback.h).
 * Equivalence test of st08's func_80109530 (the C symbol of the PC build is st08__func_80109530), family 255's copy whose PLAIN MATCHES
 * `(s16)` cast m7-stgapply63 r1 dropped (tools/diff.py MATCH). */
#include "common.h"
#include "ovl/stgrec.h"
void st08__func_80109530(StgRec *rec, s32 active);
#define WT_TARGET st08__func_80109530
#define WT_TEST functest_st08_func_80109530
#define WT_LABEL "st08 func_80109530"
#include "walkturnback.h"
