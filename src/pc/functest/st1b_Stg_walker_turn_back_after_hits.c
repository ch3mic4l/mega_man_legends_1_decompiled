/* DATA-OK: test fixtures, not game data (the shared asm model of walkturnback.h).
 * Equivalence test of st1b's Stg_walker_turn_back_after_hits (the C symbol of the PC build is st1b__Stg_walker_turn_back_after_hits), family 255's copy whose PLAIN MATCHES
 * `(s16)` cast m7-stgapply63 r1 dropped (tools/diff.py MATCH). */
#include "common.h"
#include "ovl/stgrec.h"
void st1b__Stg_walker_turn_back_after_hits(StgRec *rec, s32 active);
#define WT_TARGET st1b__Stg_walker_turn_back_after_hits
#define WT_TEST functest_st1b_Stg_walker_turn_back_after_hits
#define WT_LABEL "st1b Stg_walker_turn_back_after_hits"
#include "walkturnback.h"
