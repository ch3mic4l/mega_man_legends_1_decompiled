#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "memmap.h"
#include "gamehelpers.h"
#include "playerpos.h"
#include "stagedata.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "scene.h"
#include "ovl/stgrec.h"

/* One of the player's 16 eight-byte slots at +0x4F4 (PS1-layout); idx selects an eight-byte entry of the s16 array that
 * D_80089EAC[slot] points at, and val is that entry's second halfword. */
typedef struct {
    s8 f0;
    s8 idx;
    s8 f2;
    s8 f3;
    s8 f4;
    u8 pad5;
    s16 val;
} PlayerSlot;
PS1_LAYOUT(PlayerSlot, 8);

extern u32 D_80089EAC[]; /* table of addresses of s16 arrays (C1); extent unknown; incomplete array preserves absolute addressing */

void func_80037534(u8 *player) {
    PlayerSlot *slot;
    s32 i;

    slot = (PlayerSlot *)(player + 0x4F4); /* PS1-layout */
    for (i = 0; i < 0x10; i++, slot++) {
        slot->f0 = 0;
        slot->idx = 0;
        slot->f2 = 0;
        slot->f3 = 0;
        slot->f4 = 0;
        slot->val = PS1_P(s16, D_80089EAC[i])[slot->idx * 4 + 1];
    }
}

extern s8 D_800B5322[]; /* Player_work byte (outside the gp window: []) */

/* Re-reads the value of the player slot D_800B5322 selects (the same lookup as func_80037534 makes for all 16 slots, for the one slot). */
void func_80037594(void) {
    u8 *p;
    s32 i;

    i = D_800B5322[0];
    p = D_800B51B0 + (i << 3);
    *(s16 *)(p + 0x4FA) = PS1_P(s16, D_80089EAC[i])[*(s8 *)(p + 0x4F5) * 4 + 1]; /* PS1-layout: the slot's val and idx */
}

/* Halfword 0 of the entry the slot `slot_no` of the player record `player` points at (the slot's `f0` (+0x4F4) selects the entry of the slot's table D_80089EAC). */
s32 func_800375D4(u8 *player, s32 slot_no) {
    return PS1_P(s16, D_80089EAC[slot_no])[*((s8 *)player + ((u32)slot_no << 3) + 0x4F4) * 4];
}

/* Halfword 1 of the entry the slot `slot_no` of the player record `player` points at (the slot's `idx` (+0x4F5) selects the entry of the slot's table D_80089EAC). */
s32 func_80037604(u8 *player, s32 slot_no) {
    return PS1_P(s16, D_80089EAC[slot_no])[*((s8 *)player + ((u32)slot_no << 3) + 0x4F5) * 4 + 1];
}

/* Halfword 2 of the entry the slot `slot_no` of the player record `player` points at (the slot's `f2` (+0x4F6) selects the entry of the slot's table D_80089EAC). */
s32 func_80037634(u8 *player, s32 slot_no) {
    return PS1_P(s16, D_80089EAC[slot_no])[*((s8 *)player + ((u32)slot_no << 3) + 0x4F6) * 4 + 2];
}

/* Halfword 3 of the entry the slot `slot_no` of the player record `player` points at (the slot's `f3` (+0x4F7) selects the entry of the slot's table D_80089EAC). */
s32 func_80037664(u8 *player, s32 slot_no) {
    return PS1_P(s16, D_80089EAC[slot_no])[*((s8 *)player + ((u32)slot_no << 3) + 0x4F7) * 4 + 3];
}

void Stage_idx_damage(u16 rec_no, s32 damage);

/* The result of the hit test of an actor record: 0x7FFF when the byte +0xC7 (the top byte of the word at +0xC4) is set; else func_80049C24's hit mask (0: no hit, returned
 * at once); a mask with bits in 0xF0000 (and a positive 16-bit part) goes to Stage_idx_damage with damage; then func_8004B414 bounces the record. Returns the mask. */
s32 func_80037694(u8 *rec, s32 damage) {
    s32 mask;

    if (*(u32 *)(rec + 0xC4) & 0xFF000000) {
        return 0x7FFF;
    }
    mask = func_80049C24(rec);
    if (mask != 0) {
        if (mask > 0 && (mask & 0xFFFF) <= 0x7FFF && (mask & 0xF0000)) {
            Stage_idx_damage(mask, damage);
        }
        func_8004B414(rec);
    } else {
        return 0;
    }
    return mask;
}

/* The hit-mask step of func_80037694 on its own: a positive mask whose 16-bit part is at most 0x7FFF and that has bits in 0xF0000 goes to Stage_idx_damage with damage. */
void func_80037738(s32 mask, s32 damage) {
    if (mask > 0 && (mask & 0xFFFF) <= 0x7FFF && (mask & 0xF0000)) {
        Stage_idx_damage(mask, damage);
    }
}

extern u8 D_8015C006[], D_8015C008[]; /* 0x800 records of 12 bytes: +2 a halfword (set below), +4 a stored address; outside the gp window: [] */
void func_80037818(s32 rec);
void func_80037C50(u16 rec);

/* Damages the IDX record `rec_no` (the halfword at +6: the low 12 bits a count that reads as hit points, the top 4 bits a shift that scales the damage):
 * the damage `damage >> shift` is taken off, and a record left with none (0 or less) is passed on by the sign of the first word its node points to: negative to func_80037818, else
 * to func_80037C50; a record left with some keeps its shift bits and the new hit points.
 * MATCHING (m7-swfix16; was FUNCTIONAL at 1 differing line after a 15-minute, 100,000-iteration permuter run): the node word is read through
 * IdxRecord at the literal address STAGE_IDX, which assembles to the asm's `addu at,a3,at`; the symbol form `D_8015C008 + rec_no * 12` gives
 * `addu at,at,a3` (the 1 line). The same fix as func_8003AC9C. `.venv/bin/python tools/diff.py Stage_idx_damage`: MATCH. */
void Stage_idx_damage(u16 rec_no, s32 damage) {
    u16 *p;
    u32 hp_word;
    s32 left; /* hit points left */

    p = (u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec_no * 12); /* PS1-layout */
    hp_word = *p;
    left = (hp_word & 0xFFF) - ((u32)damage >> (hp_word >> 12));
    if (left <= 0) {
        if (*PS1_P(s32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec_no].node) < 0) {
            func_80037818(rec_no);
        } else {
            func_80037C50(rec_no);
        }
    } else {
        *p = (hp_word & 0xF000) | left;
    }
}

void Stage_idx_debris(s32 arg0, s32 arg1, s32 rec);

/* Clears the count halfword (+6) of IDX record `rec` and hands its old shift (the top four bits) on to Stage_idx_debris with the record: 4 when the shift is not 0, else 0, then 4. */
void func_80037818(s32 rec) {
    u16 *p;
    u32 h; /* s32 is 1 differing line */
    u32 idx = rec & 0xFFFF; /* NEEDED: the halfword record index; without the mask 12 differing lines, 84 -> 104 B */

    p = (u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + idx * 12); /* PS1-layout */
    h = *p;
    *p = 0;
    if ((h >> 12) == 0) {
        Stage_idx_debris(0, 4, idx);
    } else {
        Stage_idx_debris(4, 4, idx);
    }
}

/* Clears the count halfword (+6) of IDX record `rec`.
 * The record is indexed from the literal address (IdxRecord at STAGE_IDX), the form func_8003AC9C matched with: it assembles to the asm's `addu at,v0,at`. */
void func_8003786C(u16 rec) {
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].d = 0;
}

/* Scatters debris from the IDX record `rec`: the centre is the record's position plus the offsets at +0xC..+0x11 of its node (the y offset halved; func_800398F8 is told the point, 0x1E, 0x3E8 and
 * 0x1388). Two bursts of short-lived StgFx records (func_80031618; none free: that piece is skipped): the first as type 5 (its position at +0x38), the second as type 1 (at +0x1C). A burst
 * has 1 << (bits - 1) pieces (nothing for bits 0) spread round a circle (angle steps of 0x1000 / count, less a random 0..31) at the radius `node word at +0x14 >> 17` (0 for a burst of one piece, and
 * the value stays 0 for the next burst), with a random height scatter of up to the node word's low half, halved. func_80037818 calls it with bits 0 or 4 and 4.
 * Each angle is the piece's index times the burst's step (the original's loop keeps the step product in a register it adds to: `i * step`, not a separate angle variable);
 * the shift counts go through PS1_SHIFT_COUNT (bits 0 gives a count of -1: the PS1 uses its low five bits, the host masks it, nothing changes in the PS1 build).
 * The functest (src/pc/functest/Stage_idx_debris.c) still checks it against the model of the asm. */
typedef struct {
    u16 x, y, z, w;
} Pos16; /* four halfwords read unsigned like the original (PS1-layout, 8 bytes) */
PS1_LAYOUT(Pos16, 8);

#include "distbyte.h"
u8 *func_80031618(void);

void Stage_idx_debris(s32 bits1, s32 bits2, s32 rec) {
    Pos16 pos, shift;
    u8 *hed;
    u32 scatter, radius, i, count2, rnd, count1;
    s32 step_a, step_b;
    StgFx *piece;
    s32 theta;

    hed = PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + (u16)rec * 12));
    shift = *(Pos16 *)(hed + 0xC); /* PS1-layout */
    radius = *(u32 *)(hed + 0x14); /* PS1-layout */
    pos = *(Pos16 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + (u16)rec * 12);
    scatter = radius & 0xFFFF; /* NEEDED: the low halfword; without the mask 1 differing line */
    radius >>= 17;
    pos.x += shift.x;
    pos.y += (s16)shift.y >> 1;
    pos.z += shift.z;
    func_800398F8(0x1E, 0x3E8, 0x1388, (s16 *)&pos);
    step_a = 0x1000 >> PS1_SHIFT_COUNT(bits1 - 1);
    count1 = 1 << PS1_SHIFT_COUNT(bits1 - 1);
    step_b = 0x1000 >> PS1_SHIFT_COUNT(bits2 - 1);
    count2 = 1 << PS1_SHIFT_COUNT(bits2 - 1);
    if (bits1 != 0) {
        for (i = 0; i < count1; i++) {
            piece = (StgFx *)func_80031618();
            if (piece != 0) {
                piece->kind = 5;
                piece->f2 = 0x80;
                piece->f3 = 2;
                rnd = rand();
                theta = i * step_a - (rnd & 0x1F);
                if (count1 == 1) {
                    radius = 0;
                }
                piece->f38.x = pos.x + ((u32)(rcos(theta) * radius) >> 12);
                piece->f38.y = pos.y - ((u32)((((rnd & 0xFF) + ((rnd >> 7) & 0xFF)) - 0x100) * (scatter >> 1)) >> 8);
                piece->f38.z = pos.z + ((u32)(rsin(theta) * radius) >> 12);
            }
        }
    }
    if (bits2 != 0) {
        for (i = 0; i < count2; i++) {
            piece = (StgFx *)func_80031618();
            if (piece != 0) {
                piece->f2 = 0x83;
                piece->kind = 1;
                piece->f3 = 2;
                rnd = rand();
                theta = i * step_b - (rnd & 0x1F);
                if (count2 == 1) {
                    radius = 0;
                }
                piece->f1C = pos.x + ((u32)(rcos(theta) * radius) >> 12);
                piece->f1E = pos.y - ((u32)((((rnd & 0xFF) + ((rnd >> 7) & 0xFF)) - 0x100) * (scatter >> 1)) >> 8);
                piece->f20 = pos.z + ((u32)(rsin(theta) * radius) >> 12);
            }
        }
    }
}

/* The tile of a hit word: the low 16 bits of `hit` are an IDX record number (0x7FFF at most; a positive word only); the result is the low 12 bits of the halfword at +6 of that
 * record (0 when there are none: no tile), but only when bits 16..19 of the hit word are set (a hit that counts); else -1. The overlays use it as a "tile row" (st06 func_8010EE38). */
s32 func_80037BB4(s32 hit) {
    u16 rec;
    s32 tile;

    if (hit > 0) {
        rec = hit;
        if (rec <= 0x7FFF) {
            tile = *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF; /* PS1-layout */
            if (tile == 0) {
                return 0;
            }
            if (hit & 0xF0000) {
                return tile;
            }
        }
    }
    return -1;
}

/* The hit points (the low 12 bits of the halfword at +6) of IDX record `rec`, or -1 when `rec` is past the 0x8000 records the table has room for.
 * The record is indexed from the literal address (IdxRecord at STAGE_IDX), the form func_8003AC9C matched with. */
