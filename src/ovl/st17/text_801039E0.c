#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "scene.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *arg0);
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
/* The object a swaying part watches (PS1-layout: the byte at 0x09 is its phase, the signed byte at 0x0E a request; only the fields seen). */
typedef struct {
    u8 pad0[0x9];
    u8 f9;          /* 0x09 */
    u8 padA[0x4];
    s8 fE;          /* 0x0E */
    u8 padF;
} StgSwaySrc;
PS1_LAYOUT(StgSwaySrc, 0x10);

/* The record handed to func_801039E0 as the second argument (PS1-layout: offsets in the comments; only the fields seen). */
typedef struct {
    u32 src;        /* 0x00, address of a StgSwaySrc (PS1_P) */
    u16 f4;         /* 0x04, flag bits */
    u16 f6;         /* 0x06 */
    u8 pad8[0x6];
    s16 fE;         /* 0x0E, step counter */
    s16 f10;        /* 0x10 */
    s16 f12;        /* 0x12 */
    s16 f14;        /* 0x14 */
    s16 f16;        /* 0x16 */
    u8 pad18[0x4];
    s16 f1C;        /* 0x1C */
    u8 pad1E[0x2];
} StgSwayRec;
PS1_LAYOUT(StgSwayRec, 0x20);

void func_801039E0(StgRec *arg0, s32 *arg1) {
    StgSwayRec *st = (StgSwayRec *)arg1;

    if (arg0->f0B != 0 && arg0->f0B < 6 && PS1_P(StgSwaySrc, st->src)->fE > 0) {
        arg0->f0B = 6;
    }
    switch (arg0->f0B) {
    case 0:
        arg0->f44 = 0;
        st->fE = 0;
        st->f10 = 0;
        arg0->f0B++;
        /* fallthrough */
    case 1:
        if (PS1_P(StgSwaySrc, st->src)->f9 == 2) {
            arg0->f0B++;
        }
        break;
    case 2:
        arg0->pos.z -= 0x80;
        st->fE++;
        if (st->fE == 0x60) {
            arg0->pos.y = 0;
            switch (arg0->f0C) { /* case 1 and case 2 keep identical bodies apart: the jump table has a separate arm for each */
            case 1:
                arg0->pos.z = 0xA00;
                break;
            case 0:
                arg0->pos.z = 0x800;
                break;
            case 2:
                arg0->pos.z = 0xA00;
                break;
            case 3:
            case 4:
                arg0->pos.z = 0xC00;
                break;
            }
            if (arg0->f0C == 0) {
                st->fE = 0;
                st->f10 = 0x10;
            } else if (arg0->f0C >= 1 && arg0->f0C < 3) {
                st->fE = 8;
                st->f10 = 8;
            } else {
                st->fE = 0x10;
                st->f10 = 0;
            }
            arg0->f0B++;
        }
        break;
    case 3:
        if (st->fE != 0) {
            st->fE--;
        } else {
            arg0->f0B++;
        }
        break;
    case 4:
        arg0->pos.y -= 0x10;
        if (arg0->pos.y < -0x7FF) {
            arg0->pos.y = -0x800;
            arg0->f0B++;
        } else if (arg0->f46 >= 3) {
            arg0->f46--;
        }
        break;
    case 5:
        if (st->f10 == 0) {
            arg0->f0B = 8;
        } else {
            st->f10--;
        }
        break;
    case 6:
        if (PS1_P(StgSwaySrc, st->src)->fE == 2) {
            arg0->f0B++;
        }
        break;
    case 7:
        arg0->pos.y = 0; /* stored, then stored again below: the original does both */
        switch (arg0->f0C) { /* case 1 and case 2 keep identical bodies apart: the jump table has a separate arm for each */
        case 1:
            arg0->pos.z = 0xA00;
            break;
        case 0:
            arg0->pos.z = 0x800;
            break;
        case 2:
            arg0->pos.z = 0xA00;
            break;
        case 3:
        case 4:
            arg0->pos.z = 0xC00;
            break;
        }
        arg0->pos.y = -0x800;
        arg0->f0B++;
        break;
    case 8:
        if (PS1_P(StgSwaySrc, st->src)->f9 == 3) {
            st->fE = 0x80;
            arg0->f46 = 4;
            switch (arg0->f0C) {
            case 0:
                arg0->f44 = 0;
                arg0->f48 = 0;
                break;
            case 1:
                arg0->f44 = 4;
                arg0->f48 = 0;
                break;
            case 2:
                arg0->f44 = -4;
                arg0->f48 = 4;
                break;
            case 3:
                arg0->f44 = 8;
                arg0->f48 = 4;
                break;
            case 4:
                arg0->f44 = -8;
                arg0->f48 = 8;
                break;
            }
            arg0->f0B++;
        }
        break;
    case 9:
        if (st->fE == 0) {
            arg0->f44 = 0;
            arg0->f48 = 0;
            arg0->f46 = 0;
            arg0->f0B++;
        } else {
            arg0->pos.x += arg0->f44;
            arg0->pos.y += arg0->f46;
            arg0->pos.z += arg0->f48;
            st->fE--;
        }
        break;
    case 10:
        st->f4 |= 2;
        arg0->f48 = 0;
        arg0->f46 = 0;
        arg0->f44 = 0;
        st->f16 = 0;
        st->f14 = 0;
        st->f12 = 0;
        st->fE = 0;
        st->f10 = arg0->f0C * 64; /* a multiply: << 6 re-extends the signed byte (sll 24, sra 18) */
        arg0->f0B++;
        break;
    case 11:
        if (st->f10 == 0) {
            func_8001A050(0x1A0, &arg0->pos);
            arg0->f48 = 0;
            st->f1C = st->f6 & 0xF00;
            arg0->f0B = 0;
            arg0->state++;
        } else {
            arg0->f48 = -8;
            st->f10--;
        }
        arg0->pos.z += arg0->f48;
        break;
    }
    arg0->f1C = (u32)(s32)arg0->pos.x << 16;
    arg0->f20 = (u32)(s32)arg0->pos.y << 16;
    arg0->f24 = (u32)(s32)arg0->pos.z << 16;
}

