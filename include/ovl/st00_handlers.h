#ifndef ST00_HANDLERS_H
#define ST00_HANDLERS_H

#include "ovl/stgrec.h"

/* The handlers of st00 (src/ovl/st00/charging_actors.c) that the functests call. The declaration is the handler's interface (a StgFn, which the stage-object dispatch calls it through):
 * the definition includes this header, so the compiler rejects a definition of another type, and the test includes it under the PC build's overlay prefix (`#define Stg_actor_charge_at_player
 * st00__Stg_actor_charge_at_player` before the include) so that the symbol it calls has the same declaration. */
StgFn Stg_actor_charge_at_player;
StgFn Stg_bounce_update; /* the launch and bounce state handler of an actor slot (FUNCTIONAL, test src/pc/functest/st00_Stg_bounce_update.c) */

#endif