s32 func_80037C14(s32 rec) {
    u32 idx = rec & 0xFFFF; /* codegen: the mask is needed (without it 56 B against 60, 1 line differs: the parameter is not narrowed) */

    if (idx <= 0x7FFF) {
        return ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].d & 0xFFF;
    }
    return -1;
}

extern u16 D_80097D24; /* number of pending entries in D_8009A376 */
extern u16 D_8009A378[]; /* the pending entries, one per halfword from index 0 (the stack top is D_8009A376[D_80097D24]); [] outside the gp window */

/* Queues IDX record `rec` (below 0x800) for func_80037F60: pushes a halfword, the record's x and z halfwords in 512-unit cells less the scratchpad bytes 0x40 and 0x41
 * (x in the low byte, z in the high byte), on the entry stack and counts it. */
void func_80037C50(u16 rec) {
    s16 *p;
    u16 n;

    if (rec < 0x800) {
        p = (s16 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + rec * 12); /* PS1-layout */
        n = D_80097D24;
        D_8009A378[n] = (((p[0] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40))) + ((((p[2] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41))) << 8);
        D_80097D24++;
    }
}

extern s8 D_80089EEC[], D_80089EF4[], D_80089EFC[], D_80089F00[]; /* neighbour cell offsets: eight (x, z) pairs, then four; unsized: outside the gp window */

#define TILE_W (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)))
#define TILE_H (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)))
#define TILE_MAP PS1_P(s16, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)))

/* One step of the flood fill of func_80037F60 over the tile map (scratchpad: the window's width and height at 0x44 and 0x46, the address of the s16 map of IDX record numbers at 0x48):
 * `cell` (x in the low byte, z in the high byte) is a cell of the entry stack. The record in it is hit with count left (the halfword at +6 of the record, low 12 bits): the equal
 * record in the eight cells around (offsets D_80089EEC / D_80089EF4) go on the stack, then func_80037818 clears the record. No count left: the entry is popped and the
 * cells around it (four, D_80089EFC / D_80089F00) with another record, a node of the same key (halfword +2 of the node word at +8) and a count left go on the stack.
 * The record's 12 * rec is formed as a local in the loop because that is how the original schedules it; `pad` is an unused local array: the original's frame has 8 bytes more. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (direct fixture added in m7-mainfix1). */
/* m7-mainfix1: 0 differing lines, 648/648 B; independent assembly model
 * and mutant checks in src/pc/functest/func_80037CD8.c. */
void func_80037CD8(u16 cell) {
    u32 x, z, i, nx, nz;
    s32 c;
    int roff;
    u16 rec;
    u8 pad[8];

    z = cell >> 8;
    x = cell & 0xFF;
    rec = *(TILE_MAP + x + z * TILE_W);
    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
        for (i = 0; i < 8; i++) {
            nx = x + D_80089EEC[i];
            nz = z + D_80089EF4[i];
            if (nx < TILE_W && nz < TILE_H) {
                c = *(TILE_MAP + nx + nz * TILE_W);
                if ((u32)(c - 1) < 0x7FF && c == rec) {
                    D_8009A378[D_80097D24] = nx + (nz << 8);
                    D_80097D24++;
                }
            }
        }
        func_80037818(rec);
    } else {
        D_80097D24--;
        for (i = 0; i < 4; i++) {
            nx = x + D_80089EFC[i];
            nz = z + D_80089F00[i];
            if (nx < TILE_W && nz < TILE_H) {
                c = *(TILE_MAP + nx + nz * TILE_W);
                roff = rec * 12;
                if ((u32)(c - 1) < 0x7FF && c != rec
                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
                    D_8009A378[D_80097D24] = nx + (nz << 8);
                    D_80097D24++;
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037CD8);
#endif

extern u16 D_8009A376[]; /* the entry stack; [] for the NON_MATCHING link (outside the gp window) */
void func_80037CD8(u16 arg0);

void func_80037F60(void) {
    while (D_80097D24 != 0) {
        func_80037CD8(D_8009A376[D_80097D24]);
    }
}

extern SVECTOR D_800A3A10[]; /* the camera angles, passed to RotMatrixYXZ */
extern s32 D_800A39F0[], D_800A3A00[]; /* two 16-byte blocks; the first receives the negated offset after the copy to the second */

#ifdef NON_MATCHING
/* FUNCTIONAL: 106 differing lines, 908 / 880 B. Independent whole-RAM fixture: src/pc/functest/func_80037FB4.c; see docs/hard-m7-mainretry4.md. */
extern s32 D_80098678[]; /* the camera target block (16 bytes; unsized: addressed absolutely in the original) */
extern s32 D_80098688, D_8009868C, D_80098690;
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
s32 rsin(s32 a);
s32 rcos(s32 a);

#define MUL12(a, b) ((s32)((u32)(a) * (u32)(b)) >> 12)

/* Builds the view matrix for the camera at the vector vec (x, y, z, pad) looking along the angles `yaw` and `pitch` from the distance
 * `cam_dist`: stores the angles, the rotation (scratchpad 0xC0, its transpose at 0xE0, copied to 0x08), the camera's offset rotated into view
 * (0xF4 and 0x30..0x38) and the negated offsets (0x28..0x2C, D_800A39F0..F8). */
void func_80037FB4(s32 *vec, s32 cam_dist, s32 yaw, s32 pitch) {
    s32 dist;
    VECTOR p;
    MATRIX *rot = MEMMAP_PTR(SCRATCHPAD(0xC0));
    MATRIX *inv = MEMMAP_PTR(SCRATCHPAD(0xE0));
    s32 *sp = MEMMAP_PTR(SCRATCHPAD(0x30));
    s16 *neg = MEMMAP_PTR(SCRATCHPAD(0x28));
    u8 sh = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) & 31;

    D_80098678[0] = vec[0];
    D_80098678[1] = vec[1];
    D_80098678[2] = vec[2];
    D_80098678[3] = vec[3];
    D_800A3A10[0].vx = (0u - (u32)pitch) & 0xFFF;
    D_80098688 = cam_dist;
    D_8009868C = yaw;
    D_80098690 = pitch;
    D_800A3A10[0].vy = yaw & 0xFFF;
    D_800A3A10[0].vz = 0;
    RotMatrixYXZ(&D_800A3A10[0], rot);
    TransposeMatrix(rot, inv);
    dist = (u32)cam_dist << sh;
    p.vx = (-(u32)vec[0] << sh) + MUL12(MUL12(dist, rsin(yaw)), rcos(pitch));
    p.vy = (-(u32)vec[1] << sh) + MUL12(dist, rsin(pitch));
    p.vz = (-(u32)vec[2] << sh) + MUL12(MUL12(dist, rcos(yaw)), rcos(pitch));
    ApplyMatrixLV(inv, &p, (VECTOR *)MEMMAP_PTR(SCRATCHPAD(0xF4)));
    *(MATRIX *)MEMMAP_PTR(SCRATCHPAD(0x08)) = *inv;
    /* PS1-layout: MATRIX bytes 18/19 are padding; preserve both after the value copy, as assembly copies all 32 bytes. */
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x1A)) = ((u8 *)inv)[18];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x1B)) = ((u8 *)inv)[19];
    p.vx = MUL12(MUL12(cam_dist, rsin(yaw)), rcos(pitch)) - (u32)vec[0];
    p.vy = MUL12(cam_dist, rsin(pitch)) - (u32)vec[1];
    p.vz = MUL12(MUL12(cam_dist, rcos(yaw)), rcos(pitch)) - (u32)vec[2];
    *(VECTOR *)D_800A3A00 = *(VECTOR *)D_800A39F0;
    neg[0] = (0u - (u32)p.vx);
    neg[1] = (0u - (u32)p.vy);
    D_800A39F0[0] = (s16)(0u - (u32)p.vx);
    D_800A39F0[1] = (s16)(0u - (u32)p.vy);
    neg[2] = (0u - (u32)p.vz);
    D_800A39F0[2] = (s16)(0u - (u32)p.vz);
    ApplyMatrixLV(inv, &p, &p);
    sp[0] = p.vx;
    sp[1] = p.vy;
    sp[2] = p.vz;
}
#undef MUL12
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037FB4);
#endif

extern s32 D_800A39A0[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Copies the 16-byte vector to D_800A39A0 and passes all four arguments on to func_80037FB4. */
void func_80038324(s32 *vec, s32 dist, s32 yaw, s32 pitch) {
    memcpy(D_800A39A0, vec, 16);
    func_80037FB4(vec, dist, yaw, pitch);
}

s32 SquareRoot0(s32 x);
s32 ratan2(s32 y, s32 x);

/* Aims the scene camera: copies the 16-byte vector eye to D_800A39A0, then hands func_80037FB4 the horizontal distance to the target
 * (the integer square root, refined once by a division), the yaw towards it (plus half a turn) and the negated pitch; the vectors are
 * (x, y, z, pad) word groups. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80038370(s32 *eye, s32 *target) {
    s32 dx, dz, sq, dist, yaw;
    u8 unused[0x60]; /* the original reserves 0x60 bytes of frame here */

    memcpy(D_800A39A0, eye, 16);
    dx = eye[0] - target[0];
    dz = eye[2] - target[2];
    sq = dx * dx + dz * dz;
    dist = SquareRoot0(sq);
    if (dist != 0) {
        dist = (sq / dist + dist) >> 1;
    }
    yaw = ratan2(target[0] - eye[0], target[2] - eye[2]) + 0x800;
    func_80037FB4(eye, dist, yaw, -ratan2(target[1] - eye[1], dist));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038370);
#endif

/* The camera's aim for an object (the second route of func_8001E550): copies the 16-byte camera position eye to D_800A39A0, then
 * aims it at target (func_80038370 copies it again). unused_c and unused_obj are not read (func_8001E550 passes the third sum and the object). */
void func_800384A4(s32 *eye, s32 *target, s32 unused_c, void *unused_obj) {
    memcpy(D_800A39A0, eye, 16);
    func_80038370(eye, target);
}

typedef struct {
    u32 w[8];
} Words32;

/* Sets the camera view from the eye position `eye` (three words) and the angles pitch and yaw: stores the angles (yaw negated) in D_800A3A10, builds the rotation in the scratchpad (0xC0) and its transpose
 * (0xE0), rotates the negated eye by it into 0xF4, keeps the result as halfwords at 0x28..0x2C and as words in the camera block D_800A39F0, and copies the transpose to the matrix at 0x08. */
