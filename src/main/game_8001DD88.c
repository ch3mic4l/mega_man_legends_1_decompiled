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

extern s16 D_80098198; /* a halfword in the gp window; its low byte and the byte after it (D_80098199) hold a pair of bytes */
extern u8 D_80098199;

/* Stores the two bytes at arg0 as the pair (D_80098198 low byte, D_80098199) and returns the halfword D_80098198. */
s16 func_8001DDC0(u8 *arg0) {
    *(u8 *)&D_80098198 = arg0[0]; /* PS1-layout: bytes 0 and 1 of the pair */
    D_80098199 = arg0[1];
    return D_80098198;
}
