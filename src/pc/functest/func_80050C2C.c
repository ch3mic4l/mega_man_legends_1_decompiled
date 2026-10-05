/* Equivalence test of the FUNCTIONAL `func_80050C2C` (src/main/game_800485E4.c): the actor record's trigger test. Its callees run for real: func_800514FC
 * (the trigger lookup, tested by func_800514FC.c), func_80051970 (the gate), func_800519E4, func_80051A78, func_80063BC8, func_8001DA58/DA8C (the scene flags),
 * func_8001DDE4, func_8001F6C4 with Cd_enqueue_7_file/Cd_enqueue_7, func_8002EE90 (on live pools, with func_8002F3A8) and the libgte HLE. The expectation comes from the
 * original asm of func_80050C2C and its small callees (their .s files in the matching build's split), read instruction by instruction, record R:
 *
 *   - func_800514FC(R, word R+0x78, &hit) returns 0: the result is 0. Else, when the high nibble of byte R+1 is clear the gate argument is R and a nonzero
 *     signed byte R+0xBD ends the call with 0; with the nibble set the gate argument is 0. The result of all later paths is the hit's type (a halfword);
 *   - func_80051970(g): 0 for g = 0; else 1 exactly when the word g+0x184 is 0, the byte g+9 is 0, 1 or 4 (unsigned), the halfwords g+0x136 and g+0x11E
 *     share a bit and neither byte g+0x174 & 0xC0 nor byte g+0x177 is set;
 *   - the type is dispatched through the asm's 100-entry jump table (types 1..0x64; anything else does nothing). Its groups, from the table's words:
 *     1; 2, 4, 5, 6; 3; 8; 0x10; the "call" group 0x20..0x27, 0x2A, 0x2B, 0x30..0x37, 0x39, 0x3A, 0x3C..0x3F, 0x40..0x43, 0x45..0x49, 0x55; 0x2C, 0x2D; 0x2F;
 *     0x38; 0x3B; 0x44; 0x50; 0x52; 0x53; 0x54; 0x56; 0x60; 0x61..0x64; the rest of 1..0x64 only returns. Type 1 needs the gate argument (else it returns); the
 *     others call func_80051970(g) and return when it says 0 (0x10 does not call it);
 *   - the stage's entry list is at the address in the scratchpad word 0x50: 0x18-byte entries (halfwords flags, kind, h4, bytes 6 and 7, then halfwords x y z
 *     angle at +8 and the same four at +0x10), the first with flags -1 ends it. "Matching" compares the hit's x, y, z halfwords with the entry's at +8..+0xC
 *     (type 3, 2/4/5/6 also the angle: (hit angle - entry angle + 0x200) & 0xFFF below 0x401 for 2/4/5/6; the bit 0x400 of that sum clear for 3);
 *   - type 1, first matching entry: the request record D_800C3558 gets byte +0x14 = -1, halfwords dst x = entry dst x + (R+0x14, a halfword) - entry x, dst
 *     y = halfword R+0x16, dst z = entry dst z + halfword R+0x18 - entry z (16-bit), +0x12 = halfword R+0x56, bytes +0x16 = entry byte 6, +0x15 = 0,
 *     +0x17 = entry byte 7; the result is 1's type with no more calls;
 *   - types 2/4/5/6: the first matching entry; func_800519E4 nonzero ends, else func_80051A78 nonzero ends, else the "request" tail (below); type 8: the
 *     same without func_80051A78; the request tail: byte +0x14 = 2, halfwords +8..+0xE = the entry's dst x y z angle, +0x12 = the entry's dst angle, +0x16 =
 *     entry byte 6, +0x15 = 0, +0x19 = 0x15, +0x18 = 2, +0x17 = entry byte 7, then func_8001F6C4;
 *   - type 3: entries are scanned in order: not matching in x/y/z or the angle test: next; then q = ((hit angle + 0x200) / 1024) & 3 (division toward
 *     zero): q 0 skips the entry when the halfword R+0x18 is below the hit's z, q 1 when R+0x14 is below the hit's x, q 2 when the hit's z is below R+0x18,
 *     q 3 when the hit's x is below R+0x14; then func_800519E4 nonzero ends; the entry's flags bit 15 clear: flag 0x7B1 is set and it ends; else the
 *     request record gets the hit x y z angle at +0, the entry's dst x y z angle at +8, +0x10 = the entry's angle, +0x12 = the entry's dst angle, +0x16 and +0x17
 *     the entry's bytes 6 and 7, +0x19 = 0xA, +0x15 = 0, +0x18 = 2, then func_8002EE90(0x56, 5) (the pool table below), flag 0x7B0, func_8001F6C4;
 *   - 0x10: when byte R+0x74 is 0 and flag 0x60F is set: halfword R+0x14 += 8 and word R+0x1C += 0x80000;
 *   - the call group: func_80063BC8(0, a1, 0, a3), a1 = 0 (0x10 for 0x60..0x64), a3 = byte table[type] + (param & 0xF) for the group and 0x61..0x64
 *     (the table at 0x8008AA58), the table at 0x8008AA6C / AA44 / AA60 / AA68 / AA50 / AA70 indexed by param & 0xF for 0x2C-D / 0x2F / 0x38 / 0x3B / 0x44 / 0x60;
 *   - 0x50: param low byte 0: call with a3 = 6; else Game_stage 0xE: flag 0x608 is set when flag 0x1E is clear; any other stage: flag 0x605 when flag 0x27 is
 *     clear. 0x52: low byte 0: when flag 0x44 is clear call with a3 = 0xC; else when flag 0x49 is clear call with a3 = 0x11. 0x53: needs the low byte 0 (else
 *     returns): flag 0x56 clear: D_800C1C8A |= 0x40, else call with a3 = 1. 0x54: D_800C1C84 |= 1 << (param & 0x1F). 0x56: low byte 0: call with a3 = 0x1C;
 *   - func_80063BC8 with the byte at Game_work (D_800C1B10) equal to 3 writes the record at 0x800987B0: byte 0 = 1, byte 1 = a1, halfword +2 = 2 when a1 & 2
 *     else 0, bytes +4 = a2, +5 = a3, halfword +6 = 0, word +8 = a0; flags: byte n >> 3, mask 0x80 >> (n & 7); func_800519E4(e): 0 when flag 0x7E0 and
 *     flag (e.flags & 0x1F | 0x7E0) are both clear, else 1 at once when flag 0x7C0 or (e.flags & 0x1F | 0x7C0) is set, else func_80063BC8(0, 0, 0, e.h4) and 1;
 *     func_80051A78(e): kind 1: byte D_800C1B62 zero and flag 0x2C set: scene 0x1B; kind 2: flag 0x28 clear: set it, scene 0x18; kind 3: flag 0x29 clear: set
 *     it, scene 0x27; (each returns 1 after func_8001DDE4(scene)); else 0; func_8001DDE4(s) (when the halfword D_800B521E is not negative) sets byte 0 of D_800C4C48 to
 *     1, byte +1 = s, bytes +8..+0xB = 0, words +4, +0xC, +0x10, +0x14, +0x18, +0x1C, +0xA4 = 0 and the words +0x24..+0x60 = 0;
 *     func_8001F6C4 (the sound file of the request): the table at D_800893BC[byte D_800C356E] (an s16 array), id = its first entry; when the halfword D_800C1B78
 *     equals id the id becomes entry [byte D_800C356F + 1] and nothing is queued when it is negative or equals the halfword D_800C1B7A; else (or after that) the
 *     request queue gets a kind 7 request with the file's LBA at +8 (the queue is empty: the tail advances one 16-byte record).
 *
 * One expectation per case, from this description (`model()`), not the C. The scene (`trigscene.h`) is one record with one box and one part: the hit's type
 * is the part's high byte, its parameter the part's last halfword, its position the box's and part's centre; all 256 cells carry tile 1. Varied per case:
 * the record's gate fields, the type (every value 1..0xFF, the jump-table ones more often), the parameter (bit 15 clear: a set bit makes the probe the
 * moved point, which func_800514FC.c covers), the entry list (0..4 entries, matching in all or all but one coordinate, any angle difference including
 * +-0x200, +-0x400, +-0x401, a matching entry second), the entries' flags, kinds and bytes, every scene flag bit (random bytes), Game_work's byte (3 or not), D_800C1B62,
 * D_800B521E, Game_stage (0xE or not), the three tables the call group reads, the sound file tables. Compared after the call: the result, the request record
 * D_800C3558 (0x1A bytes), the 0x10 bytes at 0x800987B0, the 0x100 flag bytes, D_800C1C84 and D_800C1C8A, the 0x200 bytes of the record, the first two request queue
 * records and the tail, 0x100 bytes of D_800C4C48; the scene and the entry list are only read.
 * The pools: func_8002EE90(0x56, 5) runs on live records (the table above `m_pool_call`, read from the asm of func_8002EE90 and func_8002F3A8: the five masks
 * 0x2/0x4/0x10/0x40 selected, 0x1/0x8/0x20/0x80/0x100 not, flags 5 = toggle bits 0 and 1 of byte +6); every region and occupancy word is compared after the call.
 * Not observed: the quadrant `q` division by 1024 for the angles the generator draws only, and whether the stage path reaches the rarely taken types (0x10, 0x50,
 * 0x52, 0x53, 0x54, 0x56, 0x60, 0x61..0x64) is not measured here.
 * Hand mutations of the C under test that this test fails (a scratch copy of game_800485E4.c each, never the expectation): the angle window `< 0x401` as
 * `<= 0x401`; type 3's `& 0x400` as `& 0x200`; each of the four `q` skips `<` as `<=`; the quadrant `/ 1024` as `>> 10`; the request bytes +0x19 (0xA), +0x14 (2),
 * +0x10 (the entry's angle), +0x12 (record angle at +0x58), type 1's dst z (entry y for z); flag 0x7B1 as 0x7B2; 0x10's `+= 8` as `+= 9` and `+= 0x80000` as
 * `+= 0x8000`; the call group's `par & 0xF` as `& 0x7`, a1 0x10 as 0x11, the 0x2C table index, 0x60's table value + 1; 0x50's `par & 0xFF` as `par & 0xF`,
 * Game_stage 0xE as 0xF, flags 0x1E/0x27 neighbours and the flag it sets (0x608/0x605); 0x52's flags 0x44/0x49; 0x53's flag 0x56 and the |= 0x40; 0x54's `& 0x1F` as
 * `& 0xF`; 0x56's a3; `||` as `&&` between func_800519E4 and func_80051A78; the entry's flags bit 15 as bit 14; type 1's gate test removed; case 8's z compare
 * turned into `!=`; the +0xBD test as `> 0`; the high-nibble test as `& 0xE0`. The pool call's mask as 0x57, 0x5E, 0x16, 0x46, 0x36, 0x52, 0x100 and its flags as 4, 1, 7, 0xD, 0x85, and the call removed: all fail (the former survivor 0x57 included). */
