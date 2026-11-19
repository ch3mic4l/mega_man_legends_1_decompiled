#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
extern u32 D_8011B028[];
void func_80102FD8(ObjHdr *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(StgRec *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
extern u32 D_8011B4FC[];
void func_80105D04(ObjHdr *arg0);
extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B5F8[];
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B600[];
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B774[];
void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B780[];
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B7F4[];
void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B804[];
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B954[];
void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B978[];
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BA68[];
void func_8010971C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011BA90[];
void func_80109744(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BCD4[];
void func_8010A4F4(ObjHdr *arg0);
extern u32 D_8011BD08[];
void func_8010AB3C(StgRec *arg0);
extern u32 D_8011BD1C[];
void func_8010B0F4(StgRec *arg0);
void func_8010BEF0(StgRec *arg0);
void func_8010F5D0(StgRec *h, s32 *arg1);
extern u32 D_8011C0E0[];
void func_8010FAE0(ObjHdr *arg0);
void func_8011033C(StgRec *arg0);
void func_80110344(StgRec *arg0);
void func_80110368(StgRec *arg0);
void func_80110398(StgRec *arg0);
void func_801103A0(StgRec *arg0);
void func_801103F4(StgRec *arg0);
void func_80110414(StgRec *arg0);
extern u32 D_8011C104[];
void func_801106D8(ObjHdr *arg0);
void func_80110C0C(StgRec *arg0, StgFx *arg1);
void func_80110C4C(StgRec *arg0, StgFx *arg1);
extern u32 D_8011C128[];
void func_80110C7C(ObjHdr *arg0);
extern u32 D_8011C250[];
void func_80113088(ObjHdr *arg0);
extern u32 D_8011C288[];
void func_8011381C(ObjHdr *arg0);
extern u32 D_8011C290[];
void func_80113858(StgFx *arg0);
void func_80113A70(StgRec *arg0);
extern u32 D_8011C2B0[];
void func_80113BE0(StgFx *arg0);
extern u32 D_8011C588[];
void func_80114374(ObjHdr *arg0);
s32 func_801146A8(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void func_8011444C(StgRec *arg0);
void func_80114D30(void);
extern u32 D_8011C620[];
void func_80114D94(ObjHdr *arg0);
extern u32 D_8011C63C[];
void func_80114EC4(StgRec *arg0);
void func_80115014(StgRec *arg0);
extern u32 D_8011C648[];
void func_80116930(ObjHdr *arg0);
extern u32 D_80121230[];
void func_80116AC8(StgRec *arg0);
u8 *func_8001EAE8(u8 *arg0);
void St17_request_title_entry(s32 arg0, s32 arg1);
extern u8 D_800BBA90;
extern u8 D_80121278[];
void func_80117264(StgRec *arg0);
extern u32 D_80121A38[];
void func_80117CB0(StgRec *arg0);
void func_8011864C(StgRec *);
void func_80118654(StgRec *);
void func_801188B0(StgRec *);
void func_801188B8(StgRec *);
void func_801188C0(StgRec *arg0);
extern u8 D_80122B82;
extern u8 D_80122B81;
extern u8 D_80122B80;
extern u32 D_80121FBC[];
extern u32 D_80122B78;
void func_80118B44(s32 arg0);
extern u8 D_80122B85;
extern u8 D_80122B84;
extern u8 D_80122B83;
extern u32 D_80121FCC[];
extern u32 D_80122B7C;
void func_80118B7C(s32 arg0);
extern u32 D_80121FDC[];
void func_80118C94(StgRec *arg0);
void func_801192B4(StgRec *);
void func_801192BC(StgRec *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_6(s32 arg0);
s32 Cd_is_busy(void);
s32 func_8001D878(void);
void func_80017C30(u32);
void func_8002EE90(s32 a, s32 b);
void func_8001F158(void);
extern s16 D_80098A72;

/* Step f06 to hide and position linked objects, wait on counters and D_80098A72,
 * then queue CD requests and return through func_80017C30/func_8001F158.
 * The scene sequence and linked object kinds are not identified. */
void func_80119474(StgRec *controller) {
    StgMove *obj;

    switch (controller->f06) {
    case 0: {
        s32 clear = ~2; /* Matching form: the mask is kept in a register for both bit clears (an immediate andi 0xFD otherwise). */

        ((PL_WORK *)D_800B51B0)->f00 &= clear;
        obj = PS1_P(StgMove, controller->f24);
        *(u8 *)obj &= clear; /* PS1-layout */
        obj = PS1_P(StgMove, controller->f24); /* Matching form: the field is read twice (reusing the first pointer changes 31 listing lines and the size). */
        ((u8 *)obj)[8] += 1; /* PS1-layout */
        obj = PS1_P(StgMove, controller->f28);
        obj->pos.x = -0x1000;
        obj->pos.y = -0x2800;
        obj->pos.z = 0x400;
        obj->fix.x = 0xF0000000;
        obj->fix.y = 0xD8000000;
        obj->fix.z = 0x04000000;
        controller->f06 = controller->f06 + 1;
        return;
    }
    case 1:
        if (controller->f10 == 0x50) {
            controller->state |= 0x80;
            func_80017C30(0xE);
            controller->f05 = 2;
            controller->f06 = controller->f06 + 1;
        }
        return;
    case 2:
        if (D_80098A72 == 0) {
            func_8002EE90(4, 0x80);
            controller->f28 = 0;
            controller->f06 = controller->f06 + 1;
        }
        break;
    case 3:
        if (controller->f10 < 0xB4) {
            return;
        }
        controller->f06 = controller->f06 + 1;
        return;
    case 4:
        Cd_enqueue_6(0xB1);
        controller->f06 = controller->f06 + 1;
        return;
    case 5:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010007);
            controller->f06 = controller->f06 + 1;
        }
        break;
    case 6:
        if (func_8001D878() != 0) {
            controller->f06 = 0;
            func_80017C30(7);
            func_8001F158();
        }
        break;
    }
}

extern u8 D_80122038[];
/* A scripted-scene handler of an st17 object (caller unknown, installed through a table), stepped by f06: step 0 starts the object table D_80122038 (func_8001EAE8)
 * and advances; step 1 waits until the flag word D_80098A72 is 0, then sets f05 to 3 and clears the top bit of state; step 2 does nothing. Argument: the object record. No return value. */
void func_8011961C(StgRec *obj) {
    switch (obj->f06) {
    case 0:
        func_8001EAE8(D_80122038);
        obj->f06++;
        break;
    case 1:
        if (D_80098A72 == 0) {
            obj->f05 = 3;
            obj->state &= 0x7F;
        }
        break;
    case 2:
        break;
    }
}

void func_80119838(u8 *arg0, s32 arg1);
extern u8 D_800C3558[];
extern u8 D_8012204C[];

/* At f10 == 0, clear mask 0x02 of the object at f28, start D_8012204C
 * through func_8001EAE8 and initialize the shared controller through func_80119838.
 * The scene sequence and table roles are not identified. */
void func_801196A8(StgRec *obj) {
    u8 *temp;

    if (obj->f10 == 0) {
        temp = PS1_P(u8, obj->f28);
        *temp &= 0xFD;
        func_8001EAE8(D_8012204C);
        func_80119838(D_800C3558, 0);
    }
}

/* At f10 == 0, pass D_80122074 to func_8001EAE8.
 * The table and scene sequence are not identified. */
void func_80119700(StgRec *obj) {
    if (obj->f10 == 0) {
        func_8001EAE8(D_80122074);
    }
}

/* At f10 == 0, pass D_80122060 to func_8001EAE8.
 * The table and scene sequence are not identified. */
void func_80119738(StgRec *obj) {
    if (obj->f10 == 0) {
        func_8001EAE8(D_80122060);
    }
}

/* Empty handler; the argument is unused. */
void func_80119770(StgRec *unused_0) {}

void func_8003187C(u8 *arg0);

/* At f10 == 0, release three linked objects, reposition the f28 object and
 * reset the shared controller. At f10 == 0xC8, set state mask 0x80 and call
 * func_80017C30. The scene sequence and object kinds are not identified. */
void func_80119778(StgRec *obj) {
    u8 *linked_obj;

    if (obj->f10 == 0) {
        func_8003187C(PS1_P(u8, obj->f2C));
        obj->f2C = 0;
        func_8003187C(PS1_P(u8, obj->f30));
        obj->f30 = 0;
        func_8003187C(PS1_P(u8, obj->f34));
        linked_obj = PS1_P(u8, obj->f28);
        obj->f34 = 0;
        *(s16 *)(linked_obj + 0x16) = -0x100; /* PS1-layout */
        *(s16 *)(linked_obj + 0x14) = 0; /* PS1-layout */
        *(s16 *)(linked_obj + 0x18) = 0; /* PS1-layout */
        *(s32 *)(linked_obj + 0x1C) = 0; /* PS1-layout */
        *(u32 *)(linked_obj + 0x20) = (u32)0xFF << 0x18; /* PS1-layout */
        *(s32 *)(linked_obj + 0x24) = 0; /* PS1-layout */
        *linked_obj |= 2;
        func_80119838(D_800C3558, 3);
    }
    if (obj->f10 == 0xC8) {
        obj->state |= 0x80;
        func_80017C30(0xA);
    }
}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];
extern u16 D_800B55E8;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F2;

/* Initialize the shared stage controller from the four saved player halfwords,
 * using the supplied mode in D_800C356F. The first argument is unused. */
void func_80119838(u8 *unused_0, s32 mode) {
    D_800C356F = mode;
    D_800C356C[0] = -1;
    D_800C356E = 0x17;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
    D_800C3560[0] = D_800B55E8;
    D_800C3562[0] = D_800B55EA;
    D_800C3564[0] = D_800B55EC;
    D_800C356A[0] = D_800B55F2;
}

extern u8 D_80122B8A;
extern u8 D_80122B89;
extern u8 D_80122B88[0x10];
extern u32 D_801226AC[];
extern u32 D_80122B90;
/* Reset the first shared byte-script cursor and select its script from D_801226AC.
 * The script contents are not identified. */
void func_801198BC(s32 script_index) {
    u32 *p = &D_801226AC[script_index];

    D_80122B8A = 0;
    D_80122B89 = 0;
    D_80122B88[0] = 0;
    D_80122B90 = *p;
}

extern u8 D_80122B8D;
extern u8 D_80122B8C;
extern u8 D_80122B8B;
extern u32 D_801226D0[];
extern u32 D_80122B94;
/* Reset the second shared byte-script cursor and select its script from D_801226D0.
 * The script contents are not identified. */
void func_801198F4(s32 script_index) {
    u32 *p = &D_801226D0[script_index];

    D_80122B8D = 0;
    D_80122B8C = 0;
    D_80122B8B = 0;
    D_80122B94 = *p;
}

/* The two byte-script cursors at 0x80122B88 (PS1-layout view over D_80122B88..D_80122B94): current bytes, the two index bytes (2 and 5) and the script addresses (8 and 0xC). */
typedef struct {
    u8 f0;
    u8 f1;
    s8 idx0;
    u8 f3;
    u8 f4;
    s8 idx1;
    u8 pad[2];
    u32 script0;
    u32 script1;
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);

/* Advance the two shared byte-script cursors, stopping on 0x7E and wrapping on 0x7F.
 * Copy their current bytes into player f168/f169. The script contents are not identified. */
void func_8011992C(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgScriptCur *c = (StgScriptCur *)D_80122B88; /* PS1-layout */
    s8 t; /* matching: t stays a signed byte (widening it changes twenty listing lines, including load/store scheduling, and shrinks the function from 232 to 224 bytes) */
    s32 n;

    t = PS1_P(s8, D_80122B90)[(s8)D_80122B8A + 1];
    if (t != 0x7E) {
        if (t == 0x7F) {
            D_80122B8A = 0;
        } else {
            D_80122B8A = (s8)D_80122B8A + 1;
        }
    }
    c->f0 = PS1_P(u8, c->script0)[c->idx0];
    c->f1 = c->f0;
    /* `c->script1` is read 2 times: cached in a local it gives 9 differing lines (232 -> 228 B) (formlint) */
    t = PS1_P(s8, c->script1)[c->idx1 + 1];
    if (t != 0x7E) {
        if (t == 0x7F) {
            c->idx1 = 0;
        } else {
            c->idx1 = c->idx1 + 1;
        }
    }
    n = PS1_P(u8, c->script1)[c->idx1];
    c->f3 = n;
    pl->f168 = c->f0;
    c->f4 = n;
    pl->f169 = c->f3; /* matching form: f3 is read back from memory after the stores (the plain `n` changes the register use) */
}


/* Reset the shared stage controller, set D_800C356F from the supplied mode,
 * and clear its four shared halfwords. The controller fields retain offset names. */
void St17_request_scene_entry(s8 mode) {
    D_800C356C[0] = -1;
    D_800C356E = 0x17;
    D_800C356F = mode;
    D_800C3560[0] = 0;
    D_800C3562[0] = 0;
    D_800C3564[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
    D_800C3570[0] = D_800C3571[0] = 0xFF;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A full-screen semi-transparent tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE) at +0x28 in the primitive buffer (pointer in
 * scratchpad 0x70), both linked at the head of the display buffer's ordering table; red is 0 on some frames (scratchpad 0x2 bits). */
void St17_draw_screen_tint(void) {
    TILE *tile;
    DR_MODE *draw_mode;
    StgDB *display;
    u32 timing_flags;
    u8 *prim_base;

    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    timing_flags = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    tile->w = 0x140;
    tile->y0 = 0; /* Matching form: y0 before x0 (the other order changes two lines). */
    tile->x0 = 0;
    tile->h = 0xF0;
    if ((timing_flags & 0x10) ? (timing_flags & 7) : (timing_flags & 3)) {
        tile->r0 = 0;
    } else {
        tile->r0 = 0x64;
    }
    tile->g0 = 0x64;
    tile->b0 = 0x64;
    tile->code |= 2;
    prim_base = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    draw_mode = (DR_MODE *)(prim_base + 0x28); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(draw_mode);
    SetDrawMode(draw_mode, 0, 0, 0x4F, 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    display = PS1_P(StgDB, D_80098934[0]);
    addPrim(&display->ot, tile);
    addPrim(&display->ot, draw_mode);
}

/* Empty handler; the argument is unused. */
void func_80119BD4(StgRec *unused_0) {}
extern u8 D_801226F0[];
extern u8 D_80122A04[0x18];

u8 * func_80105530(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);
void St17_draw_screen_tint(void);

/* At selected f10 values, reset the controller, start a table, spawn records or
 * advance linked object state; always draw through St17_draw_screen_tint.
 * The scene sequence and spawned record kinds are not identified. */
void func_80119BDC(StgRec *record) {
    u8 *obj;

    switch (record->f10) {
    case 0:
        St17_request_scene_entry(0);
        obj = PS1_P(u8, record->f24);
        obj[0] &= 0xFD; /* PS1-layout */
        obj = PS1_P(u8, record->f24); /* matching form: f24 read twice (a cached local changes 22 lines and shrinks the function from 332 to 316 B) */
        obj[8] += 1; /* PS1-layout */
        func_8001EAE8(D_801226F0);
        func_8002EE90(0x60, 0x80);
        break;
    case 1:
        func_80105530((u16 *)D_80122A04, 4, 1, 0x14, -3, 0);
        func_80105530((u16 *)(D_80122A04 + 8), 5, 2, 0x14, -4, 0);
        func_80105530((u16 *)(D_80122A04 + 0x10), 0xA, 3, 0x14, -6, 0);
        break;
    case 21:
    case 31:
        obj = PS1_P(u8, record->f28);
        obj[8] += 1; /* PS1-layout */
        break;
    }
    St17_draw_screen_tint();
}
extern u8 D_80122704[];
extern u16 D_80122A1C[];

/* A scripted-scene handler of an st17 object (caller unknown, installed through a table), stepped by the counter f10: at 0 it frees the object at f28 (func_8003187C), starts the object
 * table D_80122704 (func_8001EAE8) and calls func_8002EE90(0x60, 0x80) (meaning unknown); at 1 it makes two func_80105530 records from D_80122A1C; other values do nothing. Always ends with St17_draw_screen_tint.
 * Argument: the object record. No return value. */
void func_80119D28(StgRec *obj) {
    switch (obj->f10) {
    case 0:
        func_8003187C(PS1_P(u8, obj->f28));
        func_8001EAE8(D_80122704);
        func_8002EE90(0x60, 0x80);
        break;
    case 1:
        func_80105530(D_80122A1C, 0xA, 3, 0x14, -5, 0);
        func_80105530(D_80122A1C + 4, 5, 1, 0x14, -6, 0);
        break;
    case 2:
        break;
    }
    St17_draw_screen_tint();
}

extern u8 D_80122718[];
extern s32 D_80122A2C[];

/* Use f10 to release a linked object, start D_80122718, spawn a record or
 * advance the f30 object; always draw through St17_draw_screen_tint. The scene sequence is unknown. */
void func_80119DE8(StgRec *obj) {
    u8 *temp;

    switch (obj->f10) {
    case 0:
        func_8003187C(PS1_P(u8, obj->f2C));
        func_8001EAE8(D_80122718);
        func_8002EE90(0x60, 0x80);
        break;
    case 1:
        func_80105530((u16 *)D_80122A2C, 0xA, 3, 0x14, -5, 0);
        break;
    case 20:
        temp = PS1_P(u8, obj->f30);
        temp[8] += 1; /* PS1-layout */
        break;
    }
    St17_draw_screen_tint();
}

extern u8 D_80122740[0x28];
extern s32 D_80122B98;

/* Step f06 through linked-object changes, a counter wait and a D_80098A72 wait,
 * then start two entries of D_80122740 and call func_8001F158.
 * The scene sequence and table roles are not identified. */
void func_80119EB8(StgRec *record) {
    u8 *obj;

    switch (record->f06) {
    case 0:
        func_8003187C(PS1_P(u8, record->f30));
        St17_request_scene_entry(3);
        obj = PS1_P(u8, record->f24);
        obj[0] |= 2; /* PS1-layout */
        obj = PS1_P(u8, record->f24); /* Matching form: the field is read twice (one read for both stores changes the listing). */
        obj[8] += 1; /* PS1-layout */
        func_8002EE90(0x60, 0x80);
        record->f06 = record->f06 + 1;
        return;
    case 1:
        if (record->f10 == 0xAA) {
            D_80122B98 |= 0x80;
            func_80017C30(0xF);
            record->f06 = record->f06 + 1;
        }
        return;
    case 2:
        if (D_80098A72 == 0) {
            func_8003187C(PS1_P(u8, record->f24));
            record->state = 0x1E;
            record->f06 = record->f06 + 1;
        }
        break;
    case 3:
        if (record->state != 0) {
            record->state = record->state - 1;
            return;
        }
        func_8001EAE8(D_80122740);
        func_8001EAE8(D_80122740 + 0x14);
        func_80017C30(7);
        record->f06 = 0;
        func_8001F158();
        break;
    }
}

u8 *func_80031618(void);

/* Start-up of the stage-17 object. Step 0 places the player (kind 3, the saved position, angle and fixed-point position), sets its
 * flags, binds it to the object at f28, runs func_801198BC/func_801198F4 with 0 and spawns ten effects (kind 1: one of type 0x12, then
 * nine of type 0x16 numbered 0..8 in f0C), then advances; step 1 waits until D_80098A72 is 0, clears bit 0x80 of D_80122B98 and
 * advances; step 2 does nothing. Every step ends in func_8011992C. Argument: the object record. No return value. */
void func_8011A030(StgRec *obj) {
    StgFx *fx;
    s32 i;

    switch (obj->f06) {
    case 0: {
        PL_WORK *pl = (PL_WORK *)D_800B51B0;

        pl->kind = 3;
        pl->f09 = 1; /* stored here, not where the asm stores it (after savedRot.y): that order changes 10 lines (the 1 loads after 0x800) */
        pl->savedPos.x = 0xA40;
        pl->savedPos.y = -0x186B;
        pl->savedPos.z = -0xB3C;
        pl->savedFix.x = 0x0A400000;
        pl->savedFix.y = 0xE7950000;
        pl->savedFix.z = 0xF4C40000;
        pl->savedRot.y = 0x800;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f448 = 0x84;
        pl->f76 = 1;
        pl->f74 = 0;
        pl->f00 |= 3;
        pl->fBD |= 0x10;
        /* fixed store order: f170 first changes 7 lines (its store moves above the f00 read) */
        pl->fC0 = obj->f28;
        pl->f170 = 0;
        func_801198BC(0);
        func_801198F4(0);
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x12;
        }
        for (i = 0; i < 9; i++) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x16;
                fx->f0C = i;
            }
        }
        obj->f06++;
        break;
    }
    case 1:
        if (D_80098A72 == 0) {
            D_80122B98 &= ~0x80;
            obj->f06++;
        }
        break;
    case 2: /* kept: without it the compare tree takes case 0 as its root (22 lines) */
        break;
    }
    func_8011992C();
}

void func_8011992C(void);
extern u8 D_800B55F8;

/* At selected f10 values, advance linked object states or select shared byte scripts.
 * Always step those scripts through func_8011992C. The scene sequence is not identified. */
void func_8011A210(StgRec *obj) {
    u8 *temp;

    switch (obj->f10) {
    case 0:
        temp = PS1_P(u8, obj->f28);
        temp[8] += 1; /* PS1-layout */
        temp = PS1_P(u8, obj->f2C);
        temp[8] += 1; /* PS1-layout */
        break;
    case 0xA:
        func_801198BC(3);
        break;
    case 0x1E:
        temp = PS1_P(u8, obj->f2C);
        temp[8] += 1; /* PS1-layout */
        break;
    case 0xA0:
        D_800B55F8 = 0x83;
        func_801198BC(1);
        func_801198F4(1);
        break;
    case 0xD2:
        func_801198BC(2);
        func_801198F4(2);
        break;
    }
    func_8011992C();
}

/* Empty handler; the argument is unused. */
void func_8011A2F4(StgRec *unused_0) {}

extern u8 D_80122B9C;
extern u8 D_800B5320;
extern u32 D_800BC7F0;
extern u8 D_801226DC[];
extern u8 D_80122768[];
extern u8 D_801227C4[];
s32 func_80042238(u8 *);
void func_8001E6C0(s32, s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);

/* Stage step on f05 that takes hold of the player (D_800B51B0): step 0 clears bit 1 of the player's f00, moves D_800B5320 into
 * D_80122B9C and clears it, calls func_8002EE90(0x7E, 0x80) and func_8001E6C0(0, 0, 0), sets D_800BC7F0 to the address of D_80122768 and the word at +0xA4 of
 * the record to the address of D_801227C4, clears the word at +0xC, calls func_8001EAE8(D_801226DC) and goes to step 1; step 1 waits
 * for func_80042238 on the player, calls func_80017C30(1) and goes to step 2; step 2 waits for D_80098A72 to be 0, clears D_80122B98,
 * queues Cd_enqueue_4_id(0x20010005), resets f05, f06 and f07 and moves f04 on. Every call ends with func_8001EC0C and func_8001F070.
 * What the tables and the stage are was not seen. */
void func_8011A2FC(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 saved_mode;

    switch (obj->f05) {
    case 0:
        pl->f00 &= 0xFD;
        saved_mode = D_800B5320;
        D_800B5320 = 0;
        D_80122B9C = saved_mode;
        func_8002EE90(0x7E, 0x80);
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80122768);
        *(u32 *)((u8 *)obj + 0xA4) = PS1_A(D_801227C4); /* PS1-layout */
        *(s32 *)((u8 *)obj + 0xC) = 0; /* PS1-layout */
        func_8001EAE8(D_801226DC);
        obj->f05 = obj->f05 + 1;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            func_80017C30(1);
            obj->f05 = obj->f05 + 1;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            D_80122B98 = 0;
            Cd_enqueue_4_id(0x20010005);
            obj->f05 = 0;
            obj->f06 = 0;
            obj->f07 = 0;
            obj->f04 = obj->f04 + 1;
        }
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F1DC(void);
extern u32 D_800BC7F0;
extern u8 D_801227D4[];
extern u32 D_80122A34[];

/* Step f05 to install a controller table after func_8001D878 succeeds, then
 * run its handler until completion while calling func_8001EC0C/func_8001F070.
 * The table and sequence roles are not identified. */
void func_8011A44C(StgRec *obj) {
    switch (obj->f05) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_801227D4);
            ((StgHdlRec *)obj)->fA4 = PS1_A(D_80122A34); /* PS1-layout: the word at 0xA4 overlaps StgRec's fA4 byte */
            obj->f05 = obj->f05 + 1;
        }
        break;
    case 1:
        if (obj->f08 != 0xFF) {
            if (func_8001DE84() != 0 && !(D_80122B98 & 0x80)) {
                D_80122B98 = 1;
                obj->f05 = 0;
                obj->f04 = obj->f04 + 1;
            }
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)obj)->fA4)[1])(obj);
        } else {
            obj->f05 = 0;
            obj->f04 = obj->f04 + 1;
        }
        func_8001EC0C();
        break;
    }
    func_8001F070();
}

