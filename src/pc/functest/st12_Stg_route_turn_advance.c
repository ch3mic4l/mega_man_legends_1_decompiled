/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `Stg_route_turn_advance` of the st12 overlay (the C symbol of the PC build is st12__Stg_route_turn_advance): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (St12_route_points) and its snap and step callees (Stg_route_point_event, Stg_route_actor_hit_on_contact). */
#define WK_SYM st12__Stg_route_turn_advance
#define WK_NAME "st12 Stg_route_turn_advance"
#define WK_TAB 0x00109430u
#define WK_SNAP FTG_ST12_70D0
#define WK_STEP FTG_ST12_75FC
#define WK_ENTRY functest_st12_Stg_route_turn_advance
#include "walker424.h"