/* The record handed to func_80103E6C as the second argument (PS1-layout: offsets in the comments; only the fields seen). */
typedef struct {
    u8 pad0[0x4];
    u16 f4;         /* 0x04, flag bits */
    u16 f6;         /* 0x06 */
    u8 pad8[0x6];
    s16 fE;         /* 0x0E, step counter */
    s16 f10;        /* 0x10 */
    u8 pad12[0x4];
    s16 f16;        /* 0x16 */
    s16 f18;        /* 0x18 */
    s16 f1A;        /* 0x1A, radius */
    s16 f1C;        /* 0x1C, angle */
    s16 f1E;        /* 0x1E, angle step */
} StgSwingRec;
PS1_LAYOUT(StgSwingRec, 0x20);

void func_80103E6C(StgRec *arg0, s32 *arg1) {
    StgSwingRec *st = (StgSwingRec *)arg1;
    s16 z;

    switch (arg0->f0B) {
    case 0:
        st->fE = 0;
        st->f10 = 0;
        st->f1A = 0;
        st->f16 = 0;
        st->f18 = 0;
        if (st->f6 & 1) {
            st->f1E = (st->f6 >> 2) & 7;
        } else {
            st->f1E = -((st->f6 >> 4) & 7);
        }
        arg0->f0B++;
        /* fallthrough */
    case 1:
        if (st->fE < 0x140) {
            switch (st->fE) {
            case 0x0:
                st->f16 = -1;
                st->f18 = 0x14; /* same store as case 0x100, kept apart so the case bodies keep their layout */
                break;
            case 0x60:
                st->f18 = -0x14;
                break;
            case 0x80:
                st->f16 = 1;
                break;
            case 0xA0:
                st->f4 |= 0x40;
                break;
            case 0xC0:
            case 0x20:
                st->f16 = 0;
                break;
            case 0xE0:
            case 0x40:
                st->f18 = 0;
                break;
            case 0x100:
                st->f18 = 0x14;
                break;
            case 0x120:
                st->f16 = -1;
                break;
            }
            st->f1C += st->f1E;
            st->fE++;
        } else {
            st->f16 = 0;
            st->f18 = 0;
            st->f4 |= 0x40;
            if ((s8)arg0->f0E < 3 && (s8)arg0->f0F != 0) {
                arg0->state++;
            }
            arg0->f0B = 0;
        }
        break;
    }
    arg0->f48 += st->f16;
    arg0->pos.z += arg0->f48;
    st->f1A += st->f18;
    arg0->pos.x = (st->f1A * rsin(st->f1C)) >> 0xC;
    arg0->pos.y = ((st->f1A * rcos(st->f1C)) >> 0xC) - 0x600;
    arg0->f44 = ((StgMove *)arg0)->pos2.x < arg0->pos.x ? 1 : -1;
    if (st->f4 & 0x40) {
        if (st->fE == 0xA1) {
            arg0->pos.y = -0x600;
            z = -0x800;
        } else {
            arg0->pos.y = -0x600;
            z = 0x800;
        }
        arg0->pos.x = 0;
        arg0->pos.z = z; /* z chosen in the arms and stored after x: the original's store order */
        st->f4 &= 0xFFBF;
    }
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    if (arg0->pos.z < 0x300) {
        st->f4 &= 0xFFF7;
    } else if ((st->f6 & 1) && arg0->pos.y < -0x600) {
        st->f4 |= 8;
    }
    if ((u32)arg0->f80 <= 0x8FFFFU) {
        if (!(st->f4 & 0x80)) {
            st->f4 |= 0x80;
            func_8001A050(0x150, &arg0->pos);
        }
    }
    if ((u32)arg0->f80 > 0x240000U) {
        st->f4 &= 0xFF7F;
    }
}