void func_800384F0(s32 *eye, s32 pitch, s32 yaw) {
    VECTOR pos;
    s32 x, y, z;

    D_800A3A10[0].vx = -yaw & 0xFFF;
    D_800A3A10[0].vy = pitch & 0xFFF;
    D_800A3A10[0].vz = 0;
    RotMatrixYXZ(&D_800A3A10[0], (MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xC0)));
    TransposeMatrix((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xC0)), (MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xE0)));
    pos.vx = -eye[0];
    pos.vy = -eye[1];
    pos.vz = -eye[2];
    ApplyMatrixLV((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xE0)), &pos, (VECTOR *)MEMMAP_PTR(SCRATCHPAD(0xF4)));
    x = -pos.vx;
    y = -pos.vy;
    z = -pos.vz;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) = x;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2A)) = y;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) = z;
    *(Words32 *)MEMMAP_PTR(SCRATCHPAD(8)) = *(Words32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
    D_800A39F0[0] = (s16)x; /* codegen: the cast is needed: without it 15 differing lines, 344 -> 336 B */
    D_800A39F0[1] = (s16)y; /* codegen: the cast is needed: without it 11 differing lines, 344 -> 336 B */
    D_800A39F0[2] = (s16)z; /* codegen: the cast is needed: without it 4 differing lines, 344 -> 336 B */
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
/* m7-mainfix1: 86 differing lines, 628/588 B; independent assembly model
 * and mutant checks in src/pc/functest/func_80038648.c. */
extern u32 D_800A3958[]; /* the camera block (0xE4 bytes, PS1-layout): offsets below are from it */
extern s32 D_80098668, D_8009866C, D_80098670, D_80098674, D_8009867C, D_80098680, D_80098688, D_8009868C, D_80098690, D_80098694,
    D_80098698;
extern s32 D_80097D28, D_80097D2C, D_80097D30, D_80097D34, D_80097D38, D_80097D3C, D_80097D40, D_80097D44, D_80097D48, D_80097D4C, D_80097D50,
    D_80097D54;
extern s32 D_8009A598[]; /* the word table (0x40 bytes) cleared below ends here */
extern u8 D_80097D58[];
void func_80039A38(s32 rec);
void Camera_distances_reset(void);

#define CAMW(off) (*(s32 *)((u8 *)D_800A3958 + (off))) /* PS1-layout */

/* Resets the scene camera block to its start state: clears it, sets mode byte 1, the three rates (0x200, 0x30 and the 0x96 at +0x5C),
 * puts the player's position (D_800B51C4/C6/C8) in the four vector slots (+0x48, +0x68, +0x88, +0x98), zeroes the camera's globals,
 * sets their tuning words, clears the 16-word table ending at D_8009A598 and starts the aim (func_80037FB4 on the +0x48 vector), the
 * record queue (func_80039A38) and the mode (Camera_distances_reset). */
void func_80038648(void) {
    u8 *b = (u8 *)D_800A3958;
    s32 x = D_800B51C4[0];
    s32 y = D_800B51C6[0];
    s32 z = D_800B51C8[0];
    s32 i;

    func_800177CC(b, b + 0xE0);
    b[0] = 1;
    CAMW(0x3C) = 0x200;
    CAMW(0x24) = 0x200;
    CAMW(0xC) = 0x200;
    CAMW(0x44) = 0x30;
    CAMW(0x2C) = 0x30;
    CAMW(0x14) = 0x30;
    CAMW(0x5C) = 0x96;
    b[1] = 0;
    b[2] = 0;
    b[3] = 0;
    CAMW(4) = 0;
    CAMW(8) = 0;
    CAMW(0x18) = 0;
    CAMW(0x20) = 0;
    CAMW(0x1C) = 0;
    CAMW(0x40) = 0;
    CAMW(0x28) = 0;
    CAMW(0x10) = 0;
    CAMW(0xE0) = 0;
    CAMW(0x88) = x;
    CAMW(0x68) = x;
    CAMW(0x48) = x;
    CAMW(0x98) = x;
    CAMW(0x8C) = y;
    CAMW(0x6C) = y;
    CAMW(0x4C) = y;
    CAMW(0x9C) = y;
    CAMW(0x90) = z;
    CAMW(0x70) = z;
    CAMW(0x50) = z;
    CAMW(0xA0) = z;
    b[5] = 0;
    b[6] = 0;
    b[7] = 0;
    b[4] = 1;
    b[0xA] = 0xFF;
    D_80098668 = 0;
    D_8009866C = 0;
    D_80098670 = 0;
    D_80098674 = 0;
    D_80098680 = 0;
    D_8009867C = 0;
    D_80098678[0] = 0;
    D_80098690 = 0;
    D_8009868C = 0;
    D_80098688 = 0;
    D_80098694 = 0;
    D_80097D28 = 0;
    for (i = 0; i < 16; i++) {
        (D_8009A598 - 15)[i] = 0;
    }
    D_80097D30 = 0x30;
    D_80097D38 = 0x300;
    D_80097D3C = 0xA;
    D_80097D40 = 0x14;
    D_80097D44 = 3;
    D_80097D48 = 0x3C;
    D_80097D4C = 1;
    D_80097D50 = 1;
    D_80098698 = 0;
    D_80097D2C = 0x200;
    D_80097D34 = 0x200;
    D_80097D54 = 0x4B0;
    func_80037FB4((s32 *)(b + 0x48), CAMW(0xC), CAMW(0x10), CAMW(0x14));
    func_80039A38(PS1_A(D_80097D58));
    Camera_distances_reset();
}
#undef CAMW
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038648);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by its functest (src/pc/functest/func_80038894.c).
 * Has a jump table (the switch on the camera's state byte). It can't be MATCHING: the blended aim passes a 4-word vector whose last word
 * the asm never writes (an unset local). m7-lane6big10: 25,633 -> 2,200, the forms measured: the block through a pointer `cam` (the asm's
 * s0) with the mode, state and hold bytes read absolutely (6,002 from 25,633); the target's address read again at each use (5,202); +0x10
 * stored in each arm (4,592); the blend step as `+=` (4,255); state 3's press joining state 5's follow (3,770); the tail's angle wrap
 * through a temp (3,690); the vector's words through scalars, stored after the divisions (2,975); state 4's turn as one add (2,830); the settle store as `-1`
 * through the s8 (2,825); the settled copies +0x48 before +0x50 (2,805); the blend's second weight written at each use (2,450); state 4's
 * other arm tested `a0 != t` first (2,365); the speed read into a temp and then copied (2,200). Left: register choice in the blend and the
 * tail, and the asm's Camera_yaw_distance call loads a second argument (+0x10) that the MATCHING one-parameter prototype can't give. */
extern s16 D_800B5264[], D_800B5206[];
extern u16 D_800C0D92[];
extern u8 D_800C4C48[];
extern s8 D_800B55FD[];
extern u8 D_80097D5C[], D_80097D60[];
extern s16 D_80098660, D_80098662, D_80098664;
void func_8001E550(void);
void func_80039A60(void);
void func_800392CC(void);
s32 Camera_yaw_limit(s32 yaw, s32 margin, s32 step);
s32 Camera_yaw_distance(s32 arg0); /* reads the camera block's word D_800A3968 itself */

#define CAMW(off) (*(s32 *)(cam + (off))) /* PS1-layout: through the block pointer `cam` */
#define CAMB(off) (*(cam + (off)))
#define CAMS8(off) (*(s8 *)(cam + (off)))
#define CAMG(off) (*((u8 *)D_800A3958 + (off))) /* a byte of the block addressed absolutely */
#define CAM_FOLLOW_PLAYER()                                  \
    CAMW(0x48) = D_800B51C4[0];                              \
    CAMW(0x4C) = D_800B51C6[0] - CAMW(0x5C);                 \
    CAMW(0x50) = D_800B51C8[0]
#define CAM_TGT(off) (*(s16 *)(PS1_P(u8, CAMW(0xE0)) + (off))) /* a halfword of the target object, its address read again at each use (the asm's) */
#define CAM_FOLLOW_TARGET()                                           \
    CAMW(0x48) = CAM_TGT(0x14);                                       \
    CAMW(0x4C) = CAM_TGT(0x16) - CAMW(0x5C);                          \
    CAMW(0x50) = CAM_TGT(0x18)

/* The scene camera's step (the block D_800A3958, PS1-layout; +4 mode, +5 state, +6 a hold flag): after func_80039A60 it does nothing but
 * func_8001E550 unless the mode byte is 1, and func_800392CC while the hold flag is set. Else the state byte picks a follow behaviour: 0 blends
 * the position / angle words (+0xC, +0x10, +0x14 and +0x48..+0x50 from the two goal sets at +0x24.. / +0x3C.. and +0x68.. / +0x88..) by the
 * blend byte +0xA toward the player (stepped by +9; -1 = settled) or, settled and not locked (+1), follows the player with a speed-dependent
 * turn (D_80097D28, from D_800B5264 and Camera_yaw_limit / Camera_yaw_distance) and a distance word D_80097D2C (0x200..0x300, grown by 10 while the
 * collision probe func_80049C54 on the +0x98 vector says clear, held 0x3C frames, shrunk otherwise); 1, 2, 3 and 5 wait for the button bit
 * 0x400 of D_800C0D92 to go to the next state (2 and 3 follow the object whose address is at +0xE0, 3 and 5 the player); 4 turns the angle
 * toward the player's by at most 0x60 a frame and then calls func_80039A38; 6 does nothing. Then the camera is aimed with func_80037FB4:
 * blended by the fade bytes +2 / +3 (0x100 - +3 steps, +2 of them) with the second goal set (+0x30, +0x34, +0x38, +0x78..+0x80), the angle
 * taking the short way round, or plain with the shake word +7 taken off the height and counted down by 10. */
void func_80038894(void) {
    /* reused across the states (the asm's registers): case 0's blend weights `fade` / `other`, the follow's yaw `ang` and the player's speed
     * `speed` (read through `goal`, which then takes Camera_yaw_distance's result); case 4's yaw `other`, goal yaw `goal`, distance `gap`, step
     * `step` and wrap `wrap`; the aim's fade weights `total` / `fade` / `rest`, the yaw taken the short way round in `gap`, then the blended
     * vector `ang` / `speed` / `goal` and the aim's arguments `step` / `gap` / `wrap` */
    s32 ang, goal, other, step, gap, wrap, total, fade, rest, speed;
    s32 vec[4]; /* a VECTOR: func_80037FB4 copies four words; the original leaves the fourth unwritten (stack garbage reaches D_80098678[3]) */
    u8 *cam = (u8 *)D_800A3958;

    func_80039A60();
    if (CAMG(4) != 1) {
        func_8001E550();
        D_80098668 = 0;
        return;
    }
    D_80098668++;
    if (CAMG(6) != 0) {
        func_800392CC();
        D_8009866C = CAMG(6);
        return;
    }
    switch (CAMG(5)) {
    case 0:
        if (CAMS8(0xA) >= 0) {
            if (D_800C4C48[0] == 0) {
                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
                    CAMW(0x88) = D_800B51C4[0];
                    CAMW(0x8C) = D_800B51C6[0] - CAMW(0x5C);
                    CAMW(0x90) = D_800B51C8[0];
                }
            }
            if (CAMS8(0xA) != 0) {
                CAMB(0xA) += CAMB(9);
                if (CAMS8(0xA) < 0) {
                    CAMB(0xA) = 0;
                }
                fade = CAMS8(0xA);
                other = 0x40 - fade;
                CAMW(0xC) = (CAMW(0x24) * fade + CAMW(0x3C) * other) >> 6;
                CAMW(0x14) = (CAMW(0x2C) * fade + CAMW(0x44) * other) >> 6;
                CAMW(0x4C) = (CAMW(0x6C) * fade + CAMW(0x8C) * other) >> 6;
                if (CAMB(8) == 3) {
                    CAMW(0x10) = D_800B5206[0] + 0x800;
                } else {
                    CAMW(0x10) = (CAMW(0x28) * fade + CAMW(0x40) * other) >> 6;
                }
                CAMW(0x48) = (CAMW(0x68) * fade + CAMW(0x88) * (0x40 - fade)) >> 6;
                CAMW(0x50) = (CAMW(0x70) * fade + CAMW(0x90) * (0x40 - fade)) >> 6;
            } else {
                CAMS8(0xA) = -1;
                CAMW(0xC) = CAMW(0x3C);
                CAMW(0x14) = CAMW(0x44);
                CAMW(0x4C) = CAMW(0x8C);
                if (CAMB(8) == 3) {
                    CAMW(0x10) = D_800B5206[0] + 0x800;
                } else {
                    CAMW(0x10) = CAMW(0x40);
                }
                CAMW(0x48) = CAMW(0x88);
                CAMW(0x50) = CAMW(0x90);
                if (CAMB(1) == 2) {
                    CAMB(1) = 0;
                }
            }
        } else if (CAMB(1) == 0) {
            if (CAMB(8) == 3) {
                CAMW(0x10) = D_800B5206[0] + 0x800;
            } else {
                CAM_FOLLOW_PLAYER();
                if (D_80098668 == 1) {
                    ang = D_800B5206[0] + 0x800;
                } else {
                    goal = D_800B5264[0];
                    speed = goal;
                    if (goal < 0) {
                        speed = -speed;
                    }
                    D_80098694 = speed;
                    if (speed != 0) {
                        if (speed >= 0x48) {
                            D_80097D28 += 6;
                            if (D_80097D28 >= 0x48) {
                                D_80097D28 = 0x48;
                            }
                        } else {
                            D_80097D28 = speed * 7 / 8;
                        }
                    } else {
                        goal = Camera_yaw_distance(D_800B5206[0] + 0x800);
                        if (goal >= 0x200) {
                            D_80097D28 = 0x80;
                        } else {
                            D_80097D28 = goal / 4;
                            if (D_80097D28 < 0x18) {
                                D_80097D28 = 0x18;
                            }
                        }
                    }
                    ang = Camera_yaw_limit(D_800B5206[0] + 0x800, D_80097D28, 0x200);
                }
                CAMW(0x10) = ang;
                if (D_800B55FD[0] == 1) {
                    D_80098660 = CAMW(0x98);
                    D_80098662 = CAMW(0x9C);
                    D_80098664 = CAMW(0xA0);
                    if (func_80049C54((u8 *)&D_80098660, (u8 *)&D_80098660, (s32 *)D_80097D60, 0xFFFF) == 0) {
                        D_80097D48 = 0x3C;
                        D_80097D2C += 0xA;
                    } else if (D_80097D48 == 0) {
                        D_80097D2C -= 0xA;
                    } else {
                        D_80097D48--;
                    }
                } else if (D_80097D48 == 0) {
                    D_80097D2C -= 0xA;
                } else {
                    D_80097D48--;
                }
                if (D_80097D2C >= 0x301) {
                    D_80097D2C = 0x300;
                }
                if (D_80097D2C < 0x200) {
                    D_80097D2C = 0x200;
                }
                CAMW(0xC) = D_80097D2C;
            }
        }
        break;
    case 1:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 2;
        }
        break;
    case 2:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 3;
        }
        if (CAMW(0xE0) != 0) {
            CAM_FOLLOW_TARGET();
            CAMW(0x10) = CAM_TGT(0x56) + 0x800;
        }
        break;
    case 3:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 5;
            goto follow;
        }
        if (CAMW(0xE0) != 0) {
            CAM_FOLLOW_TARGET();
        }
        break;
    case 4:
        other = CAMW(0x10) & 0xFFF;
        goal = (D_800B5206[0] + 0x800) & 0xFFF;
        if (other < goal) {
            gap = goal - other;
            if (gap > 0x60) {
                wrap = goal - 0x1000;
                step = gap < other - wrap ? 0x60 : -0x60;
                goto turn;
            }
        } else if (other != goal) {
            gap = other - goal;
            if (gap > 0x60) {
                wrap = other - 0x1000;
                step = gap < goal - wrap ? -0x60 : 0x60;
                goto turn;
            }
        }
        CAMW(0x10) = goal;
        func_80039A38(PS1_A(D_80097D5C));
        goto turned;
    turn:
        CAMW(0x10) += step;
    turned:
        CAM_FOLLOW_PLAYER();
        break;
    case 6:
        break;
    default:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 0;
        }
    follow:
        CAM_FOLLOW_PLAYER();
        CAMW(0x10) = D_800B5206[0] + 0x800;
        break;
    }
    total = 0x100 - CAMB(3);
    fade = CAMB(2);
    rest = total - fade;
    if (fade != 0) {
        gap = CAMW(0x10);
        other = CAMW(0x34);
        if (gap < other) {
            wrap = other - 0x1000;
            if (gap - wrap < other - gap) {
                gap += 0x1000;
            }
        } else {
            wrap = gap - 0x1000;
            if (other - wrap < gap - other) {
                gap = wrap;
            }
        }
        ang = (CAMW(0x78) * rest + CAMW(0x48) * fade) / total;
        speed = (CAMW(0x7C) * rest + CAMW(0x4C) * fade) / total;
        step = (CAMW(0x30) * rest + CAMW(0xC) * fade) / total;
        gap = (CAMW(0x34) * rest + gap * fade) / total;
        wrap = (CAMW(0x38) * rest + CAMW(0x14) * fade) / total;
        goal = (CAMW(0x80) * rest + CAMW(0x50) * fade) / total;
        vec[0] = ang;
        vec[1] = speed;
        vec[2] = goal;
        vec[3] = 0; /* the PS1 leaves it unwritten; 0 here so the native build reads no stray stack. The RAM compare must treat D_80098678[3] as a don'goal-care while this path runs */
        func_80037FB4(vec, step, gap, wrap);
        return;
    }
    CAMW(0x4C) = CAMW(0x4C) - CAMB(7);
    func_80037FB4((s32 *)(cam + 0x48), CAMW(0xC), CAMW(0x10) + CAMW(0x1C), CAMW(0x14) + CAMW(0x20));
    if (CAMB(7) != 0) {
        if (CAMB(7) < 0xA) {
            CAMB(7) = 0;
        } else {
            CAMB(7) = CAMB(7) - 0xA;
        }
    }
}

