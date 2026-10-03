#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"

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

void func_80037534(u8 *arg0) {
    PlayerSlot *slot;
    s32 i;

    slot = (PlayerSlot *)(arg0 + 0x4F4); /* PS1-layout */
    for (i = 0; i < 0x10; i++, slot++) {
        slot->f0 = 0;
        slot->idx = 0;
        slot->f2 = 0;
        slot->f3 = 0;
        slot->f4 = 0;
        slot->val = PS1_P(s16, D_80089EAC[i])[slot->idx * 4 + 1];
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037594);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800375D4);

s16 func_80037604(u8 *arg0, s32 arg1) {
    return PS1_P(s16, D_80089EAC[arg1])[*((s8 *)arg0 + (arg1 << 3) + 0x4F5) * 4 + 1];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037634);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037664);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037694);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037738);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003777C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037818);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003786C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037890);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037BB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037C14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037C50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037CD8);

extern u16 D_80097D24; /* number of pending entries in D_8009A376 */
extern u16 D_8009A376[]; /* the entry stack; [] for the NON_MATCHING link (outside the gp window) */
void func_80037CD8(u16 arg0);

void func_80037F60(void) {
    while (D_80097D24 != 0) {
        func_80037CD8(D_8009A376[D_80097D24]);
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037FB4);

extern s32 D_800A39A0[]; /* extent unknown; incomplete array preserves absolute addressing */
void func_80037FB4(s32 *vec, s32 arg1, s32 arg2, s32 arg3);

/* Copies the 16-byte vector to D_800A39A0 and passes all four arguments on to func_80037FB4. */
void func_80038324(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39A0, arg0, 16);
    func_80037FB4(arg0, arg1, arg2, arg3);
}

s32 SquareRoot0(s32 x);
s32 ratan2(s32 y, s32 x);

/* Aims the scene camera: copies the 16-byte vector arg0 to D_800A39A0, then hands func_80037FB4 the horizontal distance to the target arg1
 * (the integer square root, refined once by a division), the yaw towards it (plus half a turn) and the negated pitch; the vectors are
 * (x, y, z, pad) word groups. */
void func_80038370(s32 *arg0, s32 *arg1) {
    s32 dx, dz, sq, dist, yaw;
    u8 unused[0x60]; /* the original reserves 0x60 bytes of frame here */

    memcpy(D_800A39A0, arg0, 16);
    dx = arg0[0] - arg1[0];
    dz = arg0[2] - arg1[2];
    sq = dx * dx + dz * dz;
    dist = SquareRoot0(sq);
    if (dist != 0) {
        dist = (sq / dist + dist) >> 1;
    }
    yaw = ratan2(arg1[0] - arg0[0], arg1[2] - arg0[2]) + 0x800;
    func_80037FB4(arg0, dist, yaw, -ratan2(arg1[1] - arg0[1], dist));
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800384A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800384F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038648);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038894);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800392CC);

void func_8003949C(void) {
}

void func_800394A4(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800394AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800395E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039630);