#include "functest.h"
#include "trigscene.h"

#include "psyq/libgpu.h"
#include "r4.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    s16 pos[4];
    u16 type;
    u16 param;
} Hit;

extern s16 D_80092348[1025];
u16 func_80050C2C(u8 *rec);
s32 func_8004E304(s16 *box, s32 arg1);

extern u8 D_800C3558[], D_800987B0[], D_800BE378[], D_800C1C84[], D_800C1C8A[], D_800C4C48[], Cd_request_queue[], Cd_file_table[], D_800893BC[];
extern u8 D_8008AA44[], D_800C1B10[], D_800C1B62[], D_800C1B78[], D_800C1B7A[], D_800B521E[], Game_stage[];
extern u32 Cd_request_tail;
extern u8 D_800987E8[], D_80098B20[], D_800987CC[], D_80098838[], D_8009CF88[];
extern u8 D_800B51B0[], D_8009F108[], D_800C3580[], D_800BFB20[], D_800A3B40[], D_800A2D08[], D_800BF118[], D_800BBA90[];
extern u8 D_8009888C[], D_800989F0[], D_800987EC[], D_800989CC[];

/* The actor pools func_8002EE90 walks and the words that say which of their records are live, all kept in the compared image so that the call
 * func_8002EE90(0x56, 5) of type 3's request is observed on live records: every region is filled with random bytes and random occupancy words, and the
 * expectation is built from this table (not from the C): the mask 0x56 selects the pools 0x2 (D_8009F108), 0x4 (D_800C3580), 0x10 (D_8009CF88) and 0x40
 * (the records of D_800A3B40 whose byte +2 is below 0x80); with the flags 5 (bit 7 clear) a live selected record has its byte +6 XORed with 3 (bit 0 and
 * bit 1 toggled), everything else stays as it was. A record is live when bit 31 - n of the pool's occupancy word is set; the D_8009CF88 records are also
 * live while their byte 0 has bit 0 or 1 set; D_800A3B40's 64 records use two words, 32 each. */
