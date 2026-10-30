/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, constants and fixture addresses read from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80122A24(rec)` of the st1a overlay (src/ovl/st1a/text_8011C870.c; the C symbol of the PC build is st1a__func_80122A24), the state machine of a
 * three/five-way shot. When f09 (+0x09) is 0: state (+0x0A) = 0x10, f09 = 1 and, if the halfword y at +0x16 is >= -0x1E, the sound command 0x1F6 is queued at the position (+0x14) by the
 * real `func_8001A050`, base = the real ratan2(D_800B51C4 - x, D_800B51C8 - z) (halfwords), n = 5 when the signed byte D_800C1B6B is >= 2, else 3, and for each of n rounds the real
 * `func_80031518` hands out a pool slot (0 = pool full: nothing written) that gets f00 = 1, f02 = 0x32, f03 = 3, dir = (rsin(base + ang[i]), 0, rcos(base + ang[i])) at +0x44 with ang =
 * D_80133160 (halfwords) and the 8 bytes of the position at +0x14. Otherwise state is decremented and, when it reaches 0, the real `func_800318D8` frees the record. Always at the end
 * word +0xB4 = state << 3 | state << 11 | 0x02000000 | state << 19. The record is a free-standing fixture or a pool slot (its in-use bit set); the pool bits, the pool contents, the sound
 * queue tail (also its full end) and the sine table (a synthetic one) are varied; the whole of ps1ram and the scratchpad are compared. Model-only controls (each must differ from the asm
 * model on at least three cases): state 0x11, decrement 2, f09 not set, threshold -0x1D, sound id 0x1F7, n guard 3, ratan2 arguments swapped, sin and cos swapped, ang ignored, f02 0x33,
 * f03 2, f00 2, dir.vy untouched, six bytes of position, free at state 1, the tail with shifts 4 / 12 / 20, its constant 0x01000000, the sound call skipped, one round more, the tail
 * taken from the state before the update. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "stgpos.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgte.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_80122A24(StgRec *rec);
s32 func_8001A050(s32 id, StgPos *at);
u8 *func_80031518(void);
void func_800318D8(u8 *rec);

#define REC 0x001F0000u      /* a free-standing record */
#define POOL 0x0009CF88u     /* D_8009CF88: 32 slots of 0x10C bytes */
#define POOL_LEN (32u * 0x10Cu)
#define INUSE 0x000987CCu    /* D_800987CC */
#define PENDING 0x00098808u  /* D_80098808 */
#define TAIL 0x00098938u     /* D_80098938: the sound queue's write end (a PS1 address) */
#define QUEUE 0x000BE4F8u    /* D_800BE4F8: the 0x14-byte command records; the full end is D_800BE6D8 */
#define QUEUE_LEN 0x1E0u
#define PX 0x000B51C4u       /* D_800B51C4 (x) and D_800B51C8 (z), halfwords */
#define PZ 0x000B51C8u
#define MODE 0x000C1B6Bu     /* D_800C1B6B */
#define ANG 0x00133160u      /* D_80133160: five halfwords */
#define SINTAB 0x00092348u   /* D_80092348: the quarter-wave table that the PC's rsin / rcos read from ps1ram (empty in the test image) */
#define NFLAW 22
#define NCASE 400

static s16 g16(const u8 *p, u32 off) {
    s16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static void p16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static void p32(u8 *p, u32 off, u32 v) { memcpy(p + off, &v, 4); }

/* the asm written out around the real callees; flaw 0 = the asm */
static void model(u8 *ram, u32 rec, int flaw) {
    u8 *r = ram + rec;
    u32 a, old = r[0x0A]; /* PS1-layout */

    if (r[9] == 0) { /* PS1-layout */
        r[0x0A] = flaw == 1 ? 0x11 : 0x10; /* PS1-layout */
        if (flaw != 3) {
            r[9] = (u8)(r[9] + 1); /* PS1-layout */
        }
        if (g16(r, 0x16) >= (flaw == 4 ? -0x1D : -0x1E)) {
            s32 dx = (s32)g16(ram, PX) - g16(r, 0x14), dz = (s32)g16(ram, PZ) - g16(r, 0x18);
            s32 base, n, i;

            if (flaw != 20) {
                func_8001A050(flaw == 5 ? 0x1F7 : 0x1F6, (StgPos *)(r + 0x14)); /* PS1-layout */
            }
            base = flaw == 7 ? ratan2(dz, dx) : ratan2(dx, dz);
            n = (s8)ram[MODE] >= (flaw == 6 ? 3 : 2) ? 5 : 3;
            if (flaw == 21) {
                n++;
            }
            for (i = 0; i < n; i++) {
                u8 *o = func_80031518();

                if (o != NULL) {
                    s32 ang = flaw == 9 ? 0 : g16(ram, ANG + 2u * (u32)i);
                    s32 sn = rsin(base + ang), cs = rcos(base + ang);

                    o[0] = flaw == 14 ? 2 : 1; /* PS1-layout */
                    o[2] = flaw == 10 ? 0x33 : 0x32; /* PS1-layout */
                    o[3] = flaw == 11 ? 2 : 3; /* PS1-layout */
                    p16(o, 0x44, flaw == 8 ? (u32)cs : (u32)sn);
                    if (flaw != 12) {
                        p16(o, 0x46, 0);
                    }
                    p16(o, 0x48, flaw == 8 ? (u32)sn : (u32)cs);
                    memcpy(o + 0x14 /* PS1-layout */, r + 0x14 /* PS1-layout */, flaw == 13 ? 6 : 8);
                }
            }
        }
    } else {
        r[0x0A] = (u8)(r[0x0A] - (flaw == 2 ? 2 : 1)); /* PS1-layout */
        if (r[0x0A] == (flaw == 15 ? 1 : 0)) { /* PS1-layout */
            func_800318D8(r);
        }
    }
    a = flaw == 22 ? old : r[0x0A]; /* PS1-layout */
    p32(r, 0xB4, (a << (flaw == 16 ? 4 : 3)) | (a << (flaw == 17 ? 12 : 11)) | (flaw == 19 ? 0x01000000u : 0x02000000u) | (a << (flaw == 18 ? 20 : 19)));
}

void functest_st1a_func_80122A24(void) {
    static const s16 ys[] = {-0x1F, -0x1E, -0x1D, 0, 0x7FFF, -0x8000, 5, -100};
    static const u8 sts[] = {0, 1, 2, 3, 0x10, 0xFF, 0x80, 7};
    static const u8 modes[] = {0, 1, 2, 3, 0x7F, 0x80, 0xFF, 2, 1};
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x122A24u;
    int diff[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && base != NULL && exp != NULL);
    if (saved == NULL || base == NULL || exp == NULL) {
        free(saved);
        free(base);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < 1025; k++) { /* a synthetic monotonic table: rsin(0x400) = 4096 */
        p16(saved, SINTAB + 2u * (u32)k, (u32)(4 * k));
    }

    for (c = 0; c < NCASE; c++) {
        u32 rec, inuse, tailk;

        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < (int)POOL_LEN; k += 4) { /* noise over the pool, */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, POOL + (u32)k, s);
        }
        for (k = 0; k < (int)QUEUE_LEN; k += 4) { /* the queue, */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, QUEUE + (u32)k, s);
        }
        for (k = 0; k < 0x100; k += 4) { /* a free-standing record, */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, REC + (u32)k, s);
        }
        for (k = 0; k < 16; k += 4) { /* the angle table and the target */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, ANG + (u32)k, s);
        }
        s = s * 1664525u + 1013904223u;
        p32(ps1ram, PX, s);
        s = s * 1664525u + 1013904223u;
        p32(ps1ram, PZ, s >> 3); /* z beside the halfword x: only the halfword is read */
        s = s * 1664525u + 1013904223u;
        p32(ps1ram, PENDING, s);

        s = s * 1664525u + 1013904223u;
        inuse = c % 5 == 0 ? 0xFFFFFFFFu : c % 5 == 1 ? 0u : s;
        if (c % 2 == 0) {
            rec = REC;
        } else {
            u32 j = (u32)(c / 2) % 32u;

            rec = POOL + 0x10Cu * j;
            inuse |= (1u << 31) >> j; /* the running record is in use */
        }
        p32(ps1ram, INUSE, inuse);
        tailk = (u32)(c * 7) % 25u; /* record 24 = the full end */
        p32(ps1ram, TAIL, PS1_A(ps1ram + QUEUE) + 0x14u * tailk);
        ps1ram[MODE] = modes[(c / 3) % 9];
        p16(ps1ram, rec + 0x16, (u32)(c % 3 == 0 ? (s32)ys[(c / 3) % 8] : (s32)(s16)(s >> 16)));
        ps1ram[rec + 9] = (c / 5) % 4 == 3 ? (u8)(s >> 9) | 1u : 0u;
        ps1ram[rec + 0x0A] = sts[(c / 4) % 8];
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        st1a__func_80122A24((StgRec *)(ps1ram + rec));
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        model(ps1ram, rec, 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            model(ps1ram, rec, f);
            if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                diff[f]++;
            }
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(base);
    free(exp);
}
