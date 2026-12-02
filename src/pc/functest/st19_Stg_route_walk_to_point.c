/* DATA-OK: test fixtures, not game data (the shared asm model of routewalk.h).
 * Equivalence test of st19's Stg_route_walk_to_point (the C symbol of the PC build is st19__Stg_route_walk_to_point), the 352 B route walk step whose formlint
 * PLAIN MATCHES m7-stgapply64 r1 applied (tools/diff.py MATCH): route table St19_route_points, step callee Stg_route_actor_hit_on_contact. */
#define RW_SYM st19__Stg_route_walk_to_point
#define RW_NAME "st19 Stg_route_walk_to_point"
#define RW_TAB 0x001181A0u
#define RW_STEP FTG_ST19_BD20
#define RW_ENTRY functest_st19_Stg_route_walk_to_point
#include "routewalk.h"
