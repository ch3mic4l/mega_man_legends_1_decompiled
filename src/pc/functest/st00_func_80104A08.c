/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table slots, class bytes and expected words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80104A08` of the st00 overlay (src/ovl/st00/text.c; the C symbol of the PC build is st00__func_80104A08): the reset of an actor
 * record at a stage start. Its five callees are all C on the PC and run for real (func_8002F9C4 -> func_8002FA38, func_80036478, func_80048E6C -> func_80048EA4 /
 * Map_cells_around_point / func_8004B3C0, func_800322A8 -> func_80033A28 / func_8003346C -> RotMatrix / Actor_joint_pose_build -> MulMatrix0 / ScaleMatrix / ApplyMatrix, Sce_flag_test):
 * no recording double. The expectation comes from the original asm, read instruction by instruction (func_80104A08.s of the matching build's split):
 *
 *   - byte +0 |= 2 (stored in the delay slot of the first call), halfwords +0x54 and +0x58 = 0, word +0x64 = 0, then func_8002F9C4(rec, 0): the lookup of the record in
 *     the table at the PS1 address 0x8016C000 (count, then 16-byte entries; class from the byte +1, entry byte 1 = the byte +2; no key): a hit copies from the entry into
 *     the record by class (0x20 and 0x40: 0x18 words from p4 + 0x10 to +0xF8, +0x9C = the word p8 points at, +0xA0 = p8 + 4, +0x88 = p4, +0x90 = pC; 0x10 and 0x60: +0x88 = p4;
 *     0x80 and 0xE0: +0x14 = p4; any other class nothing);
 *   - word +0x158 = 0x02000200, word +0x15C = 0x200, halfword +0x348 = 0xE, words +0x34C, +0x350 = 0; the byte +2 is read before the +0x34C store; the word D_80098844
 *     (the PS1 address of a table of descriptor addresses) is read after the +0x34C / +0x350 stores; words +0x35C and +0x360 = 0; the descriptor is the table's word at index
 *     rec[+2] and its byte 0xF is loaded AFTER the +0x35C / +0x360 stores (a descriptor inside the record can lie on them);
 *   - func_80036478(rec + 0x36C, d[0xF], -0x60): bytes +0x372 = d[0xF], +0x373 = 0, +0x37B = 0xFA (0xFFFFFFA0 >> 4 = 0x0FFFFFFA);
 *   - the halfword +0x1A is read (after the call), +0x37E = 4, +0x1A = 0, +0x37C = the old +0x1A; the table word is read again, the byte +2 again; d[8] (a byte of
 *     the descriptor, loaded AFTER func_80036478: a descriptor can lie on +0x372, +0x373, +0x37B) = v; word +0x78 = the address of D_8011BF50, word +0x10 = 0, halfwords +0x6E,
 *     +0xB0, +0xB2 = v;
 *   - the byte +3 picks the branch (beqz / beq 1 / the rest). 0: y = func_80048E6C(rec), halfword +0x16 = y, word +0x20 = y << 16, bytes +8 = 1, +9 = 0, halfword +0xA = 0,
 *     func_800322A8(rec, 0, 0). 1 with Sce_flag_test(halfword +0x37C) = 0 (the flag Sce_flag[n >> 3] & (0x80 >> (n & 7)) clear): +8 = 1, +9 = 4, +0xA = 0xFF, +0xB = 0,
 *     +0 &= 0xFD, func_800322A8(rec, 0, 0), halfword +0x348 = (+0x348 | 0x40) & 0xFFF9, no func_80048E6C. Any other (incl. 1 with the flag set): as 0 with +9 = 1 and, after
 *     func_800322A8, halfword +0x66 = 0. Last: halfword +0x15E = 0x4210.
 *
 * What the callees do on this scene (the scene is built so that these hold; the numbers are derived from the callees' documented effects, not from the C under test):
 *   - func_80048E6C on an empty grid (scratchpad halfword 0x44 = 0, so the scan lists nothing) copies the 8 bytes at +0x14 to scratchpad 0xC0, the three words at D_8011BF50 to
 *     scratchpad 0x124 / 0x128 / 0x12C and returns 0x7FFF + the signed halfword at scratchpad 0x12E (the high half of the third word);
 *   - func_800322A8(rec, 0, 0): +0xAC = 0, +0x94 = +0x98 = the animation address (the word at the table +0x90 points at), +0xA4 = that entry's first word; the frame
 *     (the entry's first byte picks it from the list the word at p8 + 4 points at) is copied (0x20 words) to scratchpad 0x180, and 75 12-bit fields (little-endian bit stream)
 *     unpacked into halfwords at scratchpad 0x120 + 2 * ((k / 3) * 4 + k % 3) (the first three sign-extended, the pad halfwords left alone); the root matrix (yaw +0x56 = 0: the
 *     identity, 0x1000) is scaled per axis by the halfwords +0x158, +0x15A, +0x15C shifted left by the scratchpad byte 0x74 (or, with +6 & 0x40, by 16 * the bytes at +0x388 /
 *     +0x540 for the class 0x40, shifted likewise) and stored at +0x160, the first joint matrix (joint count byte +0xF9 = 0: no further joints) is the identity at +0x1E8
 *     (+0x240 for the class 0x40), the vector at scratchpad 0x120 is shifted left by 3 and rotated by the root matrix (MAC = diag * v >> 12, floor) and +0x180 / +0x182 / +0x184
 *     = MAC + (position halfword << shift). The translation words of the root matrix (+0x174 .. +0x17F) are the stack matrix's, never initialised, in the original too: the
 *     12 bytes are zeroed in every image compared.
 *
 * Expectations. (1) The literal rows: the complete image of everything setup() writes (the record 0x600 bytes with the whole fixture arena around it, scratchpad 0..0x1FF, the
 * whole 0x2000-byte flag window, the entry table, D_80098844, the vector) = the initial image with only the changes listed by hand, the callees' included, and every other
 * byte of ps1ram (2 MiB) and of the scratchpad (8 KiB) = the starting state (`base_*`, checked after the model and after the C; a run that left a byte changed gets the whole
 * state restored before the next, and the test ends with a restoration check against `orig_*`). The rows use a joint count of 0, the yaw 0 and frame fields packed by hand;
 * the descriptor-overlap rows put the descriptor on the stores of the function itself. The only masked bytes are the twelve of the root matrix's translation (+0x174..+0x17F).
 * (2) `model()`, the asm's code over the same bytes in the asm's load and store order with the real callees, run first on the initial state, then the state restored and the C
 * run: model == literal == C on the whole image and on all 64 GTE registers. The controls: the collateral-store control inside the windows (`fi_control`), the outside-the-windows
 * stray stores (`outside_controls`: 15 places, among them ps1ram 0x180000, the first and last byte, the byte before and after each window, scratchpad 0x200 and 0x1FFF) and the
 * 17 model-only controls (`g_wrong` 1..17, each rejected by a literal row). (3) Seeded random cases with the paths
 * counted: every class, the flag set and clear, every branch of the byte +3, the joint count 0..3, yaw, shift 0..3, the table in KSEG0 and KSEG1, descriptors on the record.
 * Mutation note: the mutants that remove one of the C's two PS1_ORDER() barriers (or the second read of D_80098844) survive, and are equivalent. PS1_ORDER() is a host
 * compiler barrier (a no-op on the PS1): the host compiler may assume that a store through the record pointer does not alias the named global D_80098844 and so move its
 * load across the stores at +0x35C / +0x360 and +0x37C, so the barriers keep the asm's order for that aliasing purpose. A test can tell the orders apart only with a record that
 * contains the global's address, an invalid pointer on the PS1 too; in every valid record the global does not change between the reads.
 * The libgte quarter-wave table D_80092348 is zero in the test's RAM: the test writes 4096 * sin(2 pi i / 4096) there and restores it afterwards. */
#include "functest.h"

#include "fullimg.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "gte_state.h"

#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "scene.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void st00__func_80104A08(StgRec *rec);
void func_8002F9C4(u8 *rec, u8 *key);
void func_80036478(u8 *rec, u8 a1, u32 a2);
s32 func_80048E6C(u8 *rec);
void func_800322A8(u8 *rec, s32 a1, s32 a2);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */

#define AR_OFF 0x001F0000u /* the arena: the record and the structures around it */
#define AR_LEN 0x1400u
#define REC_LEN 0x600u
#define PT_OFF 0x0600u  /* the descriptor-address table: 256 words (rec[+2] indexes it) */
#define DS_OFF 0x0A00u  /* 8 descriptors of 0x40 bytes */
#define SRC_OFF 0x0C00u /* 4 source blocks of 0x100 bytes (the copy of the classes 0x20 / 0x40 reads from +0x10) */
#define P8_OFF 0x1000u  /* 2 blocks of 0x20: word 0 = the vector table address, word 1 = the frame-list address */
#define SV_OFF 0x1040u  /* 2 vector tables of 0x80 bytes */
#define T9_OFF 0x1140u  /* 2 tables of 0x10: word 0 = the animation address */
#define AN_OFF 0x1160u  /* 2 animations of 0x20 bytes: entry 0 = 8 bytes, byte 0 = the frame number */
#define FA_OFF 0x11A0u  /* 2 frame lists of 0x20 bytes: 4 words (frame addresses) */
#define FR_OFF 0x1200u  /* 4 frames of 0x80 bytes */
#define ENT_OFF 0x0016C000u /* ENTRY_TABLE_STAGE */
#define ENT_LEN 0x60u
#define FLG_OFF 0x000BE378u /* Sce_flag: the event flags */
#define FLG_LEN 0x2000u /* the whole window setup() fills: the image holds all of it */
#define FLG_FILL FLG_LEN
#define TW_OFF 0x00098844u /* D_80098844 */
#define VEC_OFF 0x0011BF50u /* D_8011BF50 */
#define VEC_LEN 0x10u
#define SP_LEN 0x200u
#define MASK_LO 0x174u /* the root matrix's translation */
#define MASK_HI 0x180u

typedef struct {
    u8 ar[AR_LEN];
    u8 sp[SP_LEN];
    u8 flg[FLG_LEN];
    u8 ent[ENT_LEN];
    u8 tw[4];
    u8 vec[VEC_LEN];
} Img;

typedef struct {
    u8 pre[REC_LEN];
    u8 cls1, f02, f03, flag6;
    u16 w, yaw;
    u8 shift;
    u8 ki, ke, s;  /* the variant of the record's own pointers, of the entry's (classes 0x20 / 0x40), the source block */
    u8 kb;         /* bit 0: the table / descriptors in KSEG1; bit 1: the entry pointers; bit 2: the blocks */
    u8 aidx[2];    /* each animation's frame number */
    u8 atail[2][4];
    u8 src[4][0x80];
    u8 sv[2][0x80];
    u8 frame[4][0x80];
    s16 fld[4][3];
    u8 v, a1;      /* d[8], d[0xF] of the descriptor the table gives */
    int xa1, xv;   /* a row's expected d[0xF] (after the stores at +0x35C / +0x360) and d[8] (after func_80036478), -1 = the descriptor's */
    u32 ovl;       /* the descriptor lies in the record at this offset (0 = it does not) */
    int flagbit;
    u32 vec[3];
    u32 rp4, rp8, rpC;
    u8 pack;       /* the frames are packed from fld[] (a row), else random */
} Case;

static u32 rng_state = 0x104A08u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u8 sentinel(u32 k) { return (u8)(0xA5u ^ (k * 0x2Fu) ^ (k >> 8)); }

static int g_wrong;
static unsigned fx_fail;
#define RK(c) do { if (!(c)) { fx_fail++; fprintf(stderr, "st00 func_80104A08 (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } while (0)

/* the lookup class of a record: the type byte's class (func_8002FE74's rule, as documented in func_8002FA38.c's test), 0x60 with the byte +2 >= 0x80 becoming 0x10 */
static u32 classify(u8 b1, u8 b2) {
    u32 c;

    if (b1 < 0x20)
        c = b1 & 0x10;
    else {
        c = b1 & 0xE0;
        if (c == 0xA0)
            c = 0x80;
    }
    if (c == 0x60 && b2 >= 0x80)
        c = 0x10;
    return c;
}

static u32 AD(u32 rel, u32 k1) { return (k1 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + AR_OFF + rel; }
static u8 *PH(u32 a) { return ps1ram + (a & 0x1FFFFFu); } /* the host byte of a PS1 address in KSEG0 / KSEG1 RAM */

/* ---- the fixture ---- */
static void put_entry(u8 *e, u8 cls, u8 b1, u8 b2, u32 p4, u32 p8, u32 pC) {
    e[0] = cls;
    e[1] = b1;
    e[2] = b2;
    e[3] = 0;
    wr32(e + 4, p4);
    wr32(e + 8, p8);
    wr32(e + 12, pC);
}

static void pack3(u8 *f, s16 x, s16 y, s16 z) { /* three 12-bit fields from bit 0 of the frame, then zero up to byte 0x6F; byte 0x70's low nibble (field 74) zero */
    u32 bits = ((u32)x & 0xFFF) | (((u32)y & 0xFFF) << 12);
    u32 hi = (u32)z & 0xFFF;

    memset(f, 0, 0x80);
    f[0] = (u8)bits;
    f[1] = (u8)(bits >> 8);
    f[2] = (u8)(bits >> 16);
    f[3] = (u8)hi;
    f[4] = (u8)(hi >> 8);
    f[0x70] = 0xA0;
    for (u32 k = 0x71; k < 0x80; k++)
        f[k] = (u8)(0x5A + k);
}

static void setup(const Case *c) {
    u8 *ar = ps1ram + AR_OFF;
    u32 k, i, ecls = classify(c->cls1, c->f02), k1 = c->kb & 1, k2 = (c->kb >> 1) & 1, k4 = (c->kb >> 2) & 1;
    u8 *e = ps1ram + ENT_OFF;
    u32 used = c->f02 % 8u;

    for (k = 0; k < AR_LEN; k++)
        ar[k] = sentinel(k);
    memcpy(ar, c->pre, REC_LEN);
    ar[1] = c->cls1;
    ar[2] = c->f02;
    ar[3] = c->f03;
    ar[6] = c->flag6;
    wr16(ar + 0x1A, c->w);
    wr16(ar + 0x56, c->yaw);
    wr32(ar + 0x90, AD(T9_OFF + 0x10u * c->ki, k4));
    wr32(ar + 0x9C, AD(SV_OFF + 0x80u * c->ki, k4));
    wr32(ar + 0xA0, AD(P8_OFF + 0x20u * c->ki + 4, k4));
    for (i = 0; i < 256; i++)
        wr32(ar + PT_OFF + 4 * i, AD(DS_OFF + 0x40u * (i % 8u), (k1 ^ i) & 1u));
    if (c->ovl != 0)
        wr32(ar + PT_OFF + 4 * c->f02, PS1_KSEG0_BASE + AR_OFF + c->ovl);
    ar[DS_OFF + 0x40u * used + 8] = c->v;
    ar[DS_OFF + 0x40u * used + 0xF] = c->a1;
    for (i = 0; i < 4; i++)
        memcpy(ar + SRC_OFF + 0x100u * i, c->src[i], 0x80);
    for (i = 0; i < 2; i++) {
        wr32(ar + P8_OFF + 0x20u * i, AD(SV_OFF + 0x80u * i, k4));
        wr32(ar + P8_OFF + 0x20u * i + 4, AD(FA_OFF + 0x20u * i, k4));
        memcpy(ar + SV_OFF + 0x80u * i, c->sv[i], 0x80);
        wr32(ar + T9_OFF + 0x10u * i, AD(AN_OFF + 0x20u * i, k4));
        ar[AN_OFF + 0x20u * i] = c->aidx[i];
        memcpy(ar + AN_OFF + 0x20u * i + 1, c->atail[i], 3);
        for (k = 0; k < 4; k++)
            wr32(ar + FA_OFF + 0x20u * i + 4 * k, AD(FR_OFF + 0x80u * k, k4));
    }
    for (i = 0; i < 4; i++) {
        if (c->pack)
            pack3(ar + FR_OFF + 0x80u * i, c->fld[i][0], c->fld[i][1], c->fld[i][2]);
        else
            memcpy(ar + FR_OFF + 0x80u * i, c->frame[i], 0x80);
    }
    /* the entry table: wrong class / right byte, right class / wrong byte, the hit, a second hit that must not win */
    for (k = 0; k < ENT_LEN; k++)
        e[k] = sentinel(0x500 + k);
    wr32(e, 4);
    put_entry(e + 4, (u8)(ecls ^ 0x20), c->f02, 0, 0x11111111u, 0x22222222u, 0x33333333u);
    put_entry(e + 20, (u8)ecls, (u8)(c->f02 ^ 1), 0, 0x44444444u, 0x55555555u, 0x66666666u);
    if (ecls == 0x20 || ecls == 0x40) {
        put_entry(e + 36, (u8)ecls, c->f02, 0, AD(SRC_OFF + 0x100u * c->s, k2), AD(P8_OFF + 0x20u * c->ke, k2), AD(T9_OFF + 0x10u * c->ke, k2));
        put_entry(e + 52, (u8)ecls, c->f02, 0, AD(SRC_OFF + 0x100u * ((c->s + 1u) & 3u), k2), AD(P8_OFF + 0x20u * (c->ke ^ 1u), k2), AD(T9_OFF + 0x10u * (c->ke ^ 1u), k2));
    } else {
        put_entry(e + 36, (u8)ecls, c->f02, 0, c->rp4, c->rp8, c->rpC);
        put_entry(e + 52, (u8)ecls, c->f02, 0, c->rp4 ^ 0x00F00F00u, c->rp8 ^ 0x0F0F0000u, c->rpC ^ 0x000FF000u);
    }
    for (k = 0; k < FLG_FILL; k++)
        ps1ram[FLG_OFF + k] = sentinel(0x100 + k);
    if (c->flagbit)
        ps1ram[FLG_OFF + (c->w >> 3)] |= (u8)(0x80u >> (c->w & 7));
    else
        ps1ram[FLG_OFF + (c->w >> 3)] &= (u8)~(0x80u >> (c->w & 7));
    for (k = 0; k < SP_LEN; k++)
        g_scratch[k] = sentinel(0x1000 + k);
    wr16(g_scratch + 0x44, 0); /* the empty grid */
    g_scratch[0x74] = c->shift;
    wr32(ps1ram + TW_OFF, AD(PT_OFF, k1));
    for (k = 0; k < VEC_LEN; k++)
        ps1ram[VEC_OFF + k] = sentinel(0x600 + k);
    wr32(ps1ram + VEC_OFF, c->vec[0]);
    wr32(ps1ram + VEC_OFF + 4, c->vec[1]);
    wr32(ps1ram + VEC_OFF + 8, c->vec[2]);
}

static void snap(Img *im) {
    memcpy(im->ar, ps1ram + AR_OFF, AR_LEN);
    memcpy(im->sp, g_scratch, SP_LEN);
    memcpy(im->flg, ps1ram + FLG_OFF, FLG_LEN);
    memcpy(im->ent, ps1ram + ENT_OFF, ENT_LEN);
    memcpy(im->tw, ps1ram + TW_OFF, 4);
    memcpy(im->vec, ps1ram + VEC_OFF, VEC_LEN);
}
static void mask_img(Img *im) {
    memset(im->ar + MASK_LO, 0, MASK_HI - MASK_LO);
}

/* The whole machine state. `Img` is the part setup() writes and the function may legitimately change (the windows below, scratchpad 0..SP_LEN); everything else
 * in ps1ram (2 MiB) and in the scratchpad (8 KiB) must be exactly what it was before the run: `base_*` is that state (the test's initial RAM with the sine table
 * filled), `orig_*` the state before the test touched anything. */
typedef struct {
    u32 lo, len;
} Win;
static const Win RWIN[] = { /* ascending, disjoint: the ps1ram windows setup() writes completely */
    {TW_OFF, 4}, {FLG_OFF, FLG_LEN}, {VEC_OFF, VEC_LEN}, {ENT_OFF, ENT_LEN}, {AR_OFF, AR_LEN},
};
#define NRWIN (sizeof(RWIN) / sizeof(RWIN[0]))
static u8 orig_ram[PS1_RAM_SIZE], orig_sp[PS1_SCRATCH_SIZE];
static u8 base_ram[PS1_RAM_SIZE], base_sp[PS1_SCRATCH_SIZE];
static int g_dirty; /* an earlier run left a byte outside the windows changed: the next one restores the whole state first */

/* The first byte of ps1ram or of the scratchpad outside the windows that differs from `ref_*`: 0 when none, else 1 (ram, *off) or 2 (scratchpad, *off) */
static int outside_diff(const u8 *ref_ram, const u8 *ref_sp, u32 *off) {
    u32 pos = 0, i, k;

    for (i = 0; i <= NRWIN; i++) {
        u32 end = i < NRWIN ? RWIN[i].lo : PS1_RAM_SIZE;

        if (end > pos && memcmp(ps1ram + pos, ref_ram + pos, end - pos) != 0) {
            for (k = pos; k < end; k++)
                if (ps1ram[k] != ref_ram[k]) {
                    *off = k;
                    return 1;
                }
        }
        if (i < NRWIN)
            pos = RWIN[i].lo + RWIN[i].len;
    }
    if (memcmp(g_scratch + SP_LEN, ref_sp + SP_LEN, PS1_SCRATCH_SIZE - SP_LEN) != 0) {
        for (k = SP_LEN; k < PS1_SCRATCH_SIZE; k++)
            if (g_scratch[k] != ref_sp[k]) {
                *off = k;
                return 2;
            }
    }
    return 0;
}

static void restore_from(const u8 *ram, const u8 *sp) {
    memcpy(ps1ram, ram, PS1_RAM_SIZE);
    memcpy(g_scratch, sp, PS1_SCRATCH_SIZE);
}

/* the stray-store control: after each execution a byte at this place is changed (the same change after the model and the C) */
static struct {
    int on, sp;
    u32 off;
} g_stray;
static void stray_store(void) {
    if (g_stray.on) {
        if (g_stray.sp)
            g_scratch[g_stray.off] ^= 0x5A;
        else
            ps1ram[g_stray.off] ^= 0x5A;
    }
}

typedef struct {
    u32 n, f0, f1c, f1s, fo, cls[8], flag6, ovl_a, ovl_b, k1, k0, joints, shifts, w_hi;
} Cnt;
static Cnt cnt;

/* ---- the asm ---- */
static u32 g_gte_init[64];

/* The asm's order, instruction by instruction (the labels are the asm's); a0..a1, v0, v1 are the registers. `g_wrong` != 0 is a flawed copy for the controls. */
static void model(const Case *c) {
    u8 *r = ps1ram + AR_OFF;
    u32 v0, v1, a0, a1, v, ds;
    u8 b0;

    (void)c;
    /* 4A18 .. 4A34 */
    b0 = r[0];
    wr16(r + 0x54, 0);
    wr16(r + 0x58, 0);
    if (g_wrong != 10)
        wr32(r + 0x64, 0);
    r[0] = (u8)(g_wrong == 4 ? b0 : (b0 | 2)); /* in the delay slot of the jal */
    func_8002F9C4(r, NULL);
    /* 4A38 .. 4A88 */
    wr32(r + 0x158, 0x02000200u);
    wr32(r + 0x15C, 0x200u);
    if (g_wrong == 3)
        wr32(r + 0x348, 0xE);
    else
        wr16(r + 0x348, 0xE);
    v0 = r[2];
    a1 = 0;
    v = 0;
    if (g_wrong == 1) {
        ds = rd32(PH(rd32(ps1ram + TW_OFF) + (v0 << 2)));
        a1 = PH(ds)[0xF]; /* d[0xF] loaded before the +0x35C / +0x360 stores */
    }
    wr32(r + 0x34C, 0);
    wr32(r + 0x350, 0);
    v1 = rd32(ps1ram + TW_OFF);
    wr32(r + 0x35C, 0);
    wr32(r + 0x360, 0);
    v0 = rd32(PH(v1 + (v0 << 2)));
    if (g_wrong != 1)
        a1 = PH(v0)[0xF];
    if (g_wrong == 2)
        v = PH(v0)[8]; /* d[8] loaded before func_80036478 */
    if (g_wrong == 16)
        a1 = PH(v0)[8];
    func_80036478(r + 0x36C, (u8)a1, g_wrong == 15 ? (u32)-0x50 : (u32)-0x60);
    /* 4A8C .. 4AD4 */
    if (g_wrong == 5)
        wr16(r + 0x1A, 0);
    v1 = rd16(r + 0x1A);
    wr16(r + 0x37E, 4);
    v0 = r[2];
    wr16(r + 0x1A, 0);
    wr16(r + 0x37C, v1);
    v1 = rd32(ps1ram + TW_OFF);
    v0 = rd32(PH(v1 + (v0 << 2)));
    a0 = r[3];
    if (g_wrong != 2)
        v = PH(v0)[8];
    wr32(r + 0x78, PS1_A(ps1ram + VEC_OFF));
    if (g_wrong == 13)
        wr16(r + 0x10, 0);
    else
        wr32(r + 0x10, 0);
    wr16(r + 0x6E, v);
    wr16(r + 0xB0, v);
    if (g_wrong != 17)
        wr16(r + 0xB2, v);
    if (a0 == 0)
        goto L_AF4;
    if (a0 == 1)
        goto L_B30;
    goto L_B90;
L_AF4: {
        s32 y = func_80048E6C(r);

        wr16(r + 0x16, (u32)y);
        wr32(r + 0x20, (u32)y << 16);
        r[8] = 1;
        r[9] = (u8)(g_wrong == 12 ? 1 : 0);
        wr16(r + 0xA, 0);
        func_800322A8(r, 0, 0);
        goto L_BCC;
    }
L_B30:
    v1 = rd16(r + (g_wrong == 6 ? 0x1A : 0x37C));
    if (Sce_flag_test(v1) != 0)
        goto L_B90;
    {
        u32 b = r[0];

        r[8] = 1;
        r[9] = 4;
        r[0xA] = 0xFF;
        r[0xB] = (u8)(g_wrong == 14 ? 0xFF : 0);
        r[0] = (u8)(g_wrong == 8 ? b : (b & 0xFD)); /* in the delay slot of the jal */
        func_800322A8(r, 0, 0);
        v0 = rd16(r + 0x348);
        v0 |= 0x40;
        v0 &= (g_wrong == 7 ? 0xFFFDu : 0xFFF9u);
        wr16(r + 0x348, v0);
        goto L_BC8;
    }
L_B90: {
        s32 y = func_80048E6C(r);

        wr16(r + 0x16, (u32)y);
        wr32(r + 0x20, (u32)y << (g_wrong == 9 ? 15 : 16));
        r[8] = 1;
        r[9] = 1;
        wr16(r + 0xA, 0);
        func_800322A8(r, 0, 0);
        wr16(r + 0x66, 0); /* redundant in the asm too: the word +0x64 = 0 stored first already clears +0x66 (control 10 omits that first store instead) */
    }
L_BC8:
L_BCC:
    wr16(r + (g_wrong == 11 ? 0x15C : 0x15E), 0x4210);
}

/* ---- the literal expectation of a row ---- */
static void lit_expect(const Case *c, const Img *init, Img *want) {
    u8 *r = want->ar;
    u8 *sp = want->sp;
    u32 ecls = classify(c->cls1, c->f02), kk = c->ki, k2 = (c->kb >> 1) & 1, k4 = (c->kb >> 2) & 1, i, j;
    int v, a1, clear_branch, flagset = c->flagbit;
    u16 w;
    s32 d[3], y = 0, shift = c->shift;
    s16 f[3];
    u32 base;

    *want = *init;
    r[0] |= 2;
    wr16(r + 0x54, 0);
    wr16(r + 0x58, 0);
    wr32(r + 0x64, 0);
    if (ecls == 0x20 || ecls == 0x40) {
        memcpy(r + 0xF8, init->ar + SRC_OFF + 0x100u * c->s + 0x10, 0x60);
        wr32(r + 0x9C, AD(SV_OFF + 0x80u * c->ke, k2));
        wr32(r + 0xA0, AD(P8_OFF + 0x20u * c->ke + 4, k2));
        wr32(r + 0x88, AD(SRC_OFF + 0x100u * c->s, k2));
        wr32(r + 0x90, AD(T9_OFF + 0x10u * c->ke, k2));
        kk = c->ke;
        (void)k4;
    } else if (ecls == 0x10 || ecls == 0x60) {
        wr32(r + 0x88, c->rp4);
    } else if (ecls == 0x80 || ecls == 0xE0) {
        wr32(r + 0x14, c->rp4);
    }
    wr32(r + 0x158, 0x02000200u);
    wr32(r + 0x15C, 0x200u);
    wr16(r + 0x348, 0xE);
    wr32(r + 0x34C, 0);
    wr32(r + 0x350, 0);
    wr32(r + 0x35C, 0);
    wr32(r + 0x360, 0);
    a1 = c->xa1 >= 0 ? c->xa1 : c->a1;
    v = c->xv >= 0 ? c->xv : c->v;
    r[0x372] = (u8)a1;
    r[0x373] = 0;
    r[0x37B] = 0xFA;
    w = rd16(init->ar + 0x1A);
    wr16(r + 0x37E, 4);
    wr16(r + 0x1A, 0);
    wr16(r + 0x37C, w);
    wr32(r + 0x78, PS1_A(ps1ram + VEC_OFF));
    wr32(r + 0x10, 0);
    wr16(r + 0x6E, (u32)v);
    wr16(r + 0xB0, (u32)v);
    wr16(r + 0xB2, (u32)v);
    clear_branch = (c->f03 == 1 && !flagset);
    if (clear_branch) {
        r[8] = 1;
        r[9] = 4;
        r[0xA] = 0xFF;
        r[0xB] = 0;
        r[0] &= 0xFD;
    } else {
        y = 0x7FFF + (s16)(c->vec[2] >> 16);
        memcpy(sp + 0xC0, r + 0x14, 8);
        wr32(sp + 0x124, c->vec[0]);
        wr32(sp + 0x128, c->vec[1]);
        wr32(sp + 0x12C, c->vec[2]);
        wr16(r + 0x16, (u32)y);
        wr32(r + 0x20, (u32)y << 16);
        r[8] = 1;
        r[9] = (u8)(c->f03 == 0 ? 0 : 1);
        wr16(r + 0xA, 0);
    }
    /* func_800322A8(rec, 0, 0) */
    wr32(r + 0x94, AD(AN_OFF + 0x20u * kk, k4));
    wr32(r + 0x98, AD(AN_OFF + 0x20u * kk, k4));
    wr32(r + 0xA4, rd32(init->ar + AN_OFF + 0x20u * kk));
    r[0xAC] = 0;
    i = c->aidx[kk];
    memcpy(sp + 0x180, init->ar + FR_OFF + 0x80u * i, 0x80);
    for (j = 0; j < 99; j++) {
        if (j % 4 == 3)
            continue; /* the pad halfwords stay */
        wr16(sp + 0x120 + 2 * j, j < 3 ? (u32)(u16)(c->fld[i][j] * 8) : 0u);
    }
    f[0] = c->fld[i][0];
    f[1] = c->fld[i][1];
    f[2] = c->fld[i][2];
    if (c->flag6 & 0x40) {
        base = ecls == 0x40 ? 0x540u : 0x388u;
        for (j = 0; j < 3; j++)
            d[j] = ((0x200 * (s32)init->ar[base + j]) << shift) >> 5;
    } else {
        for (j = 0; j < 3; j++)
            d[j] = 0x200 << shift;
    }
    memset(r + 0x160, 0, 0x14);
    wr16(r + 0x160, (u32)d[0]);
    wr16(r + 0x168, (u32)d[1]);
    wr16(r + 0x170, (u32)d[2]);
    wr16(r + 0x172, (u32)((s32)(s16)d[2] >> 16));
    base = ecls == 0x40 ? 0x240u : 0x1E8u;
    memset(r + base, 0, 0x14);
    wr16(r + base, 0x1000);
    wr16(r + base + 8, 0x1000);
    wr16(r + base + 0x10, 0x1000);
    for (j = 0; j < 3; j++) {
        long long mac = ((long long)(s16)d[j] * (long long)(s16)(f[j] * 8)) >> 12;

        wr16(r + 0x180 + 2 * j, (u32)(mac + (s32)((s32)(s16)rd16(r + 0x14 + 2 * j) << shift)));
    }
    wr16(r + 0x15E, 0x4210);
    if (clear_branch) {
        wr16(r + 0x348, (u32)((0xE | 0x40) & 0xFFF9));
    } else {
        /* the default path: after func_800322A8 the halfword +0x66 = 0; the case 0 has none */
        if (c->f03 != 0)
            wr16(r + 0x66, 0);
    }
}

/* ---- running ---- */
typedef struct {
    int has;
} Lit;

static void restore_gte(void) {
    pc_gte_set_regs(g_gte_init);
}

/* 1 when ps1ram and the scratchpad outside the windows are as they were before the run; else reports the first byte and marks the state dirty */
static int outside_ok(const char *what, const char *which) {
    u32 off = 0;
    int where = outside_diff(base_ram, base_sp, &off);

    if (where == 0)
        return 1;
    fprintf(stderr, "st00 func_80104A08 (%s): %s changed %s byte 0x%X outside the expected windows\n", what, which, where == 1 ? "ps1ram" : "scratchpad", off);
    g_dirty = 1;
    return 0;
}

/* The initial state of a run: outside the windows it is `base_*` (checked after every run; a run that left a byte changed gets the whole state restored here),
 * inside them setup() writes every byte, so the complete state is the same one for the model and the C. */
static void start_state(const Case *c) {
    if (g_dirty) {
        restore_from(base_ram, base_sp);
        g_dirty = 0;
    }
    setup(c);
}

static int run_case(const Case *c, const char *what, int literal) {
    Img init, img_m, img_c, want;
    u32 gte_m[64], gte_c[64];
    int ok = 1;
    u32 k;

    start_state(c);
    snap(&init);
    restore_gte();
    model(c);
    stray_store();
    snap(&img_m);
    pc_gte_get_regs(gte_m);
    mask_img(&img_m);
    if (!outside_ok(what, "the model"))
        ok = 0;

    start_state(c);
    restore_gte();
    st00__func_80104A08((StgRec *)(ps1ram + AR_OFF));
    stray_store();
    snap(&img_c);
    pc_gte_get_regs(gte_c);
    mask_img(&img_c);
    if (!outside_ok(what, "the C"))
        ok = 0;
    if (memcmp(&img_m, &img_c, sizeof(Img)) != 0) {
        for (k = 0; k < sizeof(Img); k++)
            if (((u8 *)&img_m)[k] != ((u8 *)&img_c)[k]) {
                fprintf(stderr, "st00 func_80104A08 (%s): the image differs from the model at offset 0x%X: C 0x%02X, model 0x%02X\n", what, k, ((u8 *)&img_c)[k], ((u8 *)&img_m)[k]);
                break;
            }
        ok = 0;
    }
    for (k = 0; k < 64; k++)
        if (gte_m[k] != gte_c[k]) {
            fprintf(stderr, "st00 func_80104A08 (%s): GTE register %u differs from the model: C 0x%08X, model 0x%08X\n", what, k, gte_c[k], gte_m[k]);
            ok = 0;
            break;
        }
    if (literal) {
        lit_expect(c, &init, &want);
        mask_img(&want);
        if (fi_cmp(what, "the C", (const u8 *)&want, (const u8 *)&img_c, 0, sizeof(Img)))
            ok = 0;
        if (fi_cmp(what, "the model", (const u8 *)&want, (const u8 *)&img_m, 0, sizeof(Img)))
            ok = 0;
        RK(fi_control((const u8 *)&want, (const u8 *)&img_c, (const u8 *)&img_m, sizeof(Img)));
    }
    if (!ok)
        fx_fail++;
    if (g_wrong == 0 && !g_stray.on)
        FT_CHECK(ok);
    if (g_wrong == 0 && !g_stray.on) {
        u32 ecls = classify(c->cls1, c->f02);
        cnt.n++;
        if (c->f03 == 0) cnt.f0++;
        else if (c->f03 == 1) { if (c->flagbit) cnt.f1s++; else cnt.f1c++; }
        else cnt.fo++;
        cnt.cls[ecls == 0 ? 0 : ecls == 0x10 ? (c->cls1 >= 0x60 && c->cls1 < 0x80 ? 7 : 1) : ecls == 0x20 ? 2 : ecls == 0x40 ? 3 : ecls == 0x60 ? 4 : ecls == 0x80 ? 5 : ecls == 0xE0 ? 6 : 0]++;
        if (c->flag6 & 0x40) cnt.flag6++;
        if (c->ovl >= 0x34D && c->ovl <= 0x354) cnt.ovl_a++;
        if (c->ovl >= 0x36A && c->ovl <= 0x373) cnt.ovl_b++;
        if (c->kb & 1) cnt.k1++; else cnt.k0++;
        if (c->pre[0xF9] != 0 || (ecls == 0x20 || ecls == 0x40)) cnt.joints++;
        if (c->shift != 0) cnt.shifts++;
        if (c->w >= 0x400) cnt.w_hi++;
    }
    return ok;
}

/* ---- the literal rows ---- */
typedef struct {
    const char *what;
    u8 cls1, f02, f03;
    int flagbit;
    u32 ovl;
    u8 ki, ke, s, kb, shift, flag6;
    u16 w;
} Row;

static const Row rows[] = {
    {"f03 0, class 0 (type 0x05), no lookup effect", 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x0123},
    {"f03 1 flag clear, class 0x10 (type 0x10): +0x88 = p4", 0x10, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0x0041},
    {"f03 1 flag set, class 0x20 (type 0x25): the copy and the pointers, variant 1", 0x25, 2, 1, 1, 0, 0, 1, 2, 0, 0, 0, 0x03F2},
    {"f03 2, class 0x40 (type 0x45) with +6 & 0x40: joint at +0x240, scaled by +0x540", 0x45, 3, 2, 0, 0, 1, 0, 1, 0, 0, 0x40, 0x0007},
    {"f03 0xFF, class 0x60 (type 0x65) with +2 >= 0x80 -> 0x10, KSEG1 pointers", 0x65, 0x85, 0xFF, 0, 0, 0, 0, 0, 7, 2, 0, 0x01F8},
    {"f03 0, class 0x80 (type 0x85): +0x14 = p4", 0x85, 4, 0, 0, 0, 1, 1, 3, 5, 0, 0, 0x0100},
    {"f03 1 flag clear, class 0x80 from the type 0xA5: +0x14 = p4, no func_80048E6C", 0xA5, 5, 1, 0, 0, 0, 1, 1, 0, 3, 0, 0x0155},
    {"f03 3, class 0xE0 (type 0xE5), shift 1, +6 & 0x40", 0xE5, 6, 3, 1, 0, 1, 0, 2, 2, 1, 0x40, 0x0233},
    {"f03 0, class 0x60 (type 0x65), +2 = 7", 0x65, 7, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0x03FF},
    {"f03 1 flag set, type 0xC5 (class 0xC0, found, no effect)", 0xC5, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0, 0x0008},
    {"f03 0, shift 3, class 0x20 (type 0x3F)", 0x3F, 0, 0, 0, 0, 0, 0, 3, 0, 3, 0, 0x0000},
    {"descriptor at rec + 0x354: d[0xF] = +0x363 and d[8] = +0x35C are zeroed by the function's own stores", 0x05, 2, 0, 0, 0x354, 0, 0, 0, 0, 0, 0, 0x0010},
    {"descriptor at rec + 0x34D: d[0xF] = +0x35C zeroed before its load, d[8] = +0x355 untouched", 0x05, 3, 1, 0, 0x34D, 0, 0, 0, 0, 0, 0, 0x0020},
    {"descriptor at rec + 0x36A: d[8] = +0x372, which func_80036478 set to d[0xF]", 0x05, 4, 0, 0, 0x36A, 0, 0, 0, 0, 0, 0, 0x0030},
    {"descriptor at rec + 0x36B: d[8] = +0x373, which func_80036478 zeroed", 0x05, 5, 2, 0, 0x36B, 0, 0, 0, 0, 0, 0, 0x0040},
    {"descriptor at rec + 0x373: d[8] = +0x37B = 0xFA", 0x05, 6, 0, 0, 0x373, 0, 0, 0, 0, 0, 0, 0x0050},
};

/* a nonzero initial record byte at `off` (the fixture's fill could be 0 there, which would hide a load made too early) */
static u8 nz(Case *c, u32 off) {
    if (c->pre[off] == 0)
        c->pre[off] = 0x77;
    return c->pre[off];
}

static void make_row(const Row *w, Case *c, u32 idx) {
    u32 k, i;

    memset(c, 0, sizeof(*c));
    for (k = 0; k < REC_LEN; k++)
        c->pre[k] = sentinel(0x6000 + k + idx);
    c->pre[0xF9] = 0;
    c->cls1 = w->cls1;
    c->f02 = w->f02;
    c->f03 = w->f03;
    c->flag6 = w->flag6;
    c->w = w->w;
    c->yaw = 0;
    c->shift = w->shift;
    c->ki = w->ki;
    c->ke = w->ke;
    c->s = w->s;
    c->kb = w->kb;
    c->aidx[0] = 1;
    c->aidx[1] = 2;
    c->atail[0][0] = 0x31;
    c->atail[0][1] = 0x32;
    c->atail[0][2] = 0x33;
    c->atail[1][0] = 0x41;
    c->atail[1][1] = 0x42;
    c->atail[1][2] = 0x43;
    for (i = 0; i < 4; i++) {
        for (k = 0; k < 0x80; k++) {
            c->src[i][k] = sentinel(0x2000 + 0x100 * i + k);
            c->frame[i][k] = sentinel(0x3000 + 0x100 * i + k);
        }
        c->src[i][0x11] = 0; /* the joint count */
    }
    for (i = 0; i < 2; i++)
        for (k = 0; k < 0x80; k++)
            c->sv[i][k] = sentinel(0x4000 + 0x100 * i + k);
    c->fld[0][0] = 0x123;  c->fld[0][1] = -0x234; c->fld[0][2] = 0x7FF;
    c->fld[1][0] = -0x800; c->fld[1][1] = 1;      c->fld[1][2] = -1;
    c->fld[2][0] = 0x400;  c->fld[2][1] = -0x400; c->fld[2][2] = 0x3FF;
    c->fld[3][0] = -0x123; c->fld[3][1] = 0x456;  c->fld[3][2] = -0x789;
    c->pack = 1;
    c->v = (u8)(0x40 + idx);
    c->a1 = (u8)(0x90 + idx);
    c->xa1 = -1;
    c->xv = -1;
    c->ovl = w->ovl;
    c->flagbit = w->flagbit;
    c->vec[0] = 0x1234ABCDu + idx;
    c->vec[1] = 0x00001111u * (idx + 1);
    c->vec[2] = (idx & 1) ? 0xFFF1789Au : 0x0003F00Fu; /* the high half is the scratchpad halfword 0x12E: -15 or 3 */
    c->rp4 = 0xC0DE0000u + idx;
    c->rp8 = 0xC0DF0000u + idx;
    c->rpC = 0xC0E00000u + idx;
    /* the descriptor on the record: the bytes d[0xF] and d[8] have at their loads, derived by hand from the order of the stores */
    switch (c->ovl) {
    case 0x354: /* d[0xF] = +0x363 and d[8] = +0x35C: both inside the words zeroed at +0x35C / +0x360 */
        nz(c, 0x363); nz(c, 0x35C);
        c->xa1 = 0; c->xv = 0;
        break;
    case 0x34D: /* d[0xF] = +0x35C (zeroed before the load), d[8] = +0x355 (not stored to) */
        nz(c, 0x35C);
        c->xa1 = 0; c->xv = nz(c, 0x355);
        break;
    case 0x36A: /* d[0xF] = +0x379 (not stored to), d[8] = +0x372, which func_80036478 sets to d[0xF] */
        c->xa1 = nz(c, 0x379); c->xv = c->xa1;
        nz(c, 0x372);
        break;
    case 0x36B: /* d[0xF] = +0x37A, d[8] = +0x373, which func_80036478 zeroes */
        c->xa1 = nz(c, 0x37A); c->xv = 0;
        nz(c, 0x373);
        break;
    case 0x373: /* d[0xF] = +0x382, d[8] = +0x37B = 0xFA */
        c->xa1 = nz(c, 0x382); c->xv = 0xFA;
        nz(c, 0x37B);
        break;
    default:
        break;
    }
}

static void run_rows(void) {
    unsigned i;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        static Case c;

        make_row(&rows[i], &c, i);
        run_case(&c, rows[i].what, 1);
    }
}

#define NWRONG 17

/* stderr to /dev/null (or kept with FT_VERBOSE) while a control runs a case that is meant to fail */
static int q_saved = -1, q_nul = -1;
static void quiet_on(void) {
    fflush(stderr);
    q_saved = dup(2);
    q_nul = open(getenv("FT_VERBOSE") != NULL ? "/dev/stderr" : "/dev/null", O_WRONLY);
    if (q_saved >= 0 && q_nul >= 0)
        dup2(q_nul, 2);
}
static void quiet_pause(void) {
    if (q_saved >= 0 && q_nul >= 0) {
        fflush(stderr);
        dup2(q_saved, 2);
    }
}
static void quiet_resume(void) {
    if (q_saved >= 0 && q_nul >= 0)
        dup2(q_nul, 2);
}
static void quiet_off(void) {
    quiet_pause();
    if (q_saved >= 0)
        close(q_saved);
    if (q_nul >= 0)
        close(q_nul);
    q_saved = q_nul = -1;
}

static void model_controls(void) {
    int w;

    quiet_on();
    for (w = 1; w <= NWRONG; w++) {
        unsigned before = fx_fail;

        g_wrong = w;
        run_rows();
        g_wrong = 0;
        quiet_pause();
        if (fx_fail == before)
            fprintf(stderr, "st00 func_80104A08: the wrong model %d is not rejected by any row\n", w);
        FT_CHECK(fx_fail > before);
        fx_fail = before;
        quiet_resume();
    }
    quiet_off();
}

/* The outside-the-windows collateral-store control: a stray byte in ps1ram or the scratchpad, the same one after the model and after the C (so they still equal each
 * other), at the places listed (far from the record, the first and last byte of ps1ram, the byte before and after each window, the scratchpad past the 0x200 bytes
 * the function and its callees use) must each be rejected, and the state must be restored by the next run (a following unfaulted row passes). */
static void outside_controls(void) {
    static const struct {
        int sp;
        u32 off;
    } at[] = {
        {0, 0x180000u},          {0, 0u},                       {0, PS1_RAM_SIZE - 1}, {0, TW_OFF - 1}, {0, TW_OFF + 4},
        {0, FLG_OFF - 1},        {0, FLG_OFF + FLG_LEN},        {0, VEC_OFF - 1},      {0, VEC_OFF + VEC_LEN}, {0, ENT_OFF - 1},
        {0, ENT_OFF + ENT_LEN},  {0, AR_OFF - 1},               {0, AR_OFF + AR_LEN},  {1, SP_LEN},     {1, PS1_SCRATCH_SIZE - 1},
    };
    static Case c;
    unsigned i;

    make_row(&rows[2], &c, 2);
    quiet_on();
    for (i = 0; i < sizeof(at) / sizeof(at[0]); i++) {
        unsigned before = fx_fail;

        g_stray.on = 1;
        g_stray.sp = at[i].sp;
        g_stray.off = at[i].off;
        run_case(&c, "outside stray store", 1);
        g_stray.on = 0;
        quiet_pause();
        if (fx_fail == before)
            fprintf(stderr, "st00 func_80104A08: a stray store at %s 0x%X is not rejected\n", at[i].sp ? "scratchpad" : "ps1ram", at[i].off);
        FT_CHECK(fx_fail > before);
        fx_fail = before;
        quiet_resume();
    }
    quiet_off();
    run_case(&c, "after the outside controls", 1);
    FT_CHECK(fx_fail == 0 && !g_dirty);
}

/* ---- the seeded cases ---- */
static void sanit_joints(u8 *base) { /* the 4-byte joint records from +4 (record i: byte 1 the parent, byte 2 the angle index), the count at byte 1 */
    static const u8 pars[] = {0xFF, 0, 1};
    u32 i;

    base[1] = (u8)(rng() % 4);
    for (i = 1; i < 4; i++) {
        base[4 * i + 1] = pars[rng() % 3];
        base[4 * i + 2] = (u8)(rng() % 4);
    }
}

static void gen_case(Case *c) {
    static const u32 ovls[] = {0x34D, 0x34E, 0x34F, 0x350, 0x351, 0x352, 0x353, 0x354, 0x36A, 0x36B, 0x373};
    u32 k, i;

    memset(c, 0, sizeof(*c));
    for (k = 0; k < REC_LEN; k++)
        c->pre[k] = (u8)rng();
    sanit_joints(c->pre + 0xF8);
    c->cls1 = (rng() % 8 == 0) ? (u8)(rng() % 0x20) : (u8)(0x20 + rng() % 0xE0);
    c->f02 = (rng() % 10 < 7) ? (u8)(rng() % 8) : (u8)(0x80 + rng() % 8);
    c->f03 = (rng() % 5 < 2) ? 0 : (rng() % 2) ? 1 : (u8)rng();
    c->flag6 = (u8)rng();
    c->w = (rng() & 1) ? (u16)(rng() % 0x400) : (u16)rng();
    c->yaw = (rng() % 3 == 0) ? 0 : (u16)rng();
    c->shift = (rng() % 3 == 0) ? 0 : (u8)(rng() % 4);
    c->ki = (u8)(rng() & 1);
    c->ke = (u8)(rng() & 1);
    c->s = (u8)(rng() & 3);
    c->kb = (u8)(rng() & 7);
    c->aidx[0] = (u8)(rng() % 4);
    c->aidx[1] = (u8)(rng() % 4);
    for (i = 0; i < 2; i++)
        for (k = 0; k < 4; k++)
            c->atail[i][k] = (u8)rng();
    for (i = 0; i < 4; i++) {
        for (k = 0; k < 0x80; k++) {
            c->src[i][k] = (u8)rng();
            c->frame[i][k] = (u8)rng();
        }
        sanit_joints(c->src[i] + 0x10);
    }
    for (i = 0; i < 2; i++)
        for (k = 0; k < 0x80; k++)
            c->sv[i][k] = (u8)rng();
    c->v = (u8)rng();
    c->a1 = (u8)rng();
    c->xa1 = -1;
    c->xv = -1;
    c->ovl = (rng() % 8 == 0) ? ovls[rng() % (sizeof(ovls) / sizeof(ovls[0]))] : 0;
    c->flagbit = (int)(rng() & 1);
    for (k = 0; k < 3; k++)
        c->vec[k] = (rng() % 4 == 0) ? 0u : rng();
    c->rp4 = rng();
    c->rp8 = rng();
    c->rpC = rng();
}

void functest_st00_func_80104A08(void) {
    static Case c;
    s16 old_table[1025];
    u32 old_gte[64], raw[64];
    u32 i;
    unsigned fails0;

    memcpy(old_table, D_80092348, sizeof(old_table));
    pc_gte_get_regs(old_gte);
    memcpy(orig_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(orig_sp, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 1025; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    FT_CHECK(D_80092348[1023] == 4096 && D_80092348[0] == 0 && D_80092348[1024] == 4096);
    memcpy(base_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(base_sp, g_scratch, PS1_SCRATCH_SIZE);
    g_dirty = 0;
    for (i = 0; i < 64; i++)
        raw[i] = rng();
    pc_gte_set_regs(raw);
    pc_gte_get_regs(g_gte_init);
    fx_fail = 0;
    run_rows();
    FT_CHECK(fx_fail == 0);
    model_controls();
    outside_controls();
    memset(&cnt, 0, sizeof(cnt));
    fails0 = fx_fail;
    for (i = 0; i < 30000; i++) {
        char what[32];

        gen_case(&c);
        snprintf(what, sizeof(what), "seeded %u", i);
        run_case(&c, what, 0);
    }
    FT_CHECK(fx_fail == fails0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "st00 func_80104A08: n %u f0 %u f1clear %u f1set %u fother %u cls %u %u %u %u %u %u %u %u flag6 %u ovlA %u ovlB %u k0 %u k1 %u joints %u shift %u w_hi %u\n", cnt.n,
                cnt.f0, cnt.f1c, cnt.f1s, cnt.fo, cnt.cls[0], cnt.cls[1], cnt.cls[2], cnt.cls[3], cnt.cls[4], cnt.cls[5], cnt.cls[6], cnt.cls[7], cnt.flag6, cnt.ovl_a, cnt.ovl_b, cnt.k0,
                cnt.k1, cnt.joints, cnt.shifts, cnt.w_hi);
    FT_CHECK(cnt.f0 > 150 && cnt.f1c > 150 && cnt.f1s > 150 && cnt.fo > 150);
    for (i = 0; i < 8; i++)
        FT_CHECK(cnt.cls[i] > 150);
    FT_CHECK(cnt.flag6 > 150 && cnt.ovl_a > 150 && cnt.ovl_b > 150 && cnt.k0 > 150 && cnt.k1 > 150 && cnt.joints > 150 && cnt.shifts > 150 && cnt.w_hi > 150);
    /* the restoration: the test did change the windows (the check below is not vacuous: the whole flag window and the arena differ from the starting state), and the
     * complete starting state, ps1ram and the scratchpad, is back after it */
    FT_CHECK(memcmp(ps1ram + FLG_OFF, orig_ram + FLG_OFF, FLG_LEN) != 0 && memcmp(ps1ram + AR_OFF, orig_ram + AR_OFF, AR_LEN) != 0);
    restore_from(orig_ram, orig_sp);
    FT_CHECK(memcmp(ps1ram, orig_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, orig_sp, PS1_SCRATCH_SIZE) == 0);
    FT_CHECK(memcmp(D_80092348, old_table, sizeof(old_table)) == 0);
    pc_gte_set_regs(old_gte);
}
