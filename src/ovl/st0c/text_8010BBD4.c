#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "ovl/st0c_decls.h"

/* The step of a scene object that takes the player over for a short sequence (the same function as st10 Stg_hold_marker_hold_player; which scene it belongs to was not seen), on the
 * step byte f09 and the counter f0A (state); f03 is the variant, 0 the full one. 0 waits until Actor_end_check lets the player be set (player kind 3, step 0), 1 gives the
 * player animation 0x34 and clears the counter, 2 counts 17 frames and clears bit 1 of f00, 3 waits for the player's animation byte fA7 to go negative (animation end), starts the
 * variant's effect (Moji_start_row_message with the entry of St0c_hold_marker_message_ids) and, for the full variant, marks the record live (bit 1) and takes the player's position with y - 0xC8 as f38,
 * 4 turns the record's matrix about Y by 16 times the counter (reset to a 0x400-scaled identity first in the full variant) for as long as bit 27 of D_80098A58 is set and
 * adds 10 to the counter, else gives the player animation 0x35 and goes to 5 (full variant) or straight to 10, 5 waits for the animation end and goes to 10, which plays the
 * variant's entry of St0c_hold_marker_set_flags (Sce_flag_set), releases the player (Actor_work_clear, f184 cleared, kind bit 1 set) and removes the record (Pool_defer_classE0_free). */
void Stg_hold_marker_hold_player(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    VECTOR sc;
    u32 *m;

    switch (obj->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x34;
        obj->state = 0;
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (obj->state >= 0x11U) {
            /* f09 and f00 are read into locals first so the loads come in the original's order (f09, then f00) */
            u8 n = obj->f09 + 1;
            u32 fl = obj->f00;
            obj->state = 0;
            obj->f00 = fl & 0xFD;
            obj->f09 = n;
        } else {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            Moji_start_row_message(2, 0, St0c_hold_marker_message_ids[obj->f03], 0);
            if (obj->f03 == 0) {
                obj->f00 |= 2;
                obj->f38.x = pl->pos.x;
                obj->f38.y = pl->pos.y - 0xC8;
                obj->f38.z = pl->pos.z;
            }
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 4:
        if (D_80098A58 & 0x08000000) {
            if (obj->f03 == 0) {
                m = (u32 *)((u8 *)obj + 0x18) /* PS1-layout */;
                /* the matrix is cleared as eight words in this order (0, 2, 4, 1, 3, 5, 6, 7): typed MATRIX halfword stores change 24 listing lines and shrink the function by 16 bytes */
                m[0] = 0x1000;
                m[2] = 0x1000;
                m[4] = 0x1000;
                m[1] = 0;
                m[3] = 0;
                m[5] = 0;
                m[6] = 0;
                m[7] = 0;
                sc.vz = 0x400;
                sc.vy = 0x400;
                sc.vx = 0x400;
                ScaleMatrix((MATRIX *)m, &sc);
                RotMatrixZ(0, (MATRIX *)m);
                RotMatrixY((u32)obj->state << 4, (MATRIX *)m);
                RotMatrixX(0, (MATRIX *)m);
            }
            obj->state = obj->state + 0xA;
        } else {
            if (obj->f03 == 0) {
                pl->f448 = 0x35;
                obj->f09 = obj->f09 + 1;
            } else {
                obj->f09 = 0xA;
            }
            obj->f00 &= 0xFD;
        }
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f09 = 0xA;
        }
        break;
    case 10:
        Sce_flag_set(St0c_hold_marker_set_flags[obj->f03]);
        Actor_work_clear((u8 *)pl);
        pl->f184 = 0;
        pl->f00 |= 2;
        Pool_defer_classE0_free((u8 *)obj);
        break;
    }
}

/* f22 = (the halfword at scratchpad offset 0x2 << 3) & 0x60. */
void Stg_hold_marker_cycle_sprite_u(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}
