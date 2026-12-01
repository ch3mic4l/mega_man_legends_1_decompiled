/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `Stg_route_turn_advance` of the st05 overlay (the C symbol of the PC build is st05__Stg_route_turn_advance): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (St05_route_points) and its snap and step callees (Stg_route_point_event, Stg_route_actor_hit_on_contact). */
#define WK_SYM st05__Stg_route_turn_advance
#define WK_NAME "st05 Stg_route_turn_advance"
#define WK_TAB 0x001321F0u
#define WK_SNAP FTG_ST05_3A20
#define WK_STEP FTG_ST05_3F4C
#define WK_ENTRY functest_st05_Stg_route_turn_advance
#include "walker424.h"
