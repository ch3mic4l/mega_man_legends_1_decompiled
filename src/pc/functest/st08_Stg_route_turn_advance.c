/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `Stg_route_turn_advance` of the st08 overlay (the C symbol of the PC build is st08__Stg_route_turn_advance): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (St08_route_points) and its snap and step callees (Stg_route_point_event, Stg_route_actor_hit_on_contact). */
#define WK_SYM st08__Stg_route_turn_advance
#define WK_NAME "st08 Stg_route_turn_advance"
#define WK_TAB 0x00114034u
#define WK_SNAP FTG_ST08_B248
#define WK_STEP FTG_ST08_B774
#define WK_ENTRY functest_st08_Stg_route_turn_advance
#include "walker424.h"
