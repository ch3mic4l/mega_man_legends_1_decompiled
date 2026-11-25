/* DATA-OK: test fixtures, not game data (the shared asm model of hophigh.h).
 * Equivalence test of st05's func_8010AECC (the C symbol of the PC build is st05__func_8010AECC), family 202's copy whose body m7-stgapply63 r1
 * replaced with st10's (formlint repairs; tools/diff.py MATCH). */
#define HH_TARGET st05__func_8010AECC
#define HH_TEST functest_st05_func_8010AECC
#define HH_LABEL "st05 func_8010AECC"
#include "hophigh.h"