typedef struct {
    u8 *base;
    u32 len;
} PoolRegion;
enum { PR_PLAYERS, PR_9F108, PR_C3580, PR_BFB20, PR_9CF88, PR_A3B40, PR_A2D08, PR_BF118, PR_BBA90, PR_W_888C, PR_W_87E8, PR_W_8B20, PR_W_89F0, PR_W_87CC,
       PR_W_8838, PR_W_87EC, PR_W_89CC, PR_N };
static const PoolRegion pool_reg[PR_N] = {
    [PR_PLAYERS] = {D_800B51B0, 2 * 0x5F4}, [PR_9F108] = {D_8009F108, 0x10 * 0x3C0}, [PR_C3580] = {D_800C3580, 4 * 0x5A4}, [PR_BFB20] = {D_800BFB20, 0x10 * 0x10C},
    [PR_9CF88] = {D_8009CF88, 0x20 * 0x10C}, [PR_A3B40] = {D_800A3B40, 0x40 * 0x48}, [PR_A2D08] = {D_800A2D08, 0x10 * 0x24}, [PR_BF118] = {D_800BF118, 0x20 * 0x50},
    [PR_BBA90] = {D_800BBA90, 0xB * 0x38}, [PR_W_888C] = {D_8009888C, 4}, [PR_W_87E8] = {D_800987E8, 4}, [PR_W_8B20] = {D_80098B20, 4}, [PR_W_89F0] = {D_800989F0, 4},
    [PR_W_87CC] = {D_800987CC, 4}, [PR_W_8838] = {D_80098838, 8}, [PR_W_87EC] = {D_800987EC, 4}, [PR_W_89CC] = {D_800989CC, 4},
};
#define POOL_TOTAL (2 * 0x5F4 + 0x3C00 + 0x1690 + 0x10C0 + 0x2180 + 0x1200 + 0x240 + 0xA00 + 0x268 + 4 * 6 + 8 + 4)


#define REC 0x00123000u
#define REC_LEN 0x200u
#define ENT 0x00156000u    /* the entry list in the scene's area */
#define IDTAB 0x00156800u  /* the sound id table: 0x120 halfwords */
#define SP_LO 0x30u
#define SP_LEN 0x110u

static const Ps1FnEntry r4_e[] = {{PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))func_8004E304}};
static const char *const r4_n[] = {"func_8004E304"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 1, NULL, 0};

static u32 rng_state = 0x50C2Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}
static int pct(unsigned p) {
    return rng() % 100 < p;
}

/* byte-array accessors */
static u32 g16(const u8 *b, u32 o) {
    u16 v;

    memcpy(&v, b + o, 2);
    return v;
}
static s32 g16s(const u8 *b, u32 o) {
    s16 v;

    memcpy(&v, b + o, 2);
    return v;
}
static u32 g32(const u8 *b, u32 o) {
    u32 v;

    memcpy(&v, b + o, 4);
    return v;
}
static void p16(u8 *b, u32 o, u32 v) {
    u16 h = (u16)v;

    memcpy(b + o, &h, 2);
}
static void p32(u8 *b, u32 o, u32 v) {
    memcpy(b + o, &v, 4);
}

/* the compared state */
typedef struct {
    u8 req[0x20];
    u8 q7b0[0x10];
    u8 fl[0x100];
    u8 c84[4];
    u8 c8a[2];
    u8 rec[REC_LEN];
    u8 cdq[0x20];
    u8 cdtail[4];
    u8 scn[0x100];
    u8 pool[POOL_TOTAL];
} Img;

static u32 pool_off(int r) {
    u32 o = 0;
    int i;

    for (i = 0; i < r; i++)
        o += pool_reg[i].len;
    return o;
}

static void load_img(Img *m) {
    int i;

    memcpy(m->req, D_800C3558, sizeof(m->req));
    memcpy(m->q7b0, D_800987B0, sizeof(m->q7b0));
    memcpy(m->fl, D_800BE378, sizeof(m->fl));
    memcpy(m->c84, D_800C1C84, 4);
    memcpy(m->c8a, D_800C1C8A, 2);
    memcpy(m->rec, ps1ram + REC, REC_LEN);
    memcpy(m->cdq, Cd_request_queue, sizeof(m->cdq));
    memcpy(m->cdtail, &Cd_request_tail, 4);
    memcpy(m->scn, D_800C4C48, sizeof(m->scn));
    for (i = 0; i < PR_N; i++)
        memcpy(m->pool + pool_off(i), pool_reg[i].base, pool_reg[i].len);
}

static const char *diff_img(const Img *a, const Img *b) {
    if (memcmp(a->req, b->req, sizeof(a->req)))
        return "D_800C3558";
    if (memcmp(a->q7b0, b->q7b0, sizeof(a->q7b0)))
        return "0x800987B0";
    if (memcmp(a->fl, b->fl, sizeof(a->fl)))
        return "flags";
    if (memcmp(a->c84, b->c84, 4))
        return "D_800C1C84";
    if (memcmp(a->c8a, b->c8a, 2))
        return "D_800C1C8A";
    if (memcmp(a->rec, b->rec, REC_LEN))
        return "record";
    if (memcmp(a->cdq, b->cdq, sizeof(a->cdq)) || memcmp(a->cdtail, b->cdtail, 4))
        return "cd queue";
    if (memcmp(a->scn, b->scn, sizeof(a->scn)))
        return "D_800C4C48";
    if (memcmp(a->pool, b->pool, sizeof(a->pool)))
        return "an actor pool";
    return NULL;
}

/* the inputs the model reads besides the Img */
typedef struct {
    u32 ent;          /* the entry list's PS1 address (also at scratchpad 0x50) */
    Hit hit;          /* what func_800514FC will return, when found */
    int found;        /* the scene yields a hit */
    u8 b1e0;          /* Game_work's byte */
    u8 b62;
    s16 h521e;
    u8 stage;
    u32 qaddr;        /* PS1 address of Cd_request_queue */
    u8 tab[0x80];     /* D_8008AA44.. */
    u8 *idtab;        /* the sound id table (host pointer, read as raw bytes) */
    u8 *ftab;         /* Cd_file_table (host) */
    u16 h1b78, h1b7a;
} In;