void Cd_enqueue_2(s32, s32, s32);
void func_8001D974(void);
void func_8001DA8C(u32);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
extern s8 D_800A395C;

/* Step f05 to queue a CD request, configure the shared stage controller and wait
 * for its completion. Update player fields, set scene flag 0x2A and clear f00.
 * The scene sequence is not identified. */
void func_8011A574(StgRec *obj) {
    PL_WORK *pl;

    switch (obj->f05) {
    case 0:
        Cd_enqueue_2(0, 1, 0);
        obj->f05 = obj->f05 + 1;
        return;
    case 1:
        D_800C356C[0] = 1;
        D_800C356E = 0x1B;
        D_800C356F = 8;
        D_800C3560[0] = 0x70;
        D_800C3562[0] = -1;
        D_800C3564[0] = 0xD8;
        D_800C356A[0] = 0xC00;
        D_800C3571[0] = 0xA;
        D_800C356D[0] = 0;
        D_800C3570[0] = 2;
        obj->f05 = obj->f05 + 1;
        return;
    case 2:
        if (D_800C356C[0] == 2) {
            func_8003697C();
            pl = (PL_WORK *)D_800B51B0;
            func_80042314((u8 *)pl);
            pl->f168 = 0;
            pl->f169 = 0;
            D_800A395C = 1;
            pl->f00 |= 3;
            pl->f170 = D_80122B9C;
            func_80039820();
            D_800C356C[0] = D_800C356C[0] + 1;
            func_8001D974();
            func_8001DA8C(0x2A);
            obj->f00 = 0;
        }
        return;
    }
}

extern u32 D_80122A7C[];

/* Runs the handler of a stage record: calls the function that the table D_80122A7C holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_8011A710(StgRec *obj) {
    PS1_FN(StgFn, D_80122A7C[obj->f04])(obj);
}