typedef struct {
    u32 link;       /* 0x00, address of the linked object (a StgRec) */
    u16 flags;      /* 0x04 */
    u8 pad6[0x8];
    s16 fE;         /* 0x0E, step counter */
    s16 f10;        /* 0x10 */
    s16 f12;        /* 0x12, velocity x */
    s16 f14;        /* 0x14, velocity y */
    s16 f16;        /* 0x16, velocity z */
} StgMotion;
PS1_LAYOUT(StgMotion, 0x18);

void func_8010421C(StgRec *arg0, s32 *h) {
    StgMotion *arg1 = (StgMotion *)h; /* the table passes the motion record as s32 * */
    s32 dir;

    switch (arg0->f0B) {
    case 0:
        arg1->f10 = 0;
        arg1->fE = 0;
        arg1->flags &= 0xFFF7;
        arg0->f48 = 0;
        arg0->f46 = 0;
        arg0->f44 = 0;
        arg0->f0B++;
        /* fallthrough */
    case 1:
        if (arg1->fE < 0x40) {
            switch (arg1->fE) {
            case 0:
                /* f0D is read in each arm: caching it in a local changes 82 lines and shrinks the function from 636 to 604 bytes */
                if (arg0->f0D == 0) {
                    dir = -1;
                } else {
                    dir = 1;
                }
                arg1->f14 = -1;
                arg1->f12 = dir;
                arg1->f16 = 2;
                break;
            case 0xC:
                arg1->f16 = 0;
                break;
            case 0x10:
                arg1->f12 = 0;
clear_vy: /* shared with the case 8 of the step-3 switch below */
                arg1->f14 = 0;
                break;
            case 0x20:
                arg1->f14 = 1;
                break;
            case 0x30:
                if (arg0->f0D == 0) {
                    dir = 1;
                } else {
                    dir = -1;
                }
                arg1->f12 = dir;
                goto clear_vy; /* shared tail: the original jumps into the step-1 switch, one copy of the code */
            case 0x34:
                arg1->f16 = -2;
                break;
            }
            arg1->fE++;
        } else {
            arg1->f12 = 0;
            arg1->f14 = 0;
            arg1->f16 = 0;
            PS1_P(StgRec, arg1->link)->f0F--;
            arg0->f0B++;
        }
        break;
    case 2:
        if ((s8)PS1_P(StgRec, arg1->link)->f0F <= 0) {
            arg1->fE = 0;
            arg0->f0B++;
        }
        break;
    case 3:
        if (arg1->fE < 0x28) {
            switch (arg1->fE) {
            case 0:
                if (arg0->f0D == 0) {
                    dir = 1;
                } else {
                    dir = -1;
                }
                arg1->f14 = dir;
                break;
            case 8:
                goto clear_vy; /* shared tail with the 0x30 and 0x10 arms of the step-1 switch */
            case 0x20:
                if (arg0->f0D == 0) {
                    dir = -1;
                } else {
                    dir = 1;
                }
                arg1->f14 = dir;
                break;
            }
            arg1->fE++;
        } else {
            arg1->f14 = 0;
            arg0->f0B++;
        }
        break;
    case 4:
        arg0->f0B = 0;
        arg0->state++;
        break;
    }
    arg0->f44 += arg1->f12;
    arg0->f46 += arg1->f14;
    arg0->f48 += arg1->f16;
    arg0->pos.x += arg0->f44;
    arg0->pos.y += arg0->f46;
    arg0->pos.z += arg0->f48;
    arg0->f1C = (u32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)arg0->pos.y << 0x10;
    *(u32 *)((u8 *)arg0 + 0x24) = (u32)arg0->pos.z << 0x10; /* PS1-layout */
}

