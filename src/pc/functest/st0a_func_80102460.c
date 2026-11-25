/* DATA-OK: test fixtures, not game data (the shared asm model of hophigh.h).
 * Equivalence test of st0a's func_80102460 (the C symbol of the PC build is st0a__func_80102460), family 202's copy whose body m7-stgapply63 r1
 * replaced with st10's (formlint repairs; tools/diff.py MATCH). */
#define HH_TARGET st0a__func_80102460
#define HH_TEST functest_st0a_func_80102460
#define HH_LABEL "st0a func_80102460"
#include "hophigh.h"
