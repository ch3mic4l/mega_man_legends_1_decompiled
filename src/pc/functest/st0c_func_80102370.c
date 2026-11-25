/* DATA-OK: test fixtures, not game data (the shared asm model of hophigh.h).
 * Equivalence test of st0c's func_80102370 (the C symbol of the PC build is st0c__func_80102370), family 202's copy whose body m7-stgapply63 r1
 * replaced with st10's (formlint repairs; tools/diff.py MATCH). */
#define HH_TARGET st0c__func_80102370
#define HH_TEST functest_st0c_func_80102370
#define HH_LABEL "st0c func_80102370"
#include "hophigh.h"
