/* DATA-OK: test fixtures, not game data (the shared asm model of hophigh.h).
 * Equivalence test of st06's func_80108A00 (the C symbol of the PC build is st06__func_80108A00), family 202's copy whose body m7-stgapply63 r1
 * replaced with st10's (formlint repairs; tools/diff.py MATCH). */
#define HH_TARGET st06__func_80108A00
#define HH_TEST functest_st06_func_80108A00
#define HH_LABEL "st06 func_80108A00"
#include "hophigh.h"