#undef CAMW
#undef CAMB
#undef CAMS8
#undef CAMG
#undef CAM_FOLLOW_PLAYER
#undef CAM_TGT
#undef CAM_FOLLOW_TARGET
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038894);
#endif

extern s32 D_800A3968[], D_800A39A4[], D_800A39A8[];
extern u8 D_800A3960[];
extern u16 D_800C0C2A[];
extern u32 D_800A3958[];
extern s16 D_800B5206[];
extern s32 D_80097D4C, D_80097D50, D_80097D54;

/* PS1-layout: fields of the camera block at D_800A3958 by byte offset. These two read-modify-written fields must be
 * addressed from the block symbol (one lui per access, as the original); through `cam` the address is CSE'd into a register. */
#define CAMW4(o) (*(s32 *)((u8 *)D_800A3958 + (o))) /* PS1-layout: a word of the 0xE4-byte camera block */
#define CAMB4(o) (*((u8 *)D_800A3958 + (o))) /* PS1-layout: a byte of the camera block */
/* The scene camera's step while the hold byte +6 is set (func_80038894 calls it): the camera sits behind the player (+0x48 vector from
 * Player_work's position, 0xD2 up; yaw +0x10 = the player's + 0x800). Pad bit 1 of D_800C0C2A cycles +6 between 1 and 2, which blends the
 * distance word +0xC over 16 frames to 0x4B0 or 0x190 (counter D_80097D50, goal D_80097D54, busy flag D_80097D4C). Then it aims with
 * func_80037FB4, the shake byte +7 taken off the height and counted down by 10, as the caller's plain aim does. */
void func_800392CC(void) {
    u8 *cam = (u8 *)D_800A3958; /* PS1-layout */

    D_800A39A0[0] = D_800B51C4[0];
    D_800A39A4[0] = D_800B51C6[0] - 0xD2;
    D_800A39A8[0] = D_800B51C8[0];
    D_800A3968[0] = D_800B5206[0] + 0x800;
    if (D_80097D4C != 0) {
        s32 n = --D_80097D50;
        if (n == 0) {
            D_80097D4C = 0;
        }
        CAMW4(0xC) = (CAMW4(0xC) * n + D_80097D54 * (16 - n)) >> 4;
    } else if (D_800C0C2A[0] & 1) {
        if (++CAMB4(6) >= 3) {
            CAMB4(6) = 1;
        }
        switch (CAMB4(6) - 1) {
        case 0:
            D_80097D54 = 0x4B0;
            D_80097D50 = 0x10;
            D_80097D4C = 1;
            break;
        case 1:
            D_80097D54 = 0x190;
            D_80097D50 = 0x10;
            D_80097D4C = 1;
            break;
        }
    }
    *(s32 *)(cam + 0x4C) -= cam[7];
    D_800A3960[0] = 1;
    func_80037FB4((s32 *)(cam + 0x48), *(s32 *)(cam + 0xC), *(s32 *)(cam + 0x10), *(s32 *)(cam + 0x14));
    if (cam[7] != 0) {
        if (cam[7] < 10) {
            cam[7] = 0;
        } else {
            cam[7] -= 10;
        }
    }
}
#undef CAMW4
#undef CAMB4

void func_8003949C(void) {
}

void func_800394A4(void) {
}

extern s32 D_800A396C[], D_800A3964[], D_800A39B4[];
extern s8 D_800A3962[], D_800A3959[];
extern s32 D_80097D2C;
typedef struct {
    s32 w[4];
} Vec16; /* the camera block's 16-byte vectors */
PS1_LAYOUT(Vec16, 16);
extern u8 D_800A395E[];
extern s8 D_800A3961[];
extern s32 D_800A3968[], D_800A397C[], D_800A3980[], D_800A3984[], D_800A3994[], D_800A3998[], D_800A399C[];
extern s32 D_800A39A4[], D_800A39A8[];
/* A view of the camera's two position triples: the camera position at D_800A39C0 and the target at D_800A39E0 (0x20 further), in one block. The asm reaches them by lui/lw per
 * access, which an incomplete-array extern of this view gives; the view covers the 0x30 bytes the code uses (the 16-byte vector copies reach the target's fourth word tw), and the backing
 * object's extent is unknown. */