#define NPATH 64
static unsigned path[NPATH];
#define PATH(n) (path[n]++)
/* path names, for the failure text and the report */
static const char *const path_name[NPATH] = {
    [0] = "514FC found nothing", [1] = "gate: +0xBD set", [2] = "gate skipped (+1 high nibble)", [3] = "type 1 hit", [4] = "type 1 no entry", [5] = "type 1 no gate",
    [6] = "2/4/5/6 gate fails", [7] = "2/4/5/6 entry request", [8] = "2/4/5/6 800519E4 ends", [9] = "2/4/5/6 51A78 ends", [10] = "2/4/5/6 angle rejects",
    [11] = "8 request", [12] = "8 800519E4 ends", [13] = "3 request", [14] = "3 800519E4 ends", [15] = "3 flag 0x7B1", [16] = "3 q skip (q0)",
    [17] = "3 q skip (q1)", [18] = "3 q skip (q2)", [19] = "3 q skip (q3)", [20] = "3 angle bit rejects", [21] = "0x10 nudge", [22] = "0x10 no nudge",
    [23] = "call group", [24] = "0x61..0x64 call", [25] = "0x50 low 0 call", [26] = "0x50 stage E flag", [27] = "0x50 other flag", [28] = "0x52 0x44 call",
    [29] = "0x52 0x49 call", [30] = "0x53 flag 0x56 clear", [31] = "0x53 call", [32] = "0x54 bit", [33] = "0x56 call", [34] = "0x60 call", [35] = "2C/2D call",
    [36] = "2F call", [37] = "38 call", [38] = "3B call", [39] = "44 call", [40] = "type outside 1..0x64", [41] = "type in the table but nothing",
    [42] = "A78 kind 1 start", [43] = "A78 kind 2 start", [44] = "A78 kind 3 start", [45] = "A78 returns 0", [46] = "9E4 posts", [47] = "queue entry made",
    [48] = "queue skipped (negative/equal)", [49] = "63BC8 writes (state 3)", [50] = "63BC8 silent", [51] = "DDE4 skipped (negative 521E)", [52] = "gate 51970 passes",
    [53] = "gate 51970 fails (state)", [54] = "3 no matching entry", [55] = "pool call: a selected live record toggled", [56] = "pool call: an unselected live record left alone",
    [57] = "pool call: a selected dead record left alone",
};

static int flag(const Img *m, u32 n) {
    return (m->fl[n >> 3] & (0x80u >> (n & 7))) != 0;
}
static void setflag(Img *m, u32 n) {
    m->fl[n >> 3] |= (u8)(0x80u >> (n & 7));
}

/* func_8002EE90(0x56, 5) on the image: the table above, one pool at a time. */
static void m_pool_call(Img *m) {
    static const struct {
        int region, bits, bank; /* the pool, the occupancy word's region, the word (0/1) of the two-word pool */
        u32 count, stride;
        int selected;           /* mask 0x56 picks it */
        int byte0_live;         /* also live while byte 0 has bit 0 or 1 set */
        int split;              /* D_800A3B40 only: 1 the records with byte +2 below 0x80 (pool 0x40), 2 those at 0x80 or above (pool 0x20) */
    } pools[] = {
        {PR_PLAYERS, PR_W_888C, 0, 2, 0x5F4, 0, 0, 0},
        {PR_9F108, PR_W_87E8, 0, 0x10, 0x3C0, 1, 0, 0},
        {PR_C3580, PR_W_8B20, 0, 4, 0x5A4, 1, 0, 0},
        {PR_BFB20, PR_W_89F0, 0, 0x10, 0x10C, 0, 0, 0},
        {PR_9CF88, PR_W_87CC, 0, 0x20, 0x10C, 1, 1, 0},
        {PR_A3B40, PR_W_8838, 0, 0x20, 0x48, 1, 0, 1},
        {PR_A3B40, PR_W_8838, 1, 0x20, 0x48, 1, 0, 1},
        {PR_A3B40, PR_W_8838, 0, 0x20, 0x48, 0, 0, 2},
        {PR_A3B40, PR_W_8838, 1, 0x20, 0x48, 0, 0, 2},
        {PR_A2D08, PR_W_87EC, 0, 0x10, 0x24, 0, 0, 0},
        {PR_BF118, PR_W_89CC, 0, 0x20, 0x50, 0, 0, 0},
    };
    unsigned k;

    for (k = 0; k < sizeof(pools) / sizeof(pools[0]); k++) {
        u32 word = g32(m->pool, pool_off(pools[k].bits) + 4u * (u32)pools[k].bank);
        u32 first = 0x20u * (u32)pools[k].bank; /* only the two-word pool has a second word, and it is the only one with bank 1 */
        u32 n;

        if (pools[k].split == 0)
            first = 0;
        for (n = 0; n < pools[k].count; n++) {
            u8 *rec = m->pool + pool_off(pools[k].region) + (first + n) * pools[k].stride;
            int live = ((word >> (31 - n)) & 1) != 0 || (pools[k].byte0_live && (rec[0] & 3) != 0);

            if ((pools[k].split == 1 && rec[2] >= 0x80) || (pools[k].split == 2 && rec[2] < 0x80))
                continue; /* the other half */
            if (!live) {
                if (pools[k].selected)
                    PATH(57);
                continue;
            }
            if (pools[k].selected) {
                rec[6] ^= 3;
                PATH(55);
            } else {
                PATH(56);
            }
        }
    }
}

static void m_63bc8(Img *m, const In *in, s32 a0, s32 a1, s32 a2, s32 a3) {
    if ((s8)in->b1e0 == 3) {
        m->q7b0[0] = 1;
        m->q7b0[1] = (u8)a1;
        p16(m->q7b0, 2, (a1 & 2) ? 2 : 0);
        m->q7b0[4] = (u8)a2;
        m->q7b0[5] = (u8)a3;
        p16(m->q7b0, 6, 0);
        p32(m->q7b0, 8, (u32)a0);
        PATH(49);
    } else {
        PATH(50);
    }
}

static int m_9e4(Img *m, const In *in, const u8 *e) {
    u32 f = g16(e, 0);

    if (!flag(m, 0x7E0) && !flag(m, (f & 0x1F) | 0x7E0))
        return 0;
    if (flag(m, 0x7C0))
        return 1;
    if (flag(m, (f & 0x1F) | 0x7C0))
        return 1;
    m_63bc8(m, in, 0, 0, 0, (s16)g16s(e, 4));
    PATH(46);
    return 1;
}