/* The record handed to func_80104498, func_80104BBC and func_80104D78 as the second argument (PS1-layout: offsets in the comments; only the fields seen). */
typedef struct {
    u8 pad0[0x4];
    u16 f4;         /* 0x04, flag bits */
    u16 f6;         /* 0x06 */
    u8 pad8[0x6];
    s16 fE;         /* 0x0E, step counter */
    u8 pad10[0x2];
    s16 f12;        /* 0x12 */
    s16 f14;        /* 0x14 */
    s16 f16;        /* 0x16 */
    u8 pad18[0x2];
    s16 f1A;        /* 0x1A */
    u8 pad1C[0x4];
    s16 f20;        /* 0x20 */
    s16 f22;        /* 0x22 */
    s16 f24;        /* 0x24 */
} StgStepRec;
PS1_LAYOUT(StgStepRec, 0x26);

void func_80104BBC(StgRec *arg0, s32 *arg1);
void func_80104D78(StgRec *arg0, s32 *arg1);

void func_80104498(StgRec *arg0, s32 *arg1) {
    StgStepRec *st = (StgStepRec *)arg1;

    switch (arg0->f0B) {
    case 0:
        st->fE = 0;
        st->f12 = 0;
        st->f14 = 0;
        st->f16 = 0;
        if (arg0->pos.x < 0) {
            st->f20 = 0x300;
            st->f22 = arg0->pos.y - 0x200;
        } else {
            st->f20 = -0x300;
            st->f22 = arg0->pos.y + 0x200;
        }
        st->f24 = arg0->pos.z;
        st->f1A = st->f6 & 1;
        arg0->f0B++;
        /* fallthrough */
    case 1:
        /* The record goes through st, not arg1: with arg1 cc1 reuses the incoming a1 and drops the move into a1. */
        if (st->f1A == 0) {
            func_80104BBC(arg0, (s32 *)st);
        } else {
            func_80104D78(arg0, (s32 *)st);
        }
        break;
    case 2:
        if (st->fE < 0x50) {
            switch (st->fE) {
            case 0x0:
                if (arg0->pos.x < 0) {
                    st->f12 = 1;
                    st->f14 = 0;
                    st->f20 = 0x300;
                    st->f22 = arg0->pos.y - 0x200;
                } else {
                    st->f12 = -1;
                    st->f14 = 0;
                    st->f20 = -0x300;
                    st->f22 = arg0->pos.y + 0x200;
                }
                st->f24 = arg0->pos.z;
                break;
            case 0x8:
                st->f4 |= 8;
                break;
            case 0x20:
                st->f12 = 0;
                if (arg0->pos.x < 0) {
                    st->f14 = -1;
                } else {
                    st->f14 = 1;
                }
                break;
            case 0x30:
                if (arg0->pos.x >= 0) {
                    st->f12 = -1;
                } else {
                    st->f12 = 1;
                }
                st->f14 = 0;
                break;
            case 0x40:
                if (arg0->pos.x < 0) {
                    st->f14 = -1;
                } else {
                    st->f14 = 1;
                }
                break;
            case 0x48:
                st->f4 &= 0xFFF7;
                break;
            }
            st->fE++;
        } else {
            st->f12 = 0;
            st->f14 = 0;
            st->f16 = 0;
            st->fE = 0;
            st->f4 |= 0x40;
            arg0->f0B = 0;
        }
        break;
    }
    arg0->f44 += st->f12;
    arg0->f46 += st->f14;
    arg0->f48 += st->f16;
    arg0->pos.x += arg0->f44;
    arg0->pos.y += arg0->f46;
    arg0->pos.z += arg0->f48;
    if (st->f4 & 0x40) {
        arg0->pos.x = st->f20;
        arg0->pos.y = st->f22;
        arg0->pos.z = st->f24;
        st->f4 &= 0xFFBF;
    }
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    if ((u32)arg0->f80 <= 0x8FFFFU) {
        if (!(st->f4 & 0x80)) {
            st->f4 |= 0x80;
            func_8001A050(0x150, &arg0->pos);
        }
    }
    if ((u32)arg0->f80 > 0x240000U) {
        st->f4 &= 0xFF7F;
    }
}

/* Damage handler of a stage object: the hit word at +0x28 of the block arg1 holds the damage in its low 24 bits and the kind
 * of hit in its top bits (0x18000000: struck by the player's attack). The damage comes off the hit points f6E (the old value
 * goes to fB2); at zero or below the block's flags get the bits 0x11; plays the sound 0xA0 and flashes (f15E = 0x7FFF); other
 * hits play 0xA3. Bit 4 of the block's flag halfword at +4 is set when there was damage and cleared when there was none. */
