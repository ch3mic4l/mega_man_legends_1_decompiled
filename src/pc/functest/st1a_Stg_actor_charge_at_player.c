/* DATA-OK: test fixtures, not game data (the shared asm model of st00_Stg_actor_charge_at_player.c).
 * Equivalence test of st1a's Stg_actor_charge_at_player (src/ovl/st1a/near_actor_modes.c; the C symbol of the PC build is st1a__Stg_actor_charge_at_player):
 * the same 804 B asm as st00's Stg_actor_charge_at_player (tools/families.py --extent, family 278; disassembly equal but for
 * the relocations, whose targets are the same main routines and data). m7-stgapply63 r1 changed its body (the reread
 * pos.y cached in a local, formlint PLAIN MATCHES), so the st00 test's instruction-by-instruction model checks it too. */
#define CP_TARGET st1a__Stg_actor_charge_at_player
#define CP_TEST functest_st1a_Stg_actor_charge_at_player
#define CP_LABEL "st1a Stg_actor_charge_at_player"
#include "ovl/stgrec.h"
void st1a__Stg_actor_charge_at_player(StgRec *rec);
#include "st00_Stg_actor_charge_at_player.c"