static void m_dde4(Img *m, const In *in, s32 s) {
    u32 k;

    if (in->h521e < 0) {
        PATH(51);
        return;
    }
    m->scn[0] = 1;
    m->scn[1] = (u8)s;
    for (k = 8; k < 0xC; k++)
        m->scn[k] = 0;
    p32(m->scn, 0x4, 0);
    p32(m->scn, 0xC, 0);
    p32(m->scn, 0x10, 0);
    p32(m->scn, 0x14, 0);
    p32(m->scn, 0x18, 0);
    p32(m->scn, 0x1C, 0);
    p32(m->scn, 0xA4, 0);
    for (k = 0x24; k <= 0x60; k += 4)
        p32(m->scn, k, 0);
}

static int m_a78(Img *m, const In *in, const u8 *e) {
    s32 scene;

    switch (g16s(e, 2)) {
    case 1:
        if (in->b62 == 0 && flag(m, 0x2C)) {
            scene = 0x1B;
            PATH(42);
            break;
        }
        PATH(45);
        return 0;
    case 2:
        if (!flag(m, 0x28)) {
            setflag(m, 0x28);
            scene = 0x18;
            PATH(43);
            break;
        }
        PATH(45);
        return 0;
    case 3:
        if (!flag(m, 0x29)) {
            setflag(m, 0x29);
            scene = 0x27;
            PATH(44);
            break;
        }
        PATH(45);
        return 0;
    default:
        PATH(45);
        return 0;
    }
    m_dde4(m, in, scene);
    return 1;
}

/* func_8001F6C4: the request's sound file */
static void m_f6c4(Img *m, const In *in) {
    u8 entry = m->req[0x17];
    s32 id = g16s(in->idtab, 0);

    if ((s16)in->h1b78 == id) {
        id = g16s(in->idtab, 2u * ((u32)entry + 1));
        if (id < 0 || (s16)in->h1b7a == id) {
            PATH(48);
            return;
        }
    }
    p32(m->cdq, 0, 7);
    p32(m->cdq, 8, g32(in->ftab, 12u * (u32)id));
    p32(m->cdtail, 0, in->qaddr + 16);
    PATH(47);
}

static int m_gate(const u8 *rec) {
    u32 st = rec[9];

    if (g32(rec, 0x184) != 0)
        return 0;
    if (!(st < 2 || st == 4))
        return 0;
    if ((g16(rec, 0x136) & g16(rec, 0x11E)) == 0)
        return 0;
    if ((rec[0x174] & 0xC0) || rec[0x177])
        return 0;
    return 1;
}

static int is_call_group(u32 t) {
    static const u8 g[] = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x2A, 0x2B, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x39, 0x3A, 0x3C, 0x3D, 0x3E,
                           0x3F, 0x40, 0x41, 0x42, 0x43, 0x45, 0x46, 0x47, 0x48, 0x49, 0x55};
    unsigned i;

    for (i = 0; i < sizeof(g); i++)
        if (g[i] == t)
            return 1;
    return 0;
}

static u8 tb(const In *in, u32 off) {
    return in->tab[off];
}