void func_8010483C(StgRec *obj, u8 *blk) {
    u32 hit_word;
    u32 damage;
    u16 hp; /* a u16 local: as a u32 or an s32, 1 differing line (formlint) */
    u32 flags;

    hit_word = *(u32 *)(blk + 0x28); /* PS1-layout */
    damage = hit_word & 0x00FFFFFF; /* the low 24 bits: the damage */
    if (damage != 0) {
        if (hit_word & 0x18000000) {
            obj->fB2 = obj->f6E; /* f6E is read twice: cached in a local it gives 5 differing lines (formlint) */
            hp = obj->f6E - damage;
            obj->f6E = hp;
            if ((s16)hp <= 0) {
                *(u16 *)(blk + 4) = (*(u16 *)(blk + 4) & 0xFFF5) | 0x11; /* PS1-layout */
            }
            func_8001A050(0xA0, &obj->pos);
            obj->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &obj->pos);
        }
        flags = *(u16 *)(blk + 4) | 4; /* PS1-layout */
    } else {
        flags = *(u16 *)(blk + 4) & 0xFFFB; /* PS1-layout */
    }
    *(u16 *)(blk + 4) = flags; /* PS1-layout */
}

void func_80104B34(s16 *arg0);

void func_80104900(void *arg0, void *arg1) {
    s32 fix[4];
    u16 pos[4]; /* the rounded position (func_80030150 writes x, y, z); read back as halfwords */
    VECTOR off;
    s32 made;
    StgRec *o;

    made = 0;
    Offset_rotate_y(fix, ((StgRec *)arg0)->f56, 0x600, 0, 0);
    func_80030150(fix, (s16 *)pos);
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        o->f00 = 3;
        o->f02 = 1;
        o->f04 = 0;
        o->f0F = 0x34;
        Offset_rotate_y((s32 *)&off, ((StgRec *)arg0)->f56, 0xC80, 0xD00, 0x440);
        *(VECTOR *)((u8 *)o + 0x1C) = off; /* PS1-layout: the four words at 0x1C, copied whole */
        o->f1C += ((StgRec *)arg0)->f1C;
        o->f20 += ((StgRec *)arg0)->f20;
        o->f24 += ((StgRec *)arg0)->f24;
        func_80030150((s32 *)((u8 *)o + 0x1C), (s16 *)&o->pos); /* PS1-layout */
        made = 1;
        o->f44 = (u32)pos[0] << 8;
        o->f46 = 0;
        o->f48 = (u32)pos[2] << 8;
        o->f4A = 0;
        o->f50 = 0; /* rotation zeroed z, y, x: this store order matches; x/y/z moves four lines */
        o->f4E = 0;
        o->f4C = 0;
        func_80104B34((s16 *)&o->pos);
    }
    /* the second spawn repeats the first with the opposite offset (-0x440), written out as the original has it */
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        o->f00 = 3;
        o->f02 = 1;
        o->f04 = 0;
        o->f0F = 0x34;
        Offset_rotate_y((s32 *)&off, ((StgRec *)arg0)->f56, 0xC80, 0xD00, -0x440);
        *(VECTOR *)((u8 *)o + 0x1C) = off; /* PS1-layout: the four words at 0x1C, copied whole */
        o->f1C += ((StgRec *)arg0)->f1C;
        o->f20 += ((StgRec *)arg0)->f20;
        o->f24 += ((StgRec *)arg0)->f24;
        func_80030150((s32 *)((u8 *)o + 0x1C), (s16 *)&o->pos); /* PS1-layout */
        made = 1;
        o->f44 = (u32)pos[0] << 8;
        o->f46 = 0;
        o->f48 = (u32)pos[2] << 8;
        o->f4A = 0;
        o->f50 = 0; /* rotation zeroed z, y, x: this store order matches; x/y/z moves four lines */
        o->f4E = 0;
        o->f4C = 0;
        func_80104B34((s16 *)&o->pos);
    }
    if (made != 0) {
        /* o is the second spawn (NULL if only the first succeeded), as in the original */
        func_8001A050(0xD0, &o->pos);
    }
}

u32 *func_8002D464(void);

