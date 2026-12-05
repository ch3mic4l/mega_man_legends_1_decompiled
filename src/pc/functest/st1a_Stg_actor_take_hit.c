/* DATA-OK: test fixtures, not game data. Equivalence test of the MATCHING `Stg_actor_take_hit` of the st1a overlay (st1a 0x8010927C; the C symbol
 * of the PC build is st1a__Stg_actor_take_hit) against the asm model in takehit328.h (shared with the twin copy); the point is
 * St1a_take_hit_bearing_origin, at RAM offset 0x13162C. */
#include "takehit328.h"

s32 st1a__Stg_actor_take_hit(StgRec *rec);

void functest_st1a_Stg_actor_take_hit(void) {
    th_test("st1a", st1a__Stg_actor_take_hit, 0x13162Cu);
}
