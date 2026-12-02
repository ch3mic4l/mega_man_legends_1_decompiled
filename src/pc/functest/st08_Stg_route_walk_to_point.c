/* DATA-OK: test fixtures, not game data (the shared asm model of routewalk.h).
 * Equivalence test of st08's Stg_route_walk_to_point (the C symbol of the PC build is st08__Stg_route_walk_to_point), the 352 B route walk step whose formlint
 * PLAIN MATCHES m7-stgapply64 r1 applied (tools/diff.py MATCH): route table St08_route_points, step callee Stg_route_actor_hit_on_contact. */
#define RW_SYM st08__Stg_route_walk_to_point
#define RW_NAME "st08 Stg_route_walk_to_point"
#define RW_TAB 0x00114034u
#define RW_STEP FTG_ST08_B774
#define RW_ENTRY functest_st08_Stg_route_walk_to_point
#include "routewalk.h"