static u32 model(Img *m, const In *in) {
    u8 *rec = m->rec;
    int has_gate;
    u32 type, par;
    s16 hp[4];
    u32 ent0 = in->ent & PS1_RAM_MASK;
    const u8 *ents = ps1ram + ent0;
    u32 ei;
    s32 a1 = 0, a3 = 0;

    if (!in->found) {
        PATH(0);
        return 0;
    }
    has_gate = 0;
    if ((rec[1] & 0xF0) == 0) {
        has_gate = 1;
        if ((s8)rec[0xBD] != 0) {
            PATH(1);
            return 0;
        }
    } else {
        PATH(2);
    }
    type = in->hit.type;
    par = in->hit.param;
    memcpy(hp, in->hit.pos, sizeof(hp));
    if (type < 1 || type > 0x64) {
        PATH(40);
        return type;
    }
    if (type == 1) {
        if (!has_gate) {
            PATH(5);
            return type;
        }
        for (ei = 0; g16s(ents, ei * 0x18) != -1; ei++) {
            const u8 *e = ents + ei * 0x18;

            if (hp[0] == g16s(e, 8) && hp[1] == g16s(e, 10) && hp[2] == g16s(e, 12)) {
                m->req[0x14] = 0xFF;
                p16(m->req, 8, g16(e, 0x10) + g16(rec, 0x14) - g16(e, 8));
                p16(m->req, 10, g16(rec, 0x16));
                p16(m->req, 12, g16(e, 0x14) + g16(rec, 0x18) - g16(e, 12));
                p16(m->req, 0x12, g16(rec, 0x56));
                m->req[0x16] = e[6];
                m->req[0x15] = 0;
                m->req[0x17] = e[7];
                PATH(3);
                return type;
            }
        }
        PATH(4);
        return type;
    }
    if (type == 2 || type == 4 || type == 5 || type == 6 || type == 8 || type == 3) {
        int g = has_gate ? m_gate(rec) : 0;

        if (!g) {
            PATH(has_gate ? 53 : 6);
            return type;
        }
        PATH(52);
        for (ei = 0; g16s(ents, ei * 0x18) != -1; ei++) {
            const u8 *e = ents + ei * 0x18;
            s32 dang = (s32)hp[3] - g16s(e, 14) + 0x200;

            if (!(hp[0] == g16s(e, 8) && hp[1] == g16s(e, 10) && hp[2] == g16s(e, 12)))
                continue;
            if (type == 3) {
                s32 q;

                if (dang & 0x400) {
                    PATH(20);
                    continue;
                }
                q = (((s32)hp[3] + 0x200) / 1024) & 3;
                if (q == 0 && g16s(rec, 0x18) < hp[2]) {
                    PATH(16);
                    continue;
                }
                if (q == 1 && g16s(rec, 0x14) < hp[0]) {
                    PATH(17);
                    continue;
                }
                if (q == 2 && hp[2] < g16s(rec, 0x18)) {
                    PATH(18);
                    continue;
                }
                if (q == 3 && hp[0] < g16s(rec, 0x14)) {
                    PATH(19);
                    continue;
                }
                if (m_9e4(m, in, e)) {
                    PATH(14);
                    return type;
                }
                if ((g16(e, 0) & 0x8000) == 0) {
                    setflag(m, 0x7B1);
                    PATH(15);
                    return type;
                }
                p16(m->req, 0, (u16)hp[0]);
                p16(m->req, 2, (u16)hp[1]);
                p16(m->req, 4, (u16)hp[2]);
                p16(m->req, 6, (u16)hp[3]);
                p16(m->req, 8, g16(e, 0x10));
                p16(m->req, 10, g16(e, 0x12));
                p16(m->req, 12, g16(e, 0x14));
                p16(m->req, 14, g16(e, 0x16));
                p16(m->req, 0x10, g16(e, 14));
                p16(m->req, 0x12, g16(e, 0x16));
                m->req[0x16] = e[6];
                m->req[0x19] = 0xA;
                m->req[0x15] = 0;
                m->req[0x18] = 2;
                m->req[0x17] = e[7];
                m_pool_call(m);
                setflag(m, 0x7B0);
                m_f6c4(m, in);
                PATH(13);
                return type;
            }
            if (type != 8 && (dang & 0xFFF) >= 0x401) {
                PATH(10);
                continue;
            }
            if (m_9e4(m, in, e)) {
                PATH(type == 8 ? 12 : 8);
                return type;
            }
            if (type != 8 && m_a78(m, in, e)) {
                PATH(9);
                return type;
            }
            m->req[0x14] = 2;
            p16(m->req, 8, g16(e, 0x10));
            p16(m->req, 10, g16(e, 0x12));
            p16(m->req, 12, g16(e, 0x14));
            p16(m->req, 14, g16(e, 0x16));
            p16(m->req, 0x12, g16(e, 0x16));
            m->req[0x16] = e[6];
            m->req[0x15] = 0;
            m->req[0x19] = 0x15;
            m->req[0x18] = 2;
            m->req[0x17] = e[7];
            m_f6c4(m, in);
            PATH(type == 8 ? 11 : 7);
            return type;
        }
        if (type == 3)
            PATH(54);
        return type;
    }
    if (type == 0x10) {
        if ((s8)rec[0x74] == 0 && flag(m, 0x60F)) {
            p16(rec, 0x14, g16(rec, 0x14) + 8);
            p32(rec, 0x1C, g32(rec, 0x1C) + 0x80000);
            PATH(21);
        } else {
            PATH(22);
        }
        return type;
    }
    /* the groups that need the gate */
    if (!(is_call_group(type) || (type >= 0x61 && type <= 0x64) || type == 0x2C || type == 0x2D || type == 0x2F || type == 0x38 || type == 0x3B || type == 0x44 ||
          type == 0x50 || type == 0x52 || type == 0x53 || type == 0x54 || type == 0x56 || type == 0x60)) {
        PATH(41);
        return type;
    }
    if (!(has_gate && m_gate(rec))) {
        PATH(has_gate ? 53 : 6);
        return type;
    }
    PATH(52);
    if (is_call_group(type)) {
        a1 = 0;
        a3 = tb(in, 0x14 + type) + (s32)(par & 0xF);
        PATH(23);
    } else if (type >= 0x61 && type <= 0x64) {
        a1 = 0x10;
        a3 = tb(in, 0x14 + type) + (s32)(par & 0xF);
        PATH(24);
    } else if (type == 0x2C || type == 0x2D) {
        a3 = tb(in, 0x28 + (par & 0xF));
        PATH(35);
    } else if (type == 0x2F) {
        a3 = tb(in, 0x0 + (par & 0xF));
        PATH(36);
    } else if (type == 0x38) {
        a3 = tb(in, 0x1C + (par & 0xF));
        PATH(37);
    } else if (type == 0x3B) {
        a3 = tb(in, 0x24 + (par & 0xF));
        PATH(38);
    } else if (type == 0x44) {
        a3 = tb(in, 0xC + (par & 0xF));
        PATH(39);
    } else if (type == 0x60) {
        a1 = 0x10;
        a3 = tb(in, 0x2C + (par & 0xF));
        PATH(34);
    } else if (type == 0x50) {
        if ((par & 0xFF) == 0) {
            a3 = 6;
            PATH(25);
        } else if (in->stage == 0xE) {
            if (!flag(m, 0x1E))
                setflag(m, 0x608);
            PATH(26);
            return type;
        } else {
            if (!flag(m, 0x27))
                setflag(m, 0x605);
            PATH(27);
            return type;
        }
    } else if (type == 0x52) {
        if ((par & 0xFF) == 0) {
            if (flag(m, 0x44))
                return type;
            a3 = 0xC;
            PATH(28);
        } else {
            if (flag(m, 0x49))
                return type;
            a3 = 0x11;
            PATH(29);
        }
    } else if (type == 0x53) {
        if ((par & 0xFF) != 0)
            return type;
        if (!flag(m, 0x56)) {
            p16(m->c8a, 0, g16(m->c8a, 0) | 0x40);
            PATH(30);
            return type;
        }
        a3 = 1;
        PATH(31);
    } else if (type == 0x54) {
        p32(m->c84, 0, g32(m->c84, 0) | (1u << (par & 0x1F)));
        PATH(32);
        return type;
    } else { /* 0x56 */
        if ((par & 0xFF) != 0)
            return type;
        a3 = 0x1C;
        PATH(33);
    }
    m_63bc8(m, in, 0, a1, 0, a3);
    return type;
}

typedef struct {
    u8 *p;
    size_t n;
    u8 *save;
} Saved;

static Saved saved[60];
static int nsaved;

static void keep(void *p, size_t n) {
    saved[nsaved].p = p;
    saved[nsaved].n = n;
    saved[nsaved].save = malloc(n);
    memcpy(saved[nsaved].save, p, n);
    nsaved++;
}
static void restore_all(void) {
    int i;

    for (i = 0; i < nsaved; i++) {
        memcpy(saved[i].p, saved[i].save, saved[i].n);
        free(saved[i].save);
    }
    nsaved = 0;
}

static unsigned n_cases, n_ret0, n_nonzero;