extern s32 D_800A396C[], D_800A3964[], D_800A3968[]; /* single words of the camera block; [] for the NON_MATCHING link (outside the gp window) */
extern s32 D_80097D2C;
extern s8 D_800A3962[], D_800B55FD[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_800397E8(void) {
    D_800A396C[0] = 0x30;
    D_80097D2C = 0x200;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800B55FD[0] = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800397E8);
#endif

extern s8 D_800A3959[];
extern s32 D_800A39A0[], D_800A39A4[], D_800A39A8[], D_800A39B4[], D_800A39C0[], D_800A39C4[], D_800A39C8[], D_800A39E0[], D_800A39E4[], D_800A39E8[];
extern s16 D_800B51C4[], D_800B51C6[], D_800B51C8[], D_800B5206[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_80039820(void) {
    D_800A396C[0] = 0x30;
    D_80097D2C = 0x200;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800A3959[0] = 0;
    D_800B55FD[0] = 0;
    D_800A39B4[0] = 0x96;
    D_800A39E0[0] = D_800B51C4[0];
    D_800A39C0[0] = D_800B51C4[0];
    D_800A39A0[0] = D_800B51C4[0];
    D_800A39E4[0] = D_800B51C6[0];
    D_800A39C4[0] = D_800B51C6[0];
    D_800A39A4[0] = D_800B51C6[0];
    D_800A39E8[0] = D_800B51C8[0];
    D_800A39C8[0] = D_800B51C8[0];
    D_800A39A8[0] = D_800B51C8[0];
    D_800A3968[0] = D_800B5206[0] + 0x800;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039820);
#endif

extern s8 D_800A395F[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_800398E0(s32 arg0) {
    if (arg0 > 0) {
        D_800A395F[0] = arg0;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800398F8);

extern s32 D_80097D6C;
extern u32 D_80097D70;
extern s32 D_8009869C[]; /* the ring of 8 words (head D_80097D6C, count D_80097D70); unsized because a 32-byte object would be addressed from gp */

s32 func_800399EC(s32 arg0) {
    u32 n = D_80097D70;

    if (n >= 8) {
        return 0;
    }
    D_80097D70 = n + 1;
    D_8009869C[(D_80097D6C + n) & 7] = arg0;
    return 1;
}

/* Empties the ring and queues arg0 (the callers pass the address of a record). */
void func_80039A38(s32 arg0) {
    D_80097D6C = 0;
    D_80097D70 = 0;
    func_800399EC(arg0);
}

extern u8 D_800A395D[];       /* a mode byte (outside the gp window: []) */
extern u32 D_800A3958[], D_8009A478[]; /* two 0xE4-byte blocks, copied between by commands 3 and 4 */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. A jump table (cases 0..6) at 4 mod 8 of this file's .rodata, so it cannot match yet (docs/rodata.md). */
/* Takes the oldest queued record off the ring (func_800399EC fills it; the record's first word is a command) and runs it: 1 clears the mode
 * byte D_800A395D; 2 sets it to 4; 3 copies D_800A3958 to D_8009A478 and sets the mode 6; 4 copies D_8009A478 back to D_800A3958 and sets
 * the mode 4; any other command does nothing. */
void func_80039A60(void) {
    u32 *src, *dst;
    s32 i;

    if (D_80097D70 == 0) {
        return;
    }
    D_80097D70--;
    switch (*(u32 *)PS1_P(u8, D_8009869C[D_80097D6C])) {
    case 1:
        D_800A395D[0] = 0;
        break;
    case 3:
        src = D_800A3958;
        dst = D_8009A478;
        for (i = 0; i < 0x39; i++) {
            dst[i] = src[i];
        }
        D_800A395D[0] = 6;
        break;
    case 4:
        src = D_8009A478;
        dst = D_800A3958;
        for (i = 0; i < 0x39; i++) {
            dst[i] = src[i];
        }
        D_800A395D[0] = 4;
        break;
    case 2:
        D_800A395D[0] = 4;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039A60);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039B80);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039BA4);

extern s32 D_800A39A0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3964[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3968[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A396C[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039BBC(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39A0, arg0, 16);
    D_800A3964[0] = arg1;
    D_800A3968[0] = arg2;
    D_800A396C[0] = arg3;
}

extern s32 D_800A39D0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3988[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A398C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3990[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039C08(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39D0, arg0, 16);
    D_800A3988[0] = arg1;
    D_800A398C[0] = arg2;
    D_800A3990[0] = arg3;
}

extern s32 D_800A39C0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A397C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3980[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3984[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039C54(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39C0, arg0, 16);
    D_800A397C[0] = arg1;
    D_800A3980[0] = arg2;
    D_800A3984[0] = arg3;
}

extern s32 D_800A39B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3970[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3974[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3978[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039CA0(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39B0, arg0, 16);
    D_800A3970[0] = arg1;
    D_800A3974[0] = arg2;
    D_800A3978[0] = arg3;
}

extern s32 D_800A39E0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3994[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3998[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A399C[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039CEC(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39E0, arg0, 16);
    D_800A3994[0] = arg1;
    D_800A3998[0] = arg2;
    D_800A399C[0] = arg3;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039D38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039DE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039E18);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039E50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039FAC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039FFC);

extern s8 D_800A3962[]; /* extent unknown; incomplete array preserves absolute addressing */

u32 func_8003A13C(void) {
    return (u32) ~D_800A3962[0] >> 31;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A154);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A218);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A264);

extern u8 D_8015C006[], D_8015C008[]; /* 0x800 records of 12 bytes: +2 a halfword (set below), +4 a stored address; outside the gp window: [] */
extern u8 D_8013A004[];               /* 0x200 entries of 8 bytes: +4 a word naming an object (0 ends the search) */
void func_8003A538(void);
void func_8003A480(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matching stopped at 19 differing lines (196 vs 204 bytes); the objects are outside the -G32 gp window, so the [] ruling applies anyway. */
/* For each of the 0x800 records that holds an object address, looks that address (low 24 bits) up in the 0x200-entry table at D_8013A004;
 * on a hit the record's halfword at +2 is set to the halfword at +2 of the structure the object's pointer at +0x18 names. Then runs
 * func_8003A480 and func_8003A538. */
void func_8003A3B4(void) {
    s32 i, o, p;

    o = 0;
    for (i = 0; i < 0x800; i++, o += 0xC) { /* PS1-layout */
        u32 obj = *(u32 *)(D_8015C008 + o);

        if (obj == 0) {
            continue;
        }
        for (p = 0; p < 0x1000; p += 8) {
            u32 key = *(u32 *)(D_8013A004 + p);

            if (key == 0) {
                break;
            }
            obj = *(u32 *)(D_8015C008 + o);
            if ((key & PSX_TAG_ADDR_MASK) == (obj & PSX_TAG_ADDR_MASK)) {
                *(u16 *)(D_8015C006 + o) = *(u16 *)(PS1_P(u8, *(u32 *)(PS1_P(u8, obj) + 0x18)) + 2);
                break;
            }
        }
    }
    func_8003A480();
    func_8003A538();
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A3B4);
#endif

extern s8 D_80098858, D_80098859[], D_8009885A[], D_8009885C[], D_8009885D[], D_8009885E[], D_80098860[], D_80098861[], D_80098862[];
extern s16 D_80098870, D_80098872[], D_80098874[], D_80098878[], D_8009887A[], D_8009887C[], D_80098880[], D_80098882[], D_80098884[];
extern s32 D_80098900, D_80098904[], D_80098908[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Objects outside the -G32 gp window are declared [] here, so FUNCTIONAL per the [] ruling (matches but for one differing line). */
/* Sets up the scene's three 3-component vectors: bound words 0x93C (and -0x93C), the 0xA0 and 0x60 byte triples, zero angles and the
 * 0xA0 word triple. The [] externs are objects outside the -G32 gp window that the original reaches through lui. */
void func_8003A480(void) {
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
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A480);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A538);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A744);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A918);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AC24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AC9C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003ACF4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AD14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B140);

extern s32 D_800BE1B4[], D_800B6230[], D_800BD3B8[]; /* a 0x380-word buffer ends at D_800BE1B8; extents unknown */
void func_800176DC(void *src, void *dst, s32 blocks); /* copies `blocks` 32-byte blocks */

void func_8003B278(s32 arg0) {
    s32 *p;
    s32 n;

    if (arg0 == 0) {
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

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B2D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B360);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B420);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B4BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B540);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B5B4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B8B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BA58);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BC44);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BD0C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BDC0);

void func_8003BE38(void) {
}