void func_80104B34(s16 *arg0) {
    u32 *temp_v0;

    temp_v0 = func_8002D464();
    temp_v0[1] = 0x2C808080;
    temp_v0[2] = (u32)(u16)arg0[0] | ((u32)arg0[1] << 0x10);
    temp_v0[4] = (s32)arg0[2];
    temp_v0[7] = 0x5FC0;
    temp_v0[9] = 0x5FDF;
    temp_v0[6] = 0x40;
    temp_v0[3] = 0x3D0840C0;
    temp_v0[5] = 0xE40DF;
    temp_v0[8] = 8;
}

void func_80104BBC(StgRec *arg0, s32 *arg1) {
    if (((StgStepRec *)arg1)->fE < 0x8A) {
        switch (((StgStepRec *)arg1)->fE) {
        case 0x0:
            ((StgStepRec *)arg1)->f12 = 0;
            ((StgStepRec *)arg1)->f14 = 0;
            ((StgStepRec *)arg1)->f16 = -4;
            break;
        case 0x15:
            ((StgStepRec *)arg1)->f16 = 0;
            break;
        case 0x30:
            ((StgStepRec *)arg1)->f16 = 4;
            ((StgStepRec *)arg1)->f4 |= 8;
            break;
        case 0x5A:
            ((StgStepRec *)arg1)->f16 = 0;
            ((StgStepRec *)arg1)->f4 &= 0xFFF7;
            ((StgStepRec *)arg1)->f14 = arg0->pos.x < 0 ? 1 : -1;
            break;
        case 0x75:
            ((StgStepRec *)arg1)->f16 = -4;
            break;
        case 0x31:
            ((StgStepRec *)arg1)->f12 = arg0->pos.x < 0 ? 4 : -4;
            break;
        case 0x49:
            ((StgStepRec *)arg1)->f12 = arg0->pos.x > 0 ? -4 : 4;
            break;
        case 0x41:
        case 0x59:
            ((StgStepRec *)arg1)->f12 = 0;
            break;
        case 0x6A:
            ((StgStepRec *)arg1)->f14 = 0;
            break;
        case 0x7A:
            ((StgStepRec *)arg1)->f14 = arg0->pos.x < 0 ? -1 : 1;
            break;
        }
        ((StgStepRec *)arg1)->fE++;
        return;
    }
    ((StgStepRec *)arg1)->f12 = 0;
    ((StgStepRec *)arg1)->f14 = 0;
    ((StgStepRec *)arg1)->f16 = 0;
    ((StgStepRec *)arg1)->fE = 0;
    ((StgStepRec *)arg1)->f4 |= 0x40;
    arg0->f0B++;
}

void func_80104D78(StgRec *arg0, s32 *arg1) {
    if (((StgStepRec *)arg1)->fE < 0x8A) {
        switch (((StgStepRec *)arg1)->fE) {
        case 0x0:
            ((StgStepRec *)arg1)->f12 = 0;
            ((StgStepRec *)arg1)->f14 = 0;
            ((StgStepRec *)arg1)->f16 = -3;
            break;
        case 0x20:
            ((StgStepRec *)arg1)->f16 = 0;
            break;
        case 0x25:
            ((StgStepRec *)arg1)->f16 = 3;
            ((StgStepRec *)arg1)->f4 |= 8;
            break;
        case 0x65:
            ((StgStepRec *)arg1)->f16 = 0;
            ((StgStepRec *)arg1)->f4 &= 0xFFF7;
            break;
        case 0x6A:
            ((StgStepRec *)arg1)->f14 = 0;
            ((StgStepRec *)arg1)->f16 = -3;
            break;
        case 0x31:
            ((StgStepRec *)arg1)->f12 = arg0->pos.x < 0 ? 4 : -4;
            break;
        case 0x49:
            ((StgStepRec *)arg1)->f12 = arg0->pos.x > 0 ? -4 : 4;
            break;
        case 0x59:
        case 0x41:
            ((StgStepRec *)arg1)->f12 = 0;
            break;
        case 0x5A:
            ((StgStepRec *)arg1)->f14 = arg0->pos.x < 0 ? 1 : -1;
            break;
        case 0x7A:
            ((StgStepRec *)arg1)->f14 = arg0->pos.x < 0 ? -1 : 1;
            break;
        }
        ((StgStepRec *)arg1)->fE++;
        return;
    }
    ((StgStepRec *)arg1)->f12 = 0;
    ((StgStepRec *)arg1)->f14 = 0;
    ((StgStepRec *)arg1)->f16 = 0;
    ((StgStepRec *)arg1)->fE = 0;
    ((StgStepRec *)arg1)->f4 |= 0x40;
    arg0->f0B++;
}

extern u32 D_8011B0A8[];

