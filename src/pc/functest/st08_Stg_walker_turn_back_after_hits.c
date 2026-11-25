/* DATA-OK: test fixtures, not game data (the shared asm model of walkturnback.h).
 * Equivalence test of st08's Stg_walker_turn_back_after_hits (the C symbol of the PC build is st08__Stg_walker_turn_back_after_hits), family 255's copy whose PLAIN MATCHES
 * `(s16)` cast m7-stgapply63 r1 dropped (tools/diff.py MATCH). */
#include "common.h"
#include "ovl/stgrec.h"
void st08__Stg_walker_turn_back_after_hits(StgRec *rec, s32 active);
#define WT_TARGET st08__Stg_walker_turn_back_after_hits
#define WT_TEST functest_st08_Stg_walker_turn_back_after_hits
#define WT_LABEL "st08 Stg_walker_turn_back_after_hits"
#include "walkturnback.h"
