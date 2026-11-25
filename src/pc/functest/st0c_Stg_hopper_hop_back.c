/* DATA-OK: test fixtures, not game data (the shared asm model of hopback.h).
 * Equivalence test of st0c's Stg_hopper_hop_back (the C symbol of the PC build is st0c__Stg_hopper_hop_back), family 202's copy whose body m7-stgapply63 r1
 * replaced with st10's (formlint repairs; tools/diff.py MATCH). */
#define HH_TARGET st0c__Stg_hopper_hop_back
#define HH_TEST functest_st0c_Stg_hopper_hop_back
#define HH_LABEL "st0c Stg_hopper_hop_back"
#include "hopback.h"
