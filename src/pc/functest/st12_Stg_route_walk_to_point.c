/* DATA-OK: test fixtures, not game data (the shared asm model of routewalk.h).
 * Equivalence test of st12's Stg_route_walk_to_point (the C symbol of the PC build is st12__Stg_route_walk_to_point), the 352 B route walk step whose formlint
 * PLAIN MATCHES m7-stgapply64 r1 applied (tools/diff.py MATCH): route table St12_route_points, step callee Stg_route_actor_hit_on_contact. */
#define RW_SYM st12__Stg_route_walk_to_point
#define RW_NAME "st12 Stg_route_walk_to_point"
#define RW_TAB 0x00109430u
#define RW_STEP FTG_ST12_75FC
#define RW_ENTRY functest_st12_Stg_route_walk_to_point
#include "routewalk.h"
