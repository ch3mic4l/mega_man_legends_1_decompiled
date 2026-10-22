#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgscroll.h"
#include "scene.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "ovl/titlectl.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001DD88", func_8001DD88);

extern u8 D_80098198[1]; /* a halfword in the gp window: the low byte here, the byte after it is D_80098199; one element: stays small data */
extern u8 D_80098199;

/* Stores the two bytes at arg0 as the pair (D_80098198, D_80098199) and returns the pair as a halfword. */
s16 func_8001DDC0(u8 *arg0) {
    D_80098198[0] = arg0[0]; /* PS1-layout: bytes 0 and 1 of the pair */
    D_80098199 = arg0[1];
    return *(s16 *)D_80098198;
}