static void run_case(void) {
    static TsScene s;
    static In in;
    static Img want, got;
    static u8 area_before[TS_AREA_LEN];
    u8 *rec = ps1ram + REC;
    u8 *ent;
    int nent, i, k, match_at, hit_found;
    u32 type;
    u16 par;
    s16 vx, vy, vz, ang;
    s16 dx, dy, dz;
    u32 r;
    static const u8 common[] = {1, 2, 3, 4, 5, 6, 8};
    static const u8 rare[] = {0x10, 0x50, 0x52, 0x53, 0x54, 0x56, 0x60, 0x61, 0x62, 0x63, 0x64, 0x2C, 0x2D, 0x2F, 0x38, 0x3B, 0x44};
    const char *d;

    memset(&s, 0, sizeof(s));
    memset(&in, 0, sizeof(in));
    /* the actor pools (first: D_800B521E lies in the players' pool, so the globals are set after): random records, and occupancy words that are random, empty or full (most records of a random word are live) */
    for (k = 0; k < PR_W_888C; k++) {
        u32 o;

        for (o = 0; o < pool_reg[k].len; o += 4)
            p32(pool_reg[k].base, o, rng());
    }
    for (k = PR_W_888C; k < PR_N; k++) {
        u32 o, mode = rng() % 4;

        for (o = 0; o < pool_reg[k].len; o += 4)
            p32(pool_reg[k].base, o, mode == 0 ? 0 : mode == 1 ? 0xFFFFFFFFu : rng());
    }
    /* the record */
    for (k = 0; k < (int)REC_LEN; k++)
        rec[k] = (u8)rng();
    vx = (s16)rnd(0x700, 0x1000);
    vz = (s16)rnd(0x700, 0x1000);
    vy = (s16)rnd(-0x100, 0x100);
    ang = (s16)rng();
    memcpy(rec + 0x14, &vx, 2);
    memcpy(rec + 0x16, &vy, 2);
    memcpy(rec + 0x18, &vz, 2);
    memcpy(rec + 0x56, &ang, 2);
    p32(rec, 0x78, 0);
    rec[1] = pct(65) ? (u8)(rng() & 0x0F) : (u8)(rng() | 0x10);
    rec[0xBD] = pct(85) ? 0 : (u8)(1 + rng() % 255);
    rec[9] = pct(75) ? (u8)rnd(0, 4) : (u8)rng();
    p32(rec, 0x184, pct(85) ? 0 : rng());
    p16(rec, 0x11E, pct(80) ? 0xFFFFu : rng());
    p16(rec, 0x136, pct(85) ? 0x0001u | (u16)rng() : (u16)(rng() & 0x7FFE));
    if (pct(70)) {
        rec[0x174] = (u8)(rng() & 0x3F);
        rec[0x177] = 0;
    }
    rec[0x74] = pct(50) ? 0 : (u8)rng();
    if (pct(70)) { /* a record that passes the gate (func_80051970) */
        rec[1] &= 0x0F;
        rec[0xBD] = 0;
        rec[9] = (u8)(rng() % 3 == 0 ? 4 : rng() % 2);
        p32(rec, 0x184, 0);
        p16(rec, 0x11E, 0x0004u);
        p16(rec, 0x136, 0x0004u | (u16)(rng() & 0xFFFB));
        rec[0x174] &= 0x3F;
        rec[0x177] = 0;
    }
    /* the hit */
    r = rng() % 100;
    type = r < 25 ? common[rng() % 7] : r < 40 ? rare[rng() % sizeof(rare)] : r < 70 ? 1 + rng() % 0x64 : 1 + rng() % 0xFF;
    par = (u16)(rng() & 0x7FFF);
    if (pct(30))
        par &= 0xFF00; /* the low byte 0 branches */
    else if (pct(20))
        par = (u16)((par & 0xFF00) | (0x10 * (1 + rng() % 15))); /* a nonzero low byte with a zero low nibble */
    dx = pct(30) ? 0 : (s16)rnd(-20, 20); /* 0: the hit's x equals the record's (the q tests' equality) */
    dy = (s16)rnd(-20, 20);
    dz = pct(30) ? 0 : (s16)rnd(-20, 20);
    hit_found = !pct(8);
    in.found = hit_found;
    in.hit.pos[0] = (s16)(vx + dx);
    in.hit.pos[1] = (s16)(vy + dy);
    in.hit.pos[2] = (s16)(vz + dz);
    in.hit.pos[3] = ang;
    in.hit.type = (u16)type;
    in.hit.param = par;
    /* the scene: one record, one box, one part */
    s.orgx = (u8)(61 + rng() % 3);
    s.orgz = (u8)(61 + rng() % 3);
    for (i = 0; i < TS_W * TS_H; i++)
        s.tile[i] = 1;
    {
        TsRec *q = &s.rec[1];
        TsBox *x;
        s16 ox = (s16)rnd(-200, 200), oy = (s16)rnd(-200, 200), oz = (s16)rnd(-200, 200);
        s16 shift = hit_found ? 0 : 400;

        q->org[0] = (u16)ox;
        q->org[1] = (u16)oy;
        q->org[2] = (u16)oz;
        q->flags = 0; /* the +8 list */
        q->hi = 0x80;
        q->l8.nbox = 1;
        x = &q->l8.box[0];
        x->x0 = (u16)(in.hit.pos[0] - ox - 64 + shift);
        x->x1 = (u16)(in.hit.pos[0] - ox + 64 + shift);
        x->z0 = (u16)(in.hit.pos[2] - oz - 64);
        x->z1 = (u16)(in.hit.pos[2] - oz + 64);
        x->cnt = 1;
        x->part[0].y0 = (u16)(in.hit.pos[1] - oy - 32);
        x->part[0].y1 = (u16)(in.hit.pos[1] - oy + 32);
        x->part[0].type = (u16)((type << 8) | (rng() % 8));
        x->part[0].param = par;
        s.table[0] = PS1_FN_ADDR(func_8004E304);
    }
    ts_write(&s);
    /* the entries */
    ent = ps1ram + ENT;
    memset(ent, 0, 0x200);
    nent = (int)(rng() % 5);
    match_at = nent > 0 ? (pct(50) ? 0 : (int)(rng() % (u32)nent)) : -1;
    for (i = 0; i < nent; i++) {
        u8 *e = ent + 0x18 * i;
        u16 fl;

        do {
            fl = (u16)rng();
        } while (fl == 0xFFFF);
        p16(e, 0, fl);
        p16(e, 2, rng() % 5);
        p16(e, 4, rng());
        e[6] = (u8)rng();
        e[7] = (u8)rng();
        for (k = 0; k < 4; k++) {
            p16(e, 8 + 2u * (u32)k, rng());
            p16(e, 0x10 + 2u * (u32)k, rng());
        }
        if (i == match_at || pct(25)) {
            p16(e, 8, (u16)in.hit.pos[0]);
            p16(e, 10, (u16)in.hit.pos[1]);
            p16(e, 12, (u16)in.hit.pos[2]);
            if (i != match_at && pct(60)) /* near-misses in one coordinate */
                p16(e, 8 + 2u * (rng() % 3), g16(e, 8 + 2u * (rng() % 3)) + 1);
            {
                static const s16 da[] = {0, 0, 0x200, -0x200, 0x400, -0x400, 0x401, -0x401, 0x1FF, -0x1FF, 0x201, -0x201, 0x3FF, 0x600, 0x7FF, -0x7FF, 0x800, 0x1000, 0xC00, -0xC00};
                p16(e, 14, (u16)(ang - da[rng() % (sizeof(da) / sizeof(da[0]))]));
            }
        }
    }
    p16(ent, 0x18u * (u32)nent, 0xFFFF);
    p32(g_scratch, 0x50, PS1_KSEG0_BASE + ENT);
    /* sound tables */
    {
        u8 *id = ps1ram + IDTAB;

        for (k = 0; k < 0x120; k++)
            p16(id, 2u * (u32)k, k == 0 ? rng() % 248 : pct(40) ? (u32)(0x10000 - 1 - (int)(rng() % 8)) : rng() % 248);
        for (k = 0; k < 256; k++)
            p32((u8 *)D_800893BC, 4u * (u32)k, PS1_KSEG0_BASE + IDTAB);
        for (k = 0; k < 248; k++) {
            p32(Cd_file_table, 12u * (u32)k, rng() & 0xFFFFF);
            p32(Cd_file_table, 12u * (u32)k + 4, rng());
            p32(Cd_file_table, 12u * (u32)k + 8, rng());
        }
        in.idtab = id;
        in.ftab = (u8 *)Cd_file_table;
        {
            s32 id0 = g16s(id, 0);
            u32 sel = rng() % 3;

            p16(D_800C1B78, 0, sel == 0 ? (u32)id0 : rng() % 248);
            p16(D_800C1B7A, 0, rng() % 248);
        }
        in.h1b78 = (u16)g16(D_800C1B78, 0);
        in.h1b7a = (u16)g16(D_800C1B7A, 0);
    }
    /* the globals */
    for (k = 0; k < 0x100; k++)
        D_800BE378[k] = (u8)rng();
    for (k = 0; k < 0x80; k++)
        D_8008AA44[k] = (u8)rng();
    memcpy(in.tab, D_8008AA44, 0x80);
    D_800C1B10[0] = pct(50) ? 3 : (u8)rnd(0, 6);
    D_800C1B62[0] = pct(50) ? 0 : (u8)(1 + rng() % 5);
    p16(D_800B521E, 0, pct(25) ? (u32)(0x10000 - 1 - (int)(rng() % 9)) : rng() % 100);
    Game_stage[0] = pct(30) ? 0xE : (u8)rnd(0, 20);
    for (k = 0; k < 0x100; k++)
        D_800C4C48[k] = (u8)rng();
    for (k = 0; k < 0x20; k++)
        D_800C3558[k] = (u8)rng();
    for (k = 0; k < 0x10; k++)
        D_800987B0[k] = (u8)rng();
    p32(D_800C1C84, 0, rng());
    p16(D_800C1C8A, 0, rng());
    memset(Cd_request_queue, 0, 0x20);
    Cd_request_tail = PS1_A(Cd_request_queue);
    in.qaddr = PS1_A(Cd_request_queue);
    in.b1e0 = D_800C1B10[0];
    in.b62 = D_800C1B62[0];
    in.h521e = (s16)g16s(D_800B521E, 0);
    in.stage = (u8)Game_stage[0];
    in.ent = PS1_KSEG0_BASE + ENT;
    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    load_img(&want);
    {
        u8 rec_before_ent[0x200];

        memcpy(rec_before_ent, ent, 0x200);
        {
            u16 ret;
            u32 want_ret;

            want_ret = model(&want, &in);
            ret = func_80050C2C(rec);
            load_img(&got);
            if (ret != (u16)want_ret)
                fprintf(stderr, "func_80050C2C case %u: type 0x%X par 0x%X: result %u want %u\n", n_cases, (unsigned)type, par, ret, want_ret);
            FT_CHECK(ret == (u16)want_ret);
            d = diff_img(&got, &want);
            if (d != NULL)
                fprintf(stderr, "func_80050C2C case %u: type 0x%X par 0x%X: %s differs\n", n_cases, (unsigned)type, par, d);
            FT_CHECK(d == NULL);
            FT_CHECK(memcmp(rec_before_ent, ent, 0x200) == 0);
            FT_CHECK(memcmp(area_before, ps1ram + TS_AREA, TS_AREA_LEN) == 0);
            n_cases++;
            n_ret0 += want_ret == 0;
            n_nonzero += want_ret != 0;
        }
    }
}