void func_80104F38(ObjHdr *arg0) {
    PS1_FN(StgFn, D_8011B0A8[((StgRec *)arg0)->f09])((StgRec *)arg0);
    if (((StgRec *)arg0)->f0C != 0) {
        func_80032488(arg0);
    }
}

extern s32 D_800C4C58;
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
u8 *func_80031618(void);

void func_80104F98(StgRec *arg0) {
    u8 i; /* narrow counters: the original masks them with 0xFF (andi/sltiu); widening them changes 2 lines and shrinks the function from 304 to 300 bytes */
    u8 j;
    StgFx *fx;

    if (arg0->state == 0) {
        arg0->f0C = 0;
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: f15C and f15E set as one word */
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 2; j++) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 1;
                    fx->f2 = 0x1A;
                    fx->f3 = 0;
                    fx->f0C = arg0->f01; /* stored before f0D: the original loads f01, stores f0D, then f0C */
                    fx->f0D = i + 1;
                }
            }
        }
    }
    if (D_800C4C58 == 0xF) {
        arg0->f0C++;
    }
}

void func_801050C8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    if (arg0->f08 == 0) {
        arg0->f00 |= 0x42;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x0C000C00;
        /* a word over f15C and f15E, then the halfword f15E over its upper half; the word store followed by the
           overlapping halfword store is kept for matching, a single final word changes code generation */
        *(u32 *)((u8 *)arg0 + 0x15C) = 0xC00; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->f78 = 0;
        arg0->fAC = 0;
        arg0->fAD = 0xFF;
        arg0->f48 = 0;
        arg0->f09 = 0;
        arg0->f08++;
    }
    if (arg0->f0C < 5) {
        if (arg0->pos.z > arg0->f0C * 0x3B0 + 0x1E00) {
            arg0->f48 = -((5 - arg0->f0C) * 4);
        } else if (arg0->f48 < 0) {
            arg0->f48 += 8;
            if (arg0->f48 > 0) {
                arg0->f48 = 0;
            }
        }
    }
    arg0->pos.z += arg0->f48;
    ((StgMove *)arg0)->fix.z = (u32)arg0->pos.z << 0x10;
    if ((u8)arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        return;
    }
    func_80032488(arg0);
}

void func_8010526C(StgRec *arg0) {
    StgRec *parent = PS1_P(StgRec, arg0->f2C);
    s32 c;

    arg0->f0D--;
    if (arg0->f0D == 0 || parent->f08 == 2) {
        arg0->f0D = 0;
        arg0->f08++;
    }
    c = arg0->f0D;
    *(s32 *)((u8 *)arg0 + 0x18) = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += (s8)arg0->f0F;
    *(u16 *)((u8 *)arg0 + 0x1E) += arg0->f28;
}

void func_801052F8(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_8010526C(arg0);
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010532C(StgRec *rec) {
    func_80031988((u8 *)rec);
}

extern u32 D_8011B0AC[];

void func_8010534C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B0AC[arg0->f08])(arg0);
}

