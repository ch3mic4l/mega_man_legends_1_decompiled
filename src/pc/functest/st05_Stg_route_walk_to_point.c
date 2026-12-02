/* DATA-OK: test fixtures, not game data (the shared asm model of routewalk.h).
 * Equivalence test of st05's Stg_route_walk_to_point (the C symbol of the PC build is st05__Stg_route_walk_to_point), the 352 B route walk step whose formlint
 * PLAIN MATCHES m7-stgapply64 r1 applied (tools/diff.py MATCH): route table St05_route_points, step callee Stg_route_actor_hit_on_contact. */
#define RW_SYM st05__Stg_route_walk_to_point
#define RW_NAME "st05 Stg_route_walk_to_point"
#define RW_TAB 0x001321F0u
#define RW_STEP FTG_ST05_3F4C
#define RW_ENTRY functest_st05_Stg_route_walk_to_point
#include "routewalk.h"