void functest_func_80050C2C(void) {
    int i;
    unsigned miss = 0;

    pc_r4_install(&r4_t);
    keep(D_80092348, sizeof(s16) * 1025);
    keep(g_scratch + SP_LO, SP_LEN);
    keep(g_scratch + 0x50, 4);
    keep(ps1ram + TS_AREA, TS_AREA_LEN);
    keep(ps1ram + REC, REC_LEN);
    keep(D_800C3558, 0x20);
    keep(D_800987B0, 0x10);
    keep(D_800BE378, 0x100);
    keep(D_800C1C84, 4);
    keep(D_800C1C8A, 2);
    keep(Cd_request_queue, 0x20);
    keep(&Cd_request_tail, 4);
    keep(D_800C4C48, 0x100);
    keep(D_800893BC, 0x400);
    keep(Cd_file_table, 12 * 248);
    keep(D_8008AA44, 0x80);
    keep(D_8008AA24, 32);
    keep(D_800C1B10, 1);
    keep(D_800C1B62, 1);
    keep(D_800C1B78, 2);
    keep(D_800C1B7A, 2);
    keep(D_800B521E, 2);
    keep(Game_stage, 1);
    for (i = 0; i < PR_N; i++)
        keep(pool_reg[i].base, pool_reg[i].len);
    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (i = 0; i < 20000; i++)
        run_case();
    for (i = 0; i < NPATH; i++)
        if (path_name[i] != NULL && path[i] == 0) {
            fprintf(stderr, "func_80050C2C: path %d (%s) was not reached\n", i, path_name[i]);
            miss++;
        }
    FT_CHECK(miss == 0);
    FT_CHECK(n_ret0 > 100 && n_nonzero > 1000);
    restore_all();
    pc_r4_install(NULL);
}