void func_80105388(StgRec *arg0) {
    u8 *p;
    s32 i;
    s32 r;

    if (++arg0->f0B == 8) {
        p = func_80031618();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            p[6] = arg0->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = *(u16 *)((u8 *)arg0 + 0x1C) + (rand() & 0xF);
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)arg0 + 0x1E);
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = *(u16 *)((u8 *)arg0 + 0x20) + r;
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            *(u16 *)(p + 0x24) = (s8)arg0->f0E;
            p[0xF] = arg0->f0F;
            *(u32 *)(p + 0x28) = arg0->f28;
            *(u32 *)(p + 0x2C) = PS1_A(arg0);
            for (i = 0; i < *(u16 *)((u8 *)arg0 + 0x26); i++) {
                func_8010534C((StgRec *)p);
            }
            *(u16 *)((u8 *)arg0 + 0x26) = 0;
            arg0->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (D_8011AAD8[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801054D0(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_8010534C((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_80105388((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

u8 *func_80105530(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = func_80031618();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            func_80105388((StgRec *)p);
        }
    }
    return p;
}

/* A 0x18-byte entry of the table at D_8011B0B8: start values and per-step deltas of a spark (position, a depth, a fade, a colour offset). */
typedef struct {
    s16 pos0[3];    /* 0x00 */
    s16 dep0;       /* 0x06 */
    s16 posd[3];    /* 0x08 */
    s16 depd;       /* 0x0E */
    u16 fade0;      /* 0x10 */
    s16 faded;      /* 0x12 */
    u8 f14;         /* 0x14 */
    u8 pad15[3];    /* 0x15 */
} StgSpark18;
PS1_LAYOUT(StgSpark18, 0x18);

extern StgSpark18 D_8011B0B8[32];

void func_80105638(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s16 sp[4]; /* kept on the stack as an array: separate s16 locals go to registers and miss the match */
    s32 i;
    u32 fade;
    u32 c0;
    u32 c1;
    u32 *prim;
    StgSpark18 *e;

    switch (arg0->f08) {
    case 0:
        arg0->f28 = 0;
        arg0->f08++;
        /* fallthrough */
    case 1:
        arg0->f28++;
        for (i = 0; i < 0x20; i++) {
            e = &D_8011B0B8[i];
            sp[0] = (u32)(e->pos0[0] + e->posd[0] * arg0->f28) >> 4;
            sp[1] = ((u32)(e->pos0[1] + e->posd[1] * arg0->f28) >> 4) - 0x1B1C;
            sp[2] = (u32)(e->pos0[2] + e->posd[2] * arg0->f28) >> 4;
            sp[3] = (u32)(e->dep0 + e->depd * arg0->f28) >> 4;
            fade = (u32)(e->fade0 + e->faded * arg0->f28) >> 4;
            if (fade < 0x80) {
                prim = func_8002D464();
                /* PS1-layout: prim is the GPU packet returned by func_8002D464; the stores below write its words at
                   +0x04, +0x08, +0x0C, +0x10, +0x14, +0x18, +0x1C, +0x20 and +0x24 */
                prim[1] = 0x2E808080 - fade * 0x10101;
                prim[2] = (u16)sp[0] | ((u32)sp[1] << 0x10);
                prim[4] = sp[2];
                c0 = (((u32)e->f14 << 5) + 0x20) & 0xFF;
                prim[8] = 0; /* stored after the colour byte is formed: the order of the original */
                c1 = c0 + 0x1F;
                prim[3] = c0 | 0x3D480000;
                prim[5] = c1 | 0x4E0000;
                prim[7] = c0 | 0x1F00;
                prim[9] = c1 | 0x1F00;
                prim[6] = sp[3];
            }
        }
        break;
    }
}

/* A 0x24-byte entry of the table at D_8011B3B8: start position, scale, angles, per-step deltas (s16) and a byte for the record's f03. */
typedef struct {
    s16 pos0[3];    /* 0x00 */
    s16 scl0;       /* 0x06 */
    s16 posd[3];    /* 0x08 */
    s16 scld;       /* 0x0E */
    u16 rot0[3];    /* 0x10 */
    u16 pad16;      /* 0x16 */
    s16 rotd[3];    /* 0x18 */
    u16 pad1E;      /* 0x1E */
    u8 f20;         /* 0x20 */
    u8 pad21[3];    /* 0x21 */
} StgKey24;
PS1_LAYOUT(StgKey24, 0x24);

extern StgKey24 D_8011B3B8[];

void func_80105830(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    SVECTOR rot;
    VECTOR scl;
    StgKey24 *key;
    u16 t;
    s16 m; /* signed halfword scale: widening it to s32 changes seven lines */

    key = &D_8011B3B8[arg0->f0C];
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 6;
        arg0->f03 = key->f20;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
        arg0->f40 = 0x808080;
        *(u16 *)((u8 *)arg0 + 0xE) /* PS1-layout */ = 0;
        arg0->f0D = 0;
        arg0->f08++;
        /* fallthrough */
    case 1:
        t = *(u16 *)((u8 *)arg0 + 0xE) /* PS1-layout */ + 1;
        *(u16 *)((u8 *)arg0 + 0xE) /* PS1-layout */ = t;
        arg0->f38.x = (key->pos0[0] + key->posd[0] * t) >> 4;
        arg0->f38.y = ((key->pos0[1] + key->posd[1] * t) >> 4) - 0x1B1C;
        arg0->f38.z = (key->pos0[2] + key->posd[2] * t) >> 4;
        rot.vx = key->rot0[0] + ((u32)(key->rotd[0] * t) << 7);
        rot.vy = key->rot0[1] + ((u32)(key->rotd[1] * t) << 7);
        rot.vz = key->rot0[2] + ((u32)(key->rotd[2] * t) << 7);
        RotMatrixYXZ(&rot, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
        m = (key->scl0 + key->scld * t) >> 4;
        if (m < 0) {
            m = 0;
        }
        scl.vx = m;
        scl.vy = m;
        scl.vz = m;
        ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &scl);
        return;
    }
}
