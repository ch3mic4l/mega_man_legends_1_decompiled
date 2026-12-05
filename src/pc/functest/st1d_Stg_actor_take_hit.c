/* DATA-OK: test fixtures, not game data. Equivalence test of the MATCHING `Stg_actor_take_hit` of the st1d overlay (st1d 0x801074C4; the C symbol
 * of the PC build is st1d__Stg_actor_take_hit) against the asm model in takehit328.h (shared with the twin copy); the point is
 * St1d_take_hit_bearing_origin, at RAM offset 0x114C74. */
#include "takehit328.h"

s32 st1d__Stg_actor_take_hit(StgRec *rec);

void functest_st1d_Stg_actor_take_hit(void) {
    th_test("st1d", st1d__Stg_actor_take_hit, 0x114C74u);
}