typedef struct {
    s32 x, y, z;
    u8 pad0C[0x14];
    s32 tx, ty, tz, tw;
} CamPos;
PS1_LAYOUT(CamPos, 0x30);
extern CamPos D_800A39C0[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_800394AC.c (pc_functest); not matched (docs/hard-ptrorder.md): 67 differing lines of 79 (the 16-byte copies come ahead of the
 * stores before them, the base registers of the copies, the loads of D_800A3962, D_800A3964 and D_800A396C at the top). */
/* The camera's turn-around (the state byte D_800A3960 set): D_800A3962 = 0x40 - D_800A3962 (read as unsigned), D_800A397C = D_800A3964, D_800A3984 = D_800A396C, the 16-byte vector D_800A39A0
 * copied to D_800A39C0 and D_800A39E0, D_800A3994 = 0x200, D_800A399C = 0x30, D_800A39B4 = 0x96, state 0, D_800A39E4 = the player's height minus 0x96, D_800A3961 = -8, D_800A3998 = D_800A3980 = D_800A3968;
 * with the state clear it only resets D_800A396C = 0x30, D_800A3964 = 0x200 and D_800A3962 = 0. */
void func_800394AC(void) {
    if (D_800A3960[0] != 0) {
        s32 b = D_800A3964[0];
        s32 c = D_800A396C[0];
        D_800A3962[0] = 0x40 - *(u8 *)D_800A3962;
        D_800A397C[0] = b;
        D_800A3984[0] = c;
        *(Vec16 *)D_800A39C0 = *(Vec16 *)D_800A39A0;
        D_800A3994[0] = 0x200;
        D_800A399C[0] = 0x30;
        *(Vec16 *)&D_800A39C0[0].tx = *(Vec16 *)D_800A39A0;
        D_800A39B4[0] = 0x96;
        D_800A3960[0] = 0;
        D_800A39C0[0].ty = D_800B51C6[0] - 0x96; /* through D_800A39E0 (as in func_80039630): the copy above must stay ahead of it */
        D_800A3961[0] = -8;
        D_800A3998[0] = D_800A3968[0];
        D_800A3980[0] = D_800A3968[0];
        return;
    }
    D_800A396C[0] = 0x30;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800394AC);
#endif


/* Resets the camera block's state: the word at D_800A396C (0x30), D_800A3964 (0x200), the byte D_800A3962 (-1), D_800A3960 (0), the word D_800A39B4 (0x96) and the byte D_800A3959 (0). */
void func_800395E8(void) {
    D_800A396C[0] = 0x30;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800A3960[0] = 0;
    D_800A39B4[0] = 0x96;
    D_800A3959[0] = 0;
}


/* The scene camera block at D_800A3958; named fields are used by its startup paths. */
typedef struct {
    u8 f00; s8 mode; u8 pad02[4], lock, pad07, state; s8 transition, ticks; u8 pad0B;
    s32 followDistance, heading, cameraDistance; u8 pad18[0xC];
    s32 f24, yaw, f2C; u8 pad30[0xC];
    s32 distance, goal, f44; Vec16 home; u8 pad58[4];
    s32 height; u8 pad60[8]; Vec16 position; u8 pad78[0x10];
    Vec16 target; u8 pad98[0x4C];
} CameraWork;
PS1_LAYOUT(CameraWork, 0xE4);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_80039630.c (pc_functest); not matched (docs/hard-m7-mainretry4.md): 38 differing lines (the order of the loads and stores of the
 * start-up block, the base registers of the two 16-byte copies, the address register of D_800A3960). */
/* The camera's start-up on a new target (the second argument is not read; cam_dist is the camera's distance word): with the lock byte D_800A395E set only D_800A396C = cam_dist; with the byte D_800A3959
 * clear, state D_800A3960 0 loads the defaults (D_800A3962 = 0x40, D_80097D2C = 0x200, D_800A397C = D_800A3964, D_800A3984 = D_800A396C, the 16-byte vector D_800A39A0 copied to D_800A39C0 and
 * D_800A39E0, D_800A3994 = 0x190, D_800A399C = cam_dist, D_800A39B4 = 0xD2, D_800A39E4 = the player's height minus 0xD2, state 3, D_800A3961 = -8, D_800A3998 = D_800A3980 = D_800A3968); state 3
 * stores cam_dist in D_800A396C and D_800A399C and, with D_800A3962 not positive, follows the player (D_800A39A0 = x, +8 = z, +4 = y minus D_800A39B4). */
/* mainretry4: FUNCTIONAL, 38 differing lines, 440 bytes; see docs/hard-m7-mainretry4.md. */
void func_80039630(s32 cam_dist, s32 unused) {
    CameraWork *camera = (CameraWork *)D_800A3958;
    if (camera->lock != 0) {
        camera->cameraDistance = cam_dist;
    } else if ((u8)camera->mode == 0) {
        if (camera->state == 0) {
            camera->ticks = 0x40;
            D_80097D2C = 0x200;
            camera->f24 = camera->followDistance;
            camera->f2C = camera->cameraDistance;
            camera->position = camera->home;
            camera->distance = 0x190;
            camera->f44 = cam_dist;
            camera->target = camera->home;
            camera->height = 0xD2;
            camera->target.w[1] = D_800B51C6[0] - 0xD2; /* through D_800A39E0: the copy above must stay ahead of it */
            camera->state = 3;
            camera->transition = -8;
            camera->goal = camera->heading;
            camera->yaw = camera->heading;
        } else if (camera->state == 3) {
            camera->cameraDistance = cam_dist;
            camera->f44 = cam_dist;
            if (camera->ticks <= 0) {
                camera->home.w[0] = D_800B51C4[0];
                camera->home.w[2] = D_800B51C8[0];
                camera->home.w[1] = D_800B51C6[0] - camera->height;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039630);
#endif

extern s32 D_800A396C[], D_800A3964[]; /* single words of the camera block; [] keeps lui addressing (outside the gp window) */
extern s8 D_800A3962[], D_800B55FD[];

/* Puts the camera's distances back to their defaults: D_800A396C 0x30, the follow distance D_80097D2C and D_800A3964 0x200, the byte
 * D_800A3962 -1, and clears the player's byte D_800B55FD (the one func_80038894 tests for 1 while it follows the player).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void Camera_distances_reset(void) {
    D_800A396C[0] = 0x30;
    D_80097D2C = 0x200;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800B55FD[0] = 0;
}

extern s8 D_800A3959[];

/* Puts the camera back behind the player: the defaults of Camera_distances_reset (D_800A396C 0x30, D_80097D2C and D_800A3964 0x200, D_800A3962 -1,
 * the player's byte D_800B55FD 0) plus D_800A3959 0 and the height offset D_800A39B4 0x96; the player's position (D_800B51C4/C6/C8) goes into
 * the camera's position, its target and the vector D_800A39A0, and the camera yaw D_800A3968 is the player's yaw D_800B5206 plus 0x800 (behind).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. Its native
 * test src/pc/functest/func_80039820.c is kept. */
void func_80039820(void) {
    D_800A396C[0] = 0x30;
    D_80097D2C = 0x200;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800A3959[0] = 0;
    D_800B55FD[0] = 0;
    D_800A39B4[0] = 0x96;
    D_800A39C0[0].tx = D_800B51C4[0];
    D_800A39C0[0].x = D_800B51C4[0];
    D_800A39A0[0] = D_800B51C4[0];
    D_800A39C0[0].ty = D_800B51C6[0];
    D_800A39C0[0].y = D_800B51C6[0];
    D_800A39A4[0] = D_800B51C6[0];
    D_800A39C0[0].tz = D_800B51C8[0];
    D_800A39C0[0].z = D_800B51C8[0];
    D_800A39A8[0] = D_800B51C8[0];
    D_800A3968[0] = D_800B5206[0] + 0x800;
}

extern s8 D_800A395F[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Sets the byte D_800A395F to `power` when it is positive. */
void func_800398E0(s32 power) {
    if (power > 0) {
        D_800A395F[0] = power;
    }
}

void func_800398F8(s32 power, u32 near, u32 far, s16 *pos) {
    VECTOR d;
    u32 dist;

    if (power > 0) {
        d.vx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) - pos[0];
        d.vy = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2A)) - pos[1];
        d.vz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) - pos[2];
        dist = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
        if (dist <= far) {
            if (dist < near) {
                d.vz = near;
            }
            D_800A395F[0] = ((far - dist) * power) / (far - near);
        }
    }
}

extern s32 D_80097D6C;
extern u32 D_80097D70;
extern s32 D_8009869C[]; /* the ring of 8 words (head D_80097D6C, count D_80097D70); unsized because a 32-byte object would be addressed from gp */

/* Appends `value` to the 8-word ring (head D_80097D6C, count D_80097D70); returns 1, or 0 when the ring is full. */
s32 func_800399EC(s32 value) {
    u32 n = D_80097D70;

    if (n >= 8) {
        return 0;
    }
    D_80097D70 = n + 1;
    D_8009869C[(D_80097D6C + n) & 7] = value;
    return 1;
}

/* Empties the ring and queues rec (the callers pass the address of a record). */
void func_80039A38(s32 rec) {
    D_80097D6C = 0;
    D_80097D70 = 0;
    func_800399EC(rec);
}

extern u32 D_800A3958[], D_8009A478[]; /* two 0xE4-byte blocks, copied between by commands 3 and 4 */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_80039A60.c (pc_functest: every count and command, the mode byte included; the byte D_800A395D lies at +5 inside the block D_800A3958, so it is written through the block, after the copy, as the asm does); the title-rung RAM compare (M7) is pending. A
 * jump table (cases 0..6) at 4 mod 8 of this file's .rodata, so it cannot match yet (docs/rodata.md). */
/* Takes the oldest queued record off the ring (func_800399EC fills it; the record's first word is a command) and runs it: 1 clears the mode
 * byte D_800A395D; 2 sets it to 4; 3 copies D_800A3958 to D_8009A478 and sets the mode 6; 4 copies D_8009A478 back to D_800A3958 and sets
 * the mode 4; any other command does nothing. */
#define MODE (*((u8 *)D_800A3958 + 5)) /* PS1-layout: the mode byte is inside the block the commands copy, so it is accessed through the block */
void func_80039A60(void) {
    u32 *src, *dst;
    s32 i;

    if (D_80097D70 == 0) {
        return;
    }
    D_80097D70--;
    switch (*(u32 *)PS1_P(u8, D_8009869C[D_80097D6C])) {
    case 1:
        MODE = 0;
        break;
    case 3:
        src = D_800A3958;
        dst = D_8009A478;
        for (i = 0; i < 0x39; i++) {
            dst[i] = src[i];
        }
        MODE = 6;
        break;
    case 4:
        src = D_8009A478;
        dst = D_800A3958;
        for (i = 0; i < 0x39; i++) {
            dst[i] = src[i];
        }
        MODE = 4;
        break;
    case 2:
        MODE = 4;
        break;
    }
}
#undef MODE
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039A60);
#endif

