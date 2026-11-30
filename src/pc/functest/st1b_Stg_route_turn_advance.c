/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `Stg_route_turn_advance` of the st1b overlay (the C symbol of the PC build is st1b__Stg_route_turn_advance): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (Flutter_route_points) and its snap and step callees (Stg_route_point_event, Stg_route_actor_hit_on_contact). */
#define WK_SYM st1b__Stg_route_turn_advance
#define WK_NAME "st1b Stg_route_turn_advance"
#define WK_TAB 0x0010EA98u
#define WK_SNAP FTG_ST1B_A528
#define WK_STEP FTG_ST1B_AA54
#define WK_ENTRY functest_st1b_Stg_route_turn_advance
#include "walker424.h"