extern s8 D_800A395A[], D_800A395B[];

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a constant parked in a local only to steer the schedule (devicelint D4; the plain form differs and the farm permuter's score-0 form keeps the local); kept as the PC body. Its byte identity at commit 64e9d7836 is the equivalence proof (no functest). */
s32 func_80039B80(void) {
    s32 v;
    s32 one; /* permuter: the constant steers the register choice */

    one = 1;
    if (D_800A3960[0] != 0) {
        v = D_800A396C[0];
        if (one) {
            return v;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039B80);
#endif

/* Stores the two camera-block bytes D_800A395A and D_800A395B. */
void func_80039BA4(s8 val_5A, s8 val_5B) {
    D_800A395A[0] = val_5A;
    D_800A395B[0] = val_5B;
}

extern s32 D_800A39A0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3964[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3968[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A396C[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Camera setter: copies the 16-byte vector `vec` to D_800A39A0 and stores the three words D_800A3964, D_800A3968, D_800A396C (val0..val2). */
void func_80039BBC(s32 *vec, s32 val0, s32 val1, s32 val2) {
    memcpy(D_800A39A0, vec, 16);
    D_800A3964[0] = val0;
    D_800A3968[0] = val1;
    D_800A396C[0] = val2;
}

extern s32 D_800A39D0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3988[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A398C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3990[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Camera setter: copies the 16-byte vector `vec` to D_800A39D0 and stores the three words D_800A3988, D_800A398C, D_800A3990 (val0..val2). */
void func_80039C08(s32 *vec, s32 val0, s32 val1, s32 val2) {
    memcpy(D_800A39D0, vec, 16);
    D_800A3988[0] = val0;
    D_800A398C[0] = val1;
    D_800A3990[0] = val2;
}

extern s32 D_800A397C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3980[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3984[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Camera setter: copies the 16-byte vector `vec` to D_800A39C0 and stores the three words D_800A397C, D_800A3980, D_800A3984 (val0..val2). */
void func_80039C54(s32 *vec, s32 val0, s32 val1, s32 val2) {
    memcpy(D_800A39C0, vec, 16);
    D_800A397C[0] = val0;
    D_800A3980[0] = val1;
    D_800A3984[0] = val2;
}

extern s32 D_800A39B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3970[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3974[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3978[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Camera setter: copies the 16-byte vector `vec` to D_800A39B0 and stores the three words D_800A3970, D_800A3974, D_800A3978 (val0..val2). */
void func_80039CA0(s32 *vec, s32 val0, s32 val1, s32 val2) {
    memcpy(D_800A39B0, vec, 16);
    D_800A3970[0] = val0;
    D_800A3974[0] = val1;
    D_800A3978[0] = val2;
}

extern s32 D_800A3994[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3998[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A399C[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Camera setter: copies the 16-byte vector `vec` to the target triple (D_800A39E0) and stores the three words D_800A3994, D_800A3998, D_800A399C (val0..val2). */
void func_80039CEC(s32 *vec, s32 val0, s32 val1, s32 val2) {
    memcpy(&D_800A39C0[0].tx, vec, 16);
    D_800A3994[0] = val0;
    D_800A3998[0] = val1;
    D_800A399C[0] = val2;
}

/* Adds the displacement at `disp` (three halfwords) to both camera triples: the position D_800A39C0 and the target D_800A39E0 (CamPos). */
void Camera_translate(s16 *disp) {
    D_800A39C0[0].x += disp[0];
    D_800A39C0[0].y += disp[1];
    D_800A39C0[0].z += disp[2];
    D_800A39C0[0].tx += disp[0];
    D_800A39C0[0].ty += disp[1];
    D_800A39C0[0].tz += disp[2];
}

extern s8 D_800C4C49[];
extern s32 D_80098670, D_80098674;
extern u8 D_800C4C48[];

void func_80039DE8(void) {
    D_80097D2C = 0x200;
    D_800B55FD[0] = 0;
    D_800C4C49[0] = (s8)D_80098674;
    D_800C4C48[0] = (u8)D_80098670;
}

void func_80039E50(void);

/* Restores the scene bytes D_800C4C49 and D_800C4C48 that Camera_move_start_scene_hold saved in D_80098674 and D_80098670, then starts the camera on the player (func_80039E50).
 * Declared with a result like its callers' declarations (the result is not used and the function sets none: v0 is whatever func_80039E50 left). */
s32 Camera_move_end_scene_restore(void) {
    D_800C4C49[0] = D_80098674;
    D_800C4C48[0] = D_80098670;
    func_80039E50();
}

extern u32 D_800A3958[]; /* the camera block (0xE4 bytes, PS1-layout): offsets below are from it */
#ifndef CAMW
#define CAMW(off) (*(s32 *)((u8 *)D_800A3958 + (off))) /* PS1-layout */
#define CAMB(off) (*((u8 *)D_800A3958 + (off)))
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_80039E50.c (pc_functest); not matched (docs/hard-m7-card-t9zy.md): 8 differing lines of 87 (the load of D_800A3964 comes ahead of the
 * 0x200 stores, which moves their register). */
/* Proposed name: Camera_start_player (FUNCTIONAL, renamed when it matches). Starts the camera on the player (PS1-layout offsets of the camera block): the position vector (+0x48) is copied to +0x68, +1 = 2, +0xA = 0x40, D_80097D2C and +0x3C = 0x200, +0x44 = 0x30,
 * +9 = -4, D_800B55FD = 0, +0x24 = +0xC, +0x28 = +0x10 masked to 0xFFF, +0x2C = +0x14; the target (+0x88) is the player's position with the height lowered by 0x96 (+0x8C), and
 * the goal yaw (+0x40) is the player's turn plus half a turn (masked), moved by a full turn when it is more than half a turn from +0x28 (the short way round, as in Camera_move_start). */
void func_80039E50(void) {
    s32 cur, yaw;

    CAMB(1) = 2;
    CAMB(0xA) = 0x40;
    *(Vec16 *)&CAMW(0x68) = *(Vec16 *)&CAMW(0x48);
    D_80097D2C = 0x200;
    CAMW(0x3C) = 0x200;
    CAMW(0x24) = CAMW(0xC);
    CAMW(0x5C) = 0x96;
    CAMW(0x44) = 0x30;
    *(s8 *)&CAMB(9) = -4;
    cur = CAMW(0x10) & 0xFFF;
    CAMW(0x88) = D_800B51C4[0];
    D_800B55FD[0] = 0;
    CAMW(0x28) = cur;
    CAMW(0x2C) = CAMW(0x14);
    CAMW(0x8C) = D_800B51C6[0] - 0x96;
    CAMW(0x90) = D_800B51C8[0];
    yaw = (D_800B5206[0] + 0x800) & 0xFFF;
    CAMW(0x40) = yaw;
    if (yaw < cur) {
        s32 d = cur - yaw;
        s32 lo = cur - 0x1000;
        if (yaw - lo < d) {
            CAMW(0x40) = yaw + 0x1000;
        }
    } else {
        s32 d = yaw - cur;
        s32 hi = yaw - 0x1000;
        if (cur - hi < d) {
            CAMW(0x28) = cur + 0x1000;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039E50);
#endif

void Camera_move_start(s32 *target, s32 dist, s32 yaw, s32 pitch);

/* Starts the camera move of Camera_move_start with the scene flags saved: the bytes D_800C4C49 and D_800C4C48 are kept in D_80098674 and D_80098670 (zero-extended), then D_800C4C49 is set to 0xFF and
 * D_800C4C48 to 1. The four arguments go on unchanged (target: a four-word buffer). The load of D_800C4C48 goes through a zero index variable (matching: with the constant [0] the load shares the
 * address of the store, 8 differing lines). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a constant parked in a local only to steer the schedule (devicelint D4; the plain form differs and the farm permuter's score-0 form keeps the local); kept as the PC body. Its byte identity at commit 6715f643a is the equivalence proof (no functest). */
void Camera_move_start_scene_hold(s32 *target, s32 dist, s32 yaw, s32 pitch) {
    s32 zero; /* matching: a variable index for the load of D_800C4C48 */
    s32 mark; /* matching: the 0xFF through an int local (a constant gives 1 differing line) */
    u8 old49; /* matching: an unsigned byte (a wider type gives 1 differing line) */
    s32 old48;

    old49 = D_800C4C49[0];
    zero = 0;
    mark = 0xFF;
    D_800C4C49[0] = mark;
    old48 = D_800C4C48[zero];
    D_800C4C48[0] = 1;
    D_80098674 = old49;
    D_80098670 = old48;
    Camera_move_start(target, dist, yaw, pitch);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", Camera_move_start_scene_hold);
#endif


/* Starts a camera move to a new aim (PS1-layout offsets of the camera block): target is the 16-byte target vector (+0x88), dist the distance (+0x3C), yaw the goal yaw
 * (masked to 0xFFF, +0x40) and pitch the pitch word (+0x44); the current position vector (+0x48) is copied to +0x68, the old defaults are loaded (+1 = 1, +0xA = 0x40,
 * D_80097D2C = 0x200, D_800B55FD = 0, +0x24 = +0xC, +0x28 = +0x10 masked, +0x2C = +0x14, +9 = -4), and the yaw takes the short way round: the goal (+0x40) or the
 * current yaw (+0x28) is moved by a full turn (0x1000) when they are more than half a turn apart. The target is copied as a whole 16-byte vector (three coordinates and a pad word):
 * a caller passes a four-word buffer. Callers: Moji_cmd_A5_aim_camera, the title controller's func_8010263C (st03) and st08's func_80102498. */
void Camera_move_start(s32 *target, s32 dist, s32 yaw, s32 pitch) {
    s32 cur;

    yaw &= 0xFFF;
    CAMB(1) = 1;
    CAMB(0xA) = 0x40;
    *(Vec16 *)&CAMW(0x68) = *(Vec16 *)&CAMW(0x48);
    D_80097D2C = 0x200;
    D_800B55FD[0] = 0;
    CAMW(0x24) = CAMW(0xC);
    CAMW(0x28) = CAMW(0x10) & 0xFFF;
    CAMW(0x2C) = CAMW(0x14);
    *(Vec16 *)&CAMW(0x88) = *(Vec16 *)target;
    cur = CAMW(0x28);
    CAMW(0x3C) = dist;
    CAMW(0x40) = yaw;
    CAMW(0x44) = pitch;
    *(s8 *)&CAMB(9) = -4;
    if (yaw < cur) {
        s32 d = cur - yaw;
        s32 lo = cur - 0x1000;
        if (yaw - lo < d) {
            CAMW(0x40) = yaw + 0x1000;
        }
    } else {
        s32 d = yaw - cur;
        s32 hi = yaw - 0x1000;
        if (cur - hi < d) {
            CAMW(0x28) = cur + 0x1000;
        }
    }
}

extern s8 D_800A3962[]; /* extent unknown; incomplete array preserves absolute addressing */

u32 func_8003A13C(void) {
    return (u32) ~D_800A3962[0] >> 31;
}

/* Limits the yaw `yaw` (12-bit angle, on a circle of 0x1000) to the camera's own yaw D_800A3968: the way round that is shorter picks the side;
 * `step` is the largest step allowed from the current yaw, `margin` the margin kept beyond it when the target is on the far side. Returns the
 * angle to use. Called by the scene camera's step func_80038894 with the player's yaw turned round (+0x800).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the camera yaw word is read through the []-declared extern, which the old comment called not a
 * MATCHING form; it is the form docs/compiler.md ("Extern redeclaration") prescribes for an object reached by absolute address. The FUNCTIONAL
 * C (a flag and a shared tail) was 45 lines off; this one returns from each case (gcc merges the three `return want; ... return out;` tails into the asm's
 * one), computes the first far arc in two statements through `out` (one expression, `want - (cam - 0x1000)`, is folded to
 * `(want + 0x1000) - cam`; `out` puts the temporary in v0), and sets `out = want` before the last limit. Its native test src/pc/functest/Camera_yaw_limit.c is kept. */
s32 Camera_yaw_limit(s32 yaw, s32 margin, s32 step) {
    s32 want = yaw & 0xFFF;
    s32 cam = D_800A3968[0] & 0xFFF;
    s32 down, up, out, want_low, limit;

    if (want < cam) {
        down = cam - want;
        out = cam - 0x1000;
        up = want - out;
        if (up < down) {
            if (step < up) {
                return want - step;
            }
            out = cam + margin;
            if (want + 0x1000 < out) {
                return want;
            }
            return out;
        }
        if (step < down) {
            return want + step;
        }
        out = cam - margin;
        if (out < want) {
            return want;
        }
        return out;
    } else {
        down = want - cam;
        want_low = want - 0x1000;
        up = cam - want_low;
        if (up < down) {
            if (step < up) {
                return want + step;
            }
            out = cam - margin;
            if (out < want_low) {
                return want;
            }
            return out;
        }
        if (step < down) {
            return want - step;
        }
        out = want;
        limit = cam + margin;
        if (out < limit) {
            return out;
        }
        return limit;
    }
}

/* The shorter angular distance (on a circle of 0x1000) between the yaw `yaw` and the camera's own yaw D_800A3968. Called by the scene camera's
 * step func_80038894 with the player's yaw turned round (+0x800).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the camera yaw word is read through the []-declared extern, which the old comment called not a
 * MATCHING form; it is the form docs/compiler.md ("Extern redeclaration") prescribes for an object reached by absolute address. The far way
 * round is two statements (as one expression, `want - (cam - 0x1000)`, gcc folds it to `(want + 0x1000) - cam`) and the smaller distance is returned
 * from either branch. Its native test src/pc/functest/Camera_yaw_distance.c (all 4096 x 4096 masked pairs) is kept. */
s32 Camera_yaw_distance(s32 yaw) {
    s32 want = yaw & 0xFFF;
    s32 cam = D_800A3968[0] & 0xFFF;
    s32 near, far;

    near = cam - want;
    if (want < cam) {
        far = cam - 0x1000;
        far = want - far;
    } else {
        near = want - cam;
        far = want - 0x1000;
        far = cam - far;
    }
    if (far < near) {
        return far;
    }
    return near;
}

/* Camera_reset_behind_player (proposed). Copies the current camera setup and resets its pivot to the player, with Y minus 150.
 * Aims yaw opposite the player heading using the strict shorter arc;
 * exact half-turn ties keep the yaw values. */
#ifdef NON_MATCHING
/* FUNCTIONAL: 28 differing lines, 336 / 336 B; global loads and copy/compare registers differ.
 * Equivalence test: src/pc/functest/func_8003A264.c. */
void func_8003A264(void) {
    CameraWork *camera = (CameraWork *)D_800A3958;
    s32 current, goal;
    camera->mode = 2;
    camera->ticks = 0x40;
    camera->position = *(Vec16 *)D_80098678;
    D_80097D2C = 0x200;
    camera->distance = 0x200;
    camera->f24 = D_80098688;
    camera->height = 0x96;
    camera->f44 = 0x30;
    camera->transition = -4;
    current = D_8009868C & 0xFFF;
    camera->target.w[0] = D_800B51C4[0];
    D_800B55FD[0] = 0;
    camera->yaw = current;
    camera->f2C = D_80098690;
    camera->target.w[1] = D_800B51C6[0] - 0x96;
    camera->target.w[2] = D_800B51C8[0];
    goal = (D_800B5206[0] + 0x800) & 0xFFF;
    camera->goal = goal;
    if (goal < current) {
        if (current - goal > 0x1000 - (current - goal))
            camera->goal = goal + 0x1000;
    } else {
        if (goal - current > 0x1000 - (goal - current))
            camera->yaw = current + 0x1000;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A264);
#endif

extern u8 D_8015C006[], D_8015C008[]; /* 0x800 records of 12 bytes: +2 a halfword (set below), +4 a stored address; outside the gp window: [] */
extern u8 D_8013A004[];               /* 0x200 entries of 8 bytes: +4 a word naming an object (0 ends the search) */
void func_8003A538(void);
void Light_reset_defaults(void);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the records indexed by number at their literal addresses (IdxRecord from STAGE_IDX, HedRecord
 * from STAGE_HED, include/stagedata.h). cc1 then forms the byte offsets i * 12 and j * 8 as induction variables (the asm's a3 and a1) and
 * each access as `lui at; addu at,offset,at` (the offset first), as the original does. The byte-offset loops over the []-declared symbols
 * (D_8015C008 + o) were 24 differing lines, 196 vs 204 B (the symbol puts the base first, and cc1 strength-reduces the first read to a pointer);
 * the same byte-offset loops over the literal addresses 26 lines, 176 B (in place, temporary edits, `tools/diff.py Stage_idx_hed_init`). */
/* For each of the 0x800 IDX records whose node word is set, looks that address (low 24 bits) up in the stage's HED records (up to 0x200, a
 * zero node word ends them); on a hit the IDX record's halfword d (+6) is set to the halfword at +2 of the node's first sublist (sub[0]).
 * Then runs Light_reset_defaults and func_8003A538. */
void Stage_idx_hed_init(void) {
    s32 i, j;

    for (i = 0; i < 0x800; i++) {
        if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node == 0) {
            continue;
        }
        for (j = 0; j < 0x200; j++) {
            u32 node = ((HedRecord *)MEMMAP_PTR(STAGE_HED))[j].node;

            if (node == 0) {
                break;
            }
            if ((node & PSX_TAG_ADDR_MASK) == (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node & PSX_TAG_ADDR_MASK)) {
                ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].d = PS1_P(u16, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node)->sub[0])[1];
                break;
            }
        }
    }
    Light_reset_defaults();
    func_8003A538();
}

extern u8 D_80098858, D_80098859[], D_8009885A[], D_8009885C[], D_8009885D[], D_8009885E[], D_80098860[], D_80098861[], D_80098862[];
extern s16 D_80098870, D_80098872[], D_80098874[], D_80098878[], D_8009887A[], D_8009887C[], D_80098880[], D_80098882[], D_80098884[];
extern s32 D_80098900, D_80098904[], D_80098908[];

/* Loads the default scene lighting that func_8003A538 hands to the GTE: the light matrix (nine halfwords from D_80098870: light 0 along
 * (0x93C, 0x93C, 0x93C), light 1 along (0x93C, 0x93C, -0x93C), light 2 zero), the colour matrix bytes from D_80098858 (light 0 grey 0xA0,
 * light 1 grey 0x60, light 2 black; func_8003A538 scales them by 16) and the back colour words from D_80098900 (0xA0 each). The [] externs
 * are objects outside the -G32 gp window that the original reaches through lui.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the one differing line was the bytes' type (s8 loads 0xA0 as -0x60); the colour bytes are u8,
 * as func_8003A538 reads them, and the [] externs are the form docs/compiler.md ("Extern redeclaration") prescribes. */
void Light_reset_defaults(void) {
    D_80098870 = 0x93C;
    D_80098872[0] = 0x93C;
    D_80098874[0] = 0x93C;
    D_80098878[0] = 0x93C;
    D_8009887A[0] = 0x93C;
    D_8009887C[0] = -0x93C;
    D_80098858 = 0xA0;
    D_80098859[0] = 0xA0;
    D_8009885A[0] = 0xA0;
    D_8009885C[0] = 0x60;
    D_8009885D[0] = 0x60;
    D_8009885E[0] = 0x60;
    D_80098880[0] = 0;
    D_80098882[0] = 0;
    D_80098884[0] = 0;
    D_80098860[0] = 0;
    D_80098861[0] = 0;
    D_80098862[0] = 0;
    D_80098900 = 0xA0;
    D_80098904[0] = 0xA0;
    D_80098908[0] = 0xA0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: 25 differing lines, 520 / 524 B. The item pointer and counter use different registers; relocation references remain.
 * Equivalence test: src/pc/functest/func_8003A538.c. */

/* Sets the GTE's back colour, light matrix (nine halfwords from D_80098870 on) and colour matrix (nine bytes from D_80098858, scaled by 16),
 * then walks the stage's list at D_8013A004: for each entry six records (the words at +0x18 of the entry's target), each a header word (size byte
 * +0, count in bits 8..13, in units of two) followed by that many eight-byte items, each handed to func_8003A918. */
void func_8003A538(void) {
    MATRIX m;
    HedRecord *e;
    u32 k;

    SetBackColor(D_80098900, D_80098904[0], D_80098908[0]);
    m.m[0][0] = (u16)D_80098870;
    m.m[0][1] = (u16)D_80098872[0];
    m.m[0][2] = (u16)D_80098874[0];
    m.m[1][0] = (u16)D_80098878[0];
    m.m[1][1] = (u16)D_8009887A[0];
    m.m[1][2] = (u16)D_8009887C[0];
    m.m[2][0] = (u16)D_80098880[0];
    m.m[2][1] = (u16)D_80098882[0];
    m.m[2][2] = (u16)D_80098884[0];
    SetLightMatrix(&m);
    m.m[0][0] = (u8)D_80098858 << 4;
    m.m[1][0] = (u8)D_80098859[0] << 4;
    m.m[2][0] = (u8)D_8009885A[0] << 4;
    m.m[0][1] = (u8)D_8009885C[0] << 4;
    m.m[1][1] = (u8)D_8009885D[0] << 4;
    m.m[2][1] = (u8)D_8009885E[0] << 4;
    m.m[0][2] = (u8)D_80098860[0] << 4;
    m.m[1][2] = (u8)D_80098861[0] << 4;
    m.m[2][2] = (u8)D_80098862[0] << 4;
    SetColorMatrix(&m);
    for (e = MEMMAP_PTR(STAGE_HED); e->node != 0; e++) {
        u32 *rec = PS1_KUSEG_P(u32, (e->node & PSX_TAG_ADDR_MASK));

        for (k = 6; k < 12; k++) {
            u32 *hdr = PS1_KUSEG_P(u32, (rec[k] & PSX_TAG_ADDR_MASK));
            u32 n = (hdr[0] & 0x3F00) >> 7;
            u8 *item = (u8 *)hdr + (4 + (hdr[0] & 0xFF) * 4);
            u32 j;

            for (j = 0; j < n; j += 2, item += 8) {
                func_8003A918(item);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A538);
#endif

/* Lights the models of one fixed list: the same set-up as func_8003A538 (the GTE back colour from D_80098900.., the light matrix from the halfwords at D_80098870.. and the
 * colour matrix from the bytes at D_80098858.., each colour byte times 16), then for each of the six header words at DRAW_LIST_FIRST: the header (a size byte, the item count in
 * bits 8..13) and its eight-byte items, each handed to func_8003A918 (which lights one item's primitives). No arguments, no result. Called once by the SUPPORT screen's state
 * (Support_screen_state, sub-state 3) right after the overlay's start-up; who writes the six list words is not traced.
 * Proposed name `Light_fixed_models` (behaviour: sets the light and walks the fixed list's items through the lighting function); its twin func_8003A538 would be `Light_stage_models`.
 * The rename waits for a match. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_8003A744.c (pc_functest: the calls it makes, in order, with their
 * arguments, on random data; the list's words and headers). Not matched: 34 differing lines at the best form (score 552; the permuter's best 235 in 30 minutes is not a usable
 * source): the order the colour matrix's nine stores are scheduled in, and the registers of the loop's counter and pointer (docs/hard-ptrorder.md). */
void func_8003A744(void) {
    MATRIX matrix;
    u32 list_no = 6;
    u32 *list_word = MEMMAP_PTR(DRAW_LIST_FIRST);

    SetBackColor(D_80098900, D_80098904[0], D_80098908[0]);
    matrix.m[0][0] = (u16)D_80098870;
    matrix.m[0][1] = (u16)D_80098872[0];
    matrix.m[0][2] = (u16)D_80098874[0];
    matrix.m[1][0] = (u16)D_80098878[0];
    matrix.m[1][1] = (u16)D_8009887A[0];
    matrix.m[1][2] = (u16)D_8009887C[0];
    matrix.m[2][0] = (u16)D_80098880[0];
    matrix.m[2][1] = (u16)D_80098882[0];
    matrix.m[2][2] = (u16)D_80098884[0];
    SetLightMatrix(&matrix);
    matrix.m[0][0] = (u8)D_80098858 << 4;
    matrix.m[1][0] = (u8)D_80098859[0] << 4;
    matrix.m[2][0] = (u8)D_8009885A[0] << 4;
    matrix.m[0][1] = (u8)D_8009885C[0] << 4;
    matrix.m[1][1] = (u8)D_8009885D[0] << 4;
    matrix.m[2][1] = (u8)D_8009885E[0] << 4;
    matrix.m[0][2] = (u8)D_80098860[0] << 4;
    matrix.m[1][2] = (u8)D_80098861[0] << 4;
    matrix.m[2][2] = (u8)D_80098862[0] << 4;
    SetColorMatrix(&matrix);
    for (; list_no < 12; list_no++, list_word++) {
        u32 *header = PS1_KUSEG_P(u32, *list_word & PSX_TAG_ADDR_MASK);
        u32 header_word = header[0];
        u32 twice_count;
        u8 *item;
        u32 item_no;

        twice_count = (header_word & 0x3F00) >> 7;
        item = (u8 *)header + 4 + (header_word & 0xFF) * 4; /* PS1-layout: the header's size byte counts words, the items follow it */

        for (item_no = 0; item_no < twice_count; item_no += 2, item += 8) { /* PS1-layout: eight-byte items */
            func_8003A918(item);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A744);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: 122 differing lines, 808 / 780 B. Independent whole-RAM fixture: src/pc/functest/func_8003A918.c; see docs/hard-m7-mainretry4.md. */
/* An item (+4: a primitive count in the top byte, the address of the primitive array below it): lights each 16-byte primitive: a flags
 * word (skipped when bit 26 is set and bit 24 is clear), then three packed corners (signed bytes, the y bytes negated); the face normal (the cross
 * product of two edges, scaled down to keep its largest component under 0x6883, then VectorNormal) goes through NormalColorCol with a
 * mid-grey colour and the result replaces the low 24 bits of the flags word. */
void func_8003A918(u8 *item) {
    SVECTOR v[3];
    CVECTOR in, out;
    VECTOR e1, e2, n, ns;
    typedef struct { u32 flags, a, b, c; } Prim;
    PS1_LAYOUT(Prim, 16);
    u32 w = *(u32 *)(item + 4); /* PS1-layout */
    u32 cnt = w >> 24;
    Prim *prim = PS1_KUSEG_P(Prim, w & PSX_TAG_ADDR_MASK);

    in.r = 0x80;
    in.g = 0x80;
    in.b = 0x80;
    in.cd = 0;
    for (; cnt != 0; cnt--, prim++) {
        u32 flags = prim->flags;
        u32 a, b, c;
        s32 m, s;

        if ((flags & 0x05000000) == 0x04000000) {
            continue;
        }
        a = prim->a;
        b = prim->b;
        c = prim->c;
        v[0].vx = (s8)a;
        v[0].vy = -(s32)((a >> 8) & 0xFF);
        v[0].vz = (s8)(a >> 16);
        v[1].vx = (s8)(a >> 24);
        v[1].vy = -(s32)(b & 0xFF);
        v[1].vz = (s8)(b >> 8);
        v[2].vx = (s8)(b >> 16);
        v[2].vy = -(s32)(b >> 24);
        v[2].vz = (s8)c;
        e1.vx = v[1].vx - v[0].vx;
        e1.vy = v[1].vy - v[0].vy;
        e1.vz = v[1].vz - v[0].vz;
        e2.vx = v[2].vx - v[0].vx;
        e2.vy = v[2].vy - v[0].vy;
        e2.vz = v[2].vz - v[0].vz;
        OuterProduct0(&e1, &e2, &n);
        m = (n.vz < 0 ? -n.vz : n.vz) <
            ((n.vx < 0 ? -n.vx : n.vx) > (n.vy < 0 ? -n.vy : n.vy) ?
             (n.vx < 0 ? -n.vx : n.vx) : (n.vy < 0 ? -n.vy : n.vy)) ?
            ((n.vx < 0 ? -n.vx : n.vx) > (n.vy < 0 ? -n.vy : n.vy) ?
             (n.vx < 0 ? -n.vx : n.vx) : (n.vy < 0 ? -n.vy : n.vy)) :
            (n.vz < 0 ? -n.vz : n.vz);
        s = 0;
        if (m >= 0x6883) {
            do {
                m >>= 1;
                s++;
            } while (m >= 0x6883);
        }
        ns.vx = n.vx >> s;
        ns.vy = n.vy >> s;
        ns.vz = n.vz >> s;
        VectorNormal(&ns, &e1);
        v[0].vx = e1.vx;
        v[0].vy = e1.vy;
        v[0].vz = e1.vz;
        NormalColorCol(&v[0], &in, &out);
        prim->flags = (out.r | ((u32)out.g << 8) | ((u32)out.b << 16)) | ((flags >> 24) << 24);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A918);
#endif

/* The node address the stage's HED table (include/stagedata.h, STAGE_HED) pairs with the key key: the first record whose key word equals it, going on
 * while the node word of the next record is not 0 (the {0, 0} terminator) and not past 0x800 records; 0 when there is none.
 * MATCHING (m7-farmperm3, a farm permuter best of score 10; the functest src/pc/functest/func_8003AC24.c stays): the table is addressed from the literal at each of the three uses,
 * not through a pointer local (15 differing lines). */
s32 func_8003AC24(s32 key) {
    u32 i;

    for (i = 0; ((HedRecord *)MEMMAP_PTR(STAGE_HED))[i].node != 0; i++) {
        if (i >= 0x800) {
            return 0;
        }
        if ((s32)((HedRecord *)MEMMAP_PTR(STAGE_HED))[i].key == key) {
            return (s32)((HedRecord *)MEMMAP_PTR(STAGE_HED))[i].node;
        }
    }
    return 0;
}

/* Replaces the address word of record `slot` of the IDX records (12 bytes each from STAGE_IDX, the node word at +8: D_8015C008) with the node
 * address func_8003AC24 finds for `key` (0 when the key is not in the HED table) and returns the word it replaced.
 * MATCHING (m7-swfix16; was FUNCTIONAL at 2 differing lines): the record is indexed from the literal address (IdxRecord at STAGE_IDX, the form
 * st00's func_80115B64 matched with in m7-swfix14), which assembles to the asm's `addu at,s0,at`; the symbol forms `D_8015C008 + slot * 12`
 * give gas's `addu at,at,s0` (2 differing lines, docs/hard-ptrorder.md). `.venv/bin/python tools/diff.py func_8003AC9C`: MATCH. */
s32 func_8003AC9C(s32 slot, s32 key) {
    s32 old = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[slot].node;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[slot].node = func_8003AC24(key);
    return old;
}

/* Sets the node word (+8) of IDX record `rec` to `node`.
 * The record is indexed from the literal address (IdxRecord at STAGE_IDX), the form func_8003AC9C matched with: it assembles to the asm's `addu at,v0,at`. */
void Stage_idx_set_node(s32 rec, u32 node) {
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].node = node;
}

extern u32 D_80089F64[], D_80089F68[], D_80089F6C[], D_80089F70[], D_80089F74[], D_80089F78[]; /* outside the gp window: [] */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 func_8003B360(s32 rec);
s32 func_8003B540(s32 stage, s32 rec, s32 state);
extern s8 Game_stage[], D_80089F04[];
extern u8 D_80097D74[][7]; /* seven states for each of the four levels, used by func_8003BA58; the rows are seven bytes wide (`[level][i]`) because that is the form the permuter found at score 0 for the last loop */
extern s32 D_800BD3B8[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence test src/pc/functest/func_8003AD14.c (an asm model on the whole RAM, the calls recorded).
 * Objects outside the -G32 gp window are declared [] here, a MATCHING form (the m7-swfix17 ruling, docs/compiler.md "Extern redeclaration").
 * m7-lane6big10: 15,922 -> 312 (`tools/diff.py func_8003AD14 --nonmatching`: 57 lines, the asm's 1,068 B; the old form 760 B). The forms, each
 * measured: the table as three nested loops over [2][2][4] and the walk as 0x800 records in blocks of 16, one choice word read per block
 * (`base[i >> 4]`; together 6,791), the record number written `i + j` at each use (a local of its own is strength-reduced: 4,972); the
 * halfword +6 through the literal `STAGE_IDX + 6` (the asm's hoisted 0x8015C006: 1,082 from 3,207); the walk reusing the table's `i` / `j`
 * (NEEDED: the asm's saved registers and spill slots; fresh counters 547, the other pairs 337 to 397, `k` outer with `i = k + j` 982).
 * Left: register choice only (the walk's outer counter in s5 against the asm's s3, the table loop's pointer and `k` swapped); every
 * declaration order gives the same. */
extern u32 D_80089F24[2][2][4]; /* the 16 keys of func_8003AD14's table: [untagged][choice - 1][group] */
extern s16 D_8015D554[], D_8015D7A0[]; /* two vectors of three halfwords in the stage window */
s32 func_8003AC24(s32 key);
s32 func_8003B2D4(s32 stage, s32 rec);
void func_8003B5B4(void);

/* Picks, for each of the 0x800 records of D_8015C008 (see Stage_idx_hed_init; it stops at the first record whose address word is 0), one of four
 * table entries: a 2-bit choice from the stage's choice words (0: the record's halfword +6 to 0; 3: nothing; 1 and 2: the halfword to 0x64 / 0xC8 and the word
 * to an entry of the 16-entry table built from D_80089F24 by func_8003AC24, the group from bits 15..14 of the word the object's pointer +0x18
 * names, the choice by the choice and by whether the object is a 0x8100xxxx-tagged one in stage 5 or 6). Before that, in stage 6, two
 * vectors in the stage window are set from func_8003B2D4's answers for 0x1C7 and 0x1F8. The first record's word is 1 during the walk and
 * 0 after it. Nothing runs when the stage's group byte D_80089F04 is negative. */
void func_8003AD14(void) {
    s32 tbl[2][2][4];
    s32 stage, grp, i, j, k;
    u32 bits;
    s32 *base;

    if (*(u16 *)D_800C1B74 != 0) { /* PS1-layout: the low halfword of the word D_800C1B74, the bytes D_800C1B74 / D_800C1B75 */
        func_8003B5B4();
    }
    stage = Game_stage[0];
    grp = D_80089F04[stage];
    if (grp < 0) {
        return;
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 4; k++) {
                tbl[i][j][k] = func_8003AC24(D_80089F24[i][j][k]);
            }
        }
    }
    if (Game_stage[0] == 6) {
        if ((u32)(func_8003B2D4(6, 0x1C7) - 1) < 2) {
            D_8015D554[0] = -0x1200;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA00;
        } else {
            D_8015D554[0] = -0x11F0;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA10;
        }
        if ((u32)(func_8003B2D4(6, 0x1F8) - 1) < 2) {
            D_8015D7A0[0] = 0x2000;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE00;
        } else {
            D_8015D7A0[0] = 0x2010;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE10;
        }
    }
    base = &D_800BD3B8[grp * 0x80];
    /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
        bits = base[i >> 4];
        for (j = 0; j < 16; j++) {
            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
                return;
            }
            if (i + j != 0) {
                switch ((bits >> (j * 2)) & 3) {
                case 0:
                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
                    break;
                case 1:
                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    } else {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    }
                    break;
                case 2:
                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    } else {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    }
                    break;
                }
            }
        }
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AD14);
#endif

/* MATCHING (m7-swfix18; was FUNCTIONAL): the flag word is read through PS1_KUSEG_P (include/memmap.h), which is the plain 24-bit address on the PS1 and
 * the KSEG0 alias on the PC, so the PS1 code has no extra `or`; the IDX records are indexed by number at their literal address (IdxRecord from STAGE_IDX),
 * which gives the asm's `addu at,offset,at`. The old C (PS1_KSEG0_BASE ored in, byte offsets over the [] symbols D_8015C008/6) was 31 differing lines,
 * 320 vs 312 B (in place, a temporary edit, `tools/diff.py func_8003B140`). Native test src/pc/functest/func_8003B140.c.
 * The twin of func_8003AD14's walk over the 0x800 records of D_8015C008 (it stops at the first record whose address word is 0), for the stage's
 * group of 2-bit words D_800BD3B8: for each record but the first, the object's flag word (the word at the address stored at the object's +0x18) with a bit in its
 * top nibble leaves the record's 2-bit choice alone unless the record's halfword d (+6) has no bit in 0xFFF, which clears it; a flag word with an empty top nibble sets
 * the choice to 3. The first record's word is 1 during the walk and 0 after a complete one (an early stop leaves the 1). Runs func_8003BC44 first; nothing
 * else runs when the stage's group byte D_80089F04 is negative. */
void func_8003BC44(void);
void func_8003B140(void) {
    s32 grp, g, s, n;
    u32 bits;
    u32 *base;

    func_8003BC44();
    grp = D_80089F04[Game_stage[0]];
    if (grp < 0) {
        return;
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
    base = (u32 *)&D_800BD3B8[grp * 0x80];
    for (g = 0; g < 0x800; g += 16) {
        bits = base[g >> 4];
        for (s = 0; s < 16; s++) {
            n = g + s;
            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[n].node == 0) {
                return;
            }
            if (n != 0) {
                if ((*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[n].node)->sub[0] & PSX_TAG_ADDR_MASK) & 0xF0000000) == 0) {
                    bits |= 3 << (s * 2);
                } else if ((((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[n].d & 0xFFF) == 0) {
                    bits &= ~(3 << (s * 2));
                }
            }
        }
        base[g >> 4] = bits;
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 0;
}

extern s32 D_800BE1B4[], D_800B6230[], D_800BD3B8[]; /* a 0x380-word buffer ends at D_800BE1B8; extents unknown */

/* With `copy` 0 fills the 0x380-word buffer ending at D_800BE1B8 with -1; otherwise copies 0x70 bytes from D_800BD3B8 to D_800B6230. */
void func_8003B278(s32 copy) {
    s32 *p;
    s32 n;

    if (copy == 0) {
        s32 fill = -1;

        n = 0x37F;
        p = D_800BE1B4;
        do {
            *p-- = fill;
        } while (--n >= 0);
    } else {
        func_800176DC(D_800B6230, D_800BD3B8, 0x70);
    }
}

/* func_8003B360 for the stage `stage` and without its object check: the 2-bit choice of the stage window record `rec` in the group's bitmap D_800BD3B8; -1 for a negative record or a
 * stage without a group. */
s32 func_8003B2D4(s32 stage, s32 rec) {
    s32 grp;
    u8 *row;
    u32 word;

    if (rec < 0) {
        return -1;
    }
    grp = D_80089F04[stage];
    if (grp < 0) {
        return -1;
    }
    row = (u8 *)D_800BD3B8 + ((u32)grp << 9); /* PS1-layout: a group is 0x200 bytes */
    word = *((u32 *)row + (rec >> 4));
    switch ((word >> ((rec & 0xF) * 2)) & 3) {
    case 1:
        return 1;
    case 0:
        return 0;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return -1;
    }
}

/* The choice recorded for the stage window record `rec` (a 2-bit field in the group's bitmap D_800BD3B8, set by func_8003B540): -1 for no record or no group in this stage, 0 when the record's
 * object halfword has no id (its low 12 bits), else the choice 0..3. */
s32 func_8003B360(s32 rec) {
    s32 grp;
    u8 *row;
    u32 word;

    if (rec < 0) {
        return -1;
    }
    grp = D_80089F04[Game_stage[0]];
    if (grp < 0) {
        return -1;
    }
    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 6 + rec * 12) & 0xFFF) != 0) { /* PS1-layout: the halfword at +6 of record rec */
        row = (u8 *)D_800BD3B8 + ((u32)grp << 9);
        word = *((u32 *)row + (rec >> 4));
        switch ((word >> ((rec & 0xF) * 2)) & 3) {
        case 1:
            return 1;
        case 0:
            return 0;
        case 2:
            return 2;
        case 3:
            return 3;
        default:
            return -1;
        }
    }
    return 0;
}


extern s8 Game_stage[], D_80089F04[];
extern s32 D_800BD3B8[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

/* The stage's 2-bit choice for record `rec_no` (the word D_800BD3B8[group * 0x80 + (rec_no >> 4)], the pair rec_no & 15 of it), returned as it is (0..3);
 * -1 for a negative record number or a negative group byte. */
s32 func_8003B420(s32 rec_no) {
    s32 grp;
    u32 v;
    u32 *q;
    u32 w;

    if (rec_no < 0) {
        return -1;
    }
    grp = D_80089F04[Game_stage[0]];
    if (grp < 0) {
        return -1;
    }
    q = (u32 *)((u8 *)D_800BD3B8 + ((u32)grp << 9)); /* PS1-layout: a group is 0x200 bytes */
    w = q[rec_no >> 4];
    v = (w >> ((rec_no & 0xF) * 2)) & 3;
    switch (v) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return -1;
    }
}

/* Stage_choice_increment (proposed). Increments a packed two-bit choice in the selected group.
 * Negative inputs fail; the saturated value 3 returns zero without a store. */
#ifdef NON_MATCHING
/* FUNCTIONAL: increments the stage record's two-bit choice up to three.
 * Returns -1 for a negative record or group, zero if full, otherwise one.
 * Equivalence test: src/pc/functest/func_8003B4BC.c. */
s32 func_8003B4BC(s32 stage, s32 record) {
    s32 group;
    u32 *word, *row;
    u32 shift, choice;

    if (record < 0) return -1;
    group = D_80089F04[stage];
    if (group < 0) return -1;
    row = (u32 *)((u8 *)D_800BD3B8 + group * 512); /* PS1-layout */
    word = &row[record >> 4];
    shift = (record & 15) * 2;
    choice = (*word >> shift) & 3;
    if (choice == 3) return 0;
    choice++;
    *word = (*word & ~(3u << shift)) | (choice << shift);
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B4BC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_8003B540.c (pc_functest). Not matched: the best C found (the permuter reached 15 of 35) keeps the group row and the word
 * address in other registers than the original (docs/hard-ptrorder.md, m7-userpath47). The plain form leaves 5 lines; the only match found, `(u32 *)row - -(rec >> 4)`, steers the register
 * order of an address add with a cancelling negation, a device the no-device ruling rejects (m7-lane4g review, 2026-10-24; docs/hard-m7-lane4h.md). */
/* Sets the 2-bit choice of the stage window record `rec` to `state` (not masked: a state above 3 reaches the neighbouring pairs) in the stage's group of D_800BD3B8; returns 1, or -1 for a
 * negative record or a stage without a group. */
s32 func_8003B540(s32 stage, s32 rec, s32 state) {
    u8 *row;
    u32 *word;
    s32 sh;

    if (rec < 0) {
        return -1;
    }
    stage = D_80089F04[stage];
    if (stage < 0) {
        return -1;
    }
    row = (u8 *)D_800BD3B8 + ((u32)stage << 9); /* PS1-layout: a group is 0x200 bytes */
    word = (u32 *)row + (rec >> 4);
    sh = (rec & 0xF) * 2;
    *word = (*word & ~(3 << sh)) | ((u32)state << sh);
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B540);
#endif
