/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, request fields, flag numbers and expected byte values of the truth
 * table (written from the asm's description, no bytes read from the disc or the EXE). */
/* Equivalence test of the FAKEMATCH(F1) `Stage_trigger_test` (src/main/game_800485E4.c): the actor record's trigger test. Its callees run for real: Map_trigger_lookup
 * (the trigger lookup, tested by Map_trigger_lookup.c), Stage_trigger_actor_can_use (the gate), Stage_trigger_check_locked, Stage_trigger_request_scene, Player_post_request, Sce_flag_test/DA8C (the scene flags),
 * Scene_start_transition, Stage_queue_sound_file with Cd_enqueue_7_file/Cd_enqueue_7, Pool_apply_flags (on live pools, with Pool_apply_hold_flags) and the libgte HLE. The expectation comes from the
 * original asm of Stage_trigger_test and its small callees (their .s files in the matching build's split), read instruction by instruction, record R:
 *
 *   - Map_trigger_lookup(R, word R+0x78, &hit) returns 0: the result is 0. Else, when the high nibble of byte R+1 is clear the gate argument is R and a nonzero
 *     signed byte R+0xBD ends the call with 0; with the nibble set the gate argument is 0. The result of all later paths is the hit's type (a halfword);
 *   - Stage_trigger_actor_can_use(g): 0 for g = 0; else 1 exactly when the word g+0x184 is 0, the byte g+9 is 0, 1 or 4 (unsigned), the halfwords g+0x136 and g+0x11E
 *     share a bit and neither byte g+0x174 & 0xC0 nor byte g+0x177 is set;
 *   - the type is dispatched through the asm's 100-entry jump table (types 1..0x64; anything else does nothing). Its groups, from the table's words:
 *     1; 2, 4, 5, 6; 3; 8; 0x10; the "call" group 0x20..0x27, 0x2A, 0x2B, 0x30..0x37, 0x39, 0x3A, 0x3C..0x3F, 0x40..0x43, 0x45..0x49, 0x55; 0x2C, 0x2D; 0x2F;
 *     0x38; 0x3B; 0x44; 0x50; 0x52; 0x53; 0x54; 0x56; 0x60; 0x61..0x64; the rest of 1..0x64 only returns. Type 1 needs the gate argument (else it returns); the
 *     others call Stage_trigger_actor_can_use(g) and return when it says 0 (0x10 does not call it);
 *   - the stage's entry list is at the address in the scratchpad word 0x50: 0x18-byte entries (halfwords flags, kind, h4, bytes 6 and 7, then halfwords x y z
 *     angle at +8 and the same four at +0x10), the first with flags -1 ends it. "Matching" compares the hit's x, y, z halfwords with the entry's at +8..+0xC
 *     (type 3, 2/4/5/6 also the angle: (hit angle - entry angle + 0x200) & 0xFFF below 0x401 for 2/4/5/6; the bit 0x400 of that sum clear for 3);
 *   - type 1, first matching entry: the request record Stage_request gets byte +0x14 = -1, halfwords dst x = entry dst x + (R+0x14, a halfword) - entry x, dst
 *     y = halfword R+0x16, dst z = entry dst z + halfword R+0x18 - entry z (16-bit), +0x12 = halfword R+0x56, bytes +0x16 = entry byte 6, +0x15 = 0,
 *     +0x17 = entry byte 7; the result is 1's type with no more calls;
 *   - types 2/4/5/6: the first matching entry; Stage_trigger_check_locked nonzero ends, else Stage_trigger_request_scene nonzero ends, else the "request" tail (below); type 8: the
 *     same without Stage_trigger_request_scene; the request tail: byte +0x14 = 2, halfwords +8..+0xE = the entry's dst x y z angle, +0x12 = the entry's dst angle, +0x16 =
 *     entry byte 6, +0x15 = 0, +0x19 = 0x15, +0x18 = 2, +0x17 = entry byte 7, then Stage_queue_sound_file;
 *   - type 3: entries are scanned in order: not matching in x/y/z or the angle test: next; then q = ((hit angle + 0x200) / 1024) & 3 (division toward
 *     zero): q 0 skips the entry when the halfword R+0x18 is below the hit's z, q 1 when R+0x14 is below the hit's x, q 2 when the hit's z is below R+0x18,
 *     q 3 when the hit's x is below R+0x14; then Stage_trigger_check_locked nonzero ends; the entry's flags bit 15 clear: flag 0x7B1 is set and it ends; else the
 *     request record gets the hit x y z angle at +0, the entry's dst x y z angle at +8, +0x10 = the entry's angle, +0x12 = the entry's dst angle, +0x16 and +0x17
 *     the entry's bytes 6 and 7, +0x19 = 0xA, +0x15 = 0, +0x18 = 2, then Pool_apply_flags(0x56, 5) (the pool table below), flag 0x7B0, Stage_queue_sound_file;
 *   - 0x10: when byte R+0x74 is 0 and flag 0x60F is set: halfword R+0x14 += 8 and word R+0x1C += 0x80000;
 *   - the call group: Player_post_request(0, a1, 0, a3), a1 = 0 (0x10 for 0x60..0x64), a3 = byte table[type] + (param & 0xF) for the group and 0x61..0x64
 *     (the table at 0x8008AA58), the table at 0x8008AA6C / AA44 / AA60 / AA68 / AA50 / AA70 indexed by param & 0xF for 0x2C-D / 0x2F / 0x38 / 0x3B / 0x44 / 0x60;
 *   - 0x50: param low byte 0: call with a3 = 6; else Game_stage 0xE: flag 0x608 is set when flag 0x1E is clear; any other stage: flag 0x605 when flag 0x27 is
 *     clear. 0x52: low byte 0: when flag 0x44 is clear call with a3 = 0xC; else when flag 0x49 is clear call with a3 = 0x11. 0x53: needs the low byte 0 (else
 *     returns): flag 0x56 clear: D_800C1C8A |= 0x40, else call with a3 = 1. 0x54: D_800C1C84 |= 1 << (param & 0x1F). 0x56: low byte 0: call with a3 = 0x1C;
 *   - Player_post_request with the byte at Game_work (D_800C1B10) equal to 3 writes the record at 0x800987B0: byte 0 = 1, byte 1 = a1, halfword +2 = 2 when a1 & 2
 *     else 0, bytes +4 = a2, +5 = a3, halfword +6 = 0, word +8 = a0; flags: byte n >> 3, mask 0x80 >> (n & 7); Stage_trigger_check_locked(e): 0 when flag 0x7E0 and
 *     flag (e.flags & 0x1F | 0x7E0) are both clear, else 1 at once when flag 0x7C0 or (e.flags & 0x1F | 0x7C0) is set, else Player_post_request(0, 0, 0, e.h4) and 1;
 *     Stage_trigger_request_scene(e): kind 1: byte D_800C1B62 zero and flag 0x2C set: scene 0x1B; kind 2: flag 0x28 clear: set it, scene 0x18; kind 3: flag 0x29 clear: set
 *     it, scene 0x27; (each returns 1 after Scene_start_transition(scene)); else 0; Scene_start_transition(s) (when the halfword Player_life is not negative) sets byte 0 of D_800C4C48 to
 *     1, byte +1 = s, bytes +8..+0xB = 0, words +4, +0xC, +0x10, +0x14, +0x18, +0x1C, +0xA4 = 0 and the words +0x24..+0x60 = 0;
 *     Stage_queue_sound_file (the sound file of the request): the table at Stage_sound_banks[byte Stage_request_stage] (an s16 array), id = its first entry; when the halfword Stage_loaded_sound_bank
 *     equals id the id becomes entry [byte Stage_request_entry + 1] and nothing is queued when it is negative or equals the halfword Stage_loaded_sound_entry; else (or after that) the
 *     request queue gets a kind 7 request with the file's LBA at +8 (the queue is empty: the tail advances one 16-byte record).
 *
 * Two expectations: `model()`, one per random case, from this description (not the C); and the truth table `fixtures` below (131 predetermined rows with
 * literal request fields, queue words, flag bits, record bytes and pool records, run first by `run_fixtures`), which does not use `model()`. The scene (`trigscene.h`) is one record with one box and one part: the hit's type
 * is the part's high byte, its parameter the part's last halfword, its position the box's and part's centre; all 256 cells carry tile 1. Varied per case:
 * the record's gate fields, the type (every value 1..0xFF, the jump-table ones more often), the parameter (bit 15 clear: a set bit makes the probe the
 * moved point, which Map_trigger_lookup.c covers), the entry list (0..4 entries, matching in all or all but one coordinate, any angle difference including
 * +-0x200, +-0x400, +-0x401, a matching entry second), the entries' flags, kinds and bytes, every scene flag bit (random bytes), Game_work's byte (3 or not), D_800C1B62,
 * Player_life, Game_stage (0xE or not), the three tables the call group reads, the sound file tables. Compared after the call: the result, the request record
 * Stage_request (0x1A bytes), the 0x10 bytes at 0x800987B0, the 0x100 flag bytes, D_800C1C84 and D_800C1C8A, the 0x200 bytes of the record, the first two request queue
 * records and the tail, 0x100 bytes of D_800C4C48; the scene and the entry list are only read.
 * The pools: Pool_apply_flags(0x56, 5) runs on live records (the table above `m_pool_call`, read from the asm of Pool_apply_flags and Pool_apply_hold_flags: the five masks
 * 0x2/0x4/0x10/0x40 selected, 0x1/0x8/0x20/0x80/0x100 not, flags 5 = toggle bits 0 and 1 of byte +6); every region and occupancy word is compared after the call.
 * Not observed: the quadrant `q` division by 1024 for the angles the generator draws only, and whether the stage path reaches the rarely taken types (0x10, 0x50,
 * 0x52, 0x53, 0x54, 0x56, 0x60, 0x61..0x64) is not measured here.
 * Hand mutations of the C under test that this test fails (a scratch copy of game_800485E4.c each, never the expectation): the angle window `< 0x401` as
 * `<= 0x401`; type 3's `& 0x400` as `& 0x200`; each of the four `q` skips `<` as `<=`; the quadrant `/ 1024` as `>> 10`; the request bytes +0x19 (0xA), +0x14 (2),
 * +0x10 (the entry's angle), +0x12 (record angle at +0x58), type 1's dst z (entry y for z); flag 0x7B1 as 0x7B2; 0x10's `+= 8` as `+= 9` and `+= 0x80000` as
 * `+= 0x8000`; the call group's `par & 0xF` as `& 0x7`, a1 0x10 as 0x11, the 0x2C table index, 0x60's table value + 1; 0x50's `par & 0xFF` as `par & 0xF`,
 * Game_stage 0xE as 0xF, flags 0x1E/0x27 neighbours and the flag it sets (0x608/0x605); 0x52's flags 0x44/0x49; 0x53's flag 0x56 and the |= 0x40; 0x54's `& 0x1F` as
 * `& 0xF`; 0x56's a3; `||` as `&&` between Stage_trigger_check_locked and Stage_trigger_request_scene; the entry's flags bit 15 as bit 14; type 1's gate test removed; case 8's z compare
 * turned into `!=`; the +0xBD test as `> 0`; the high-nibble test as `& 0xE0`. 47 further mutations (the angle window, each `q` skip, request bytes, flag numbers, table masks and values, the gate tests, ...) were run against the final test: all fail, 45 of them
 * also a fixture row each (the other two by the random cases only before their rows were moved to a distinguishing nibble). The pool call's mask as 0x57, 0x5E, 0x16, 0x46, 0x36, 0x52, 0x100 and its flags as 4, 1, 7, 0xD, 0x85, and the call removed: all fail (the former survivor 0x57 included). */
#include "functest.h"
#include "gauge.h"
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
u16 Stage_trigger_test(u8 *rec);
s32 Map_clip_box(s16 *box, s32 arg1);

extern u8 Stage_request[], D_800987B0[], Sce_flag[], D_800C1C84[], D_800C1C8A[], D_800C4C48[], Cd_request_queue[], Cd_file_table[], Stage_sound_banks[];
extern u8 D_8008AA44[], D_800C1B10[], D_800C1B62[], Stage_loaded_sound_bank[], Stage_loaded_sound_entry[], Game_stage[];
extern u32 Cd_request_tail;
extern u8 Pool_class20_in_use[], Pool_class40_in_use[], Pool_class60_in_use[], Pool_class80_in_use[], Pool_class60_records[];
extern u8 Player_work[], D_8009F108[], Pool_class40_records[], Pool_child_effect_records[], Pool_class80_records[], Pool_classC0_records[], Pool_classE0_records[], D_800BBA90[];
extern u8 Pool_player_in_use[], Pool_child_effect_in_use[], Pool_classE0_in_use[];
extern u32 Pool_classC0_in_use[]; /* u32 as in the other pool fixtures (one declaration per global) */

/* The actor pools Pool_apply_flags walks and the words that say which of their records are live, all kept in the compared image so that the call
 * Pool_apply_flags(0x56, 5) of type 3's request is observed on live records: every region is filled with random bytes and random occupancy words, and the
 * expectation is built from this table (not from the C): the mask 0x56 selects the pools 0x2 (D_8009F108), 0x4 (Pool_class40_records), 0x10 (Pool_class60_records) and 0x40
 * (the records of Pool_class80_records whose byte +2 is below 0x80); with the flags 5 (bit 7 clear) a live selected record has its byte +6 XORed with 3 (bit 0 and
 * bit 1 toggled), everything else stays as it was. A record is live when bit 31 - n of the pool's occupancy word is set; the Pool_class60_records records are also
 * live while their byte 0 has bit 0 or 1 set; Pool_class80_records's 64 records use two words, 32 each. */
typedef struct {
    u8 *base;
    u32 len;
} PoolRegion;
enum { PR_PLAYERS, PR_9F108, PR_C3580, PR_BFB20, PR_9CF88, PR_A3B40, PR_A2D08, PR_BF118, PR_BBA90, PR_W_888C, PR_W_87E8, PR_W_8B20, PR_W_89F0, PR_W_87CC,
       PR_W_8838, PR_W_87EC, PR_W_89CC, PR_N };
static const PoolRegion pool_reg[PR_N] = {
    [PR_PLAYERS] = {Player_work, 2 * 0x5F4}, [PR_9F108] = {D_8009F108, 0x10 * 0x3C0}, [PR_C3580] = {Pool_class40_records, 4 * 0x5A4}, [PR_BFB20] = {Pool_child_effect_records, 0x10 * 0x10C},
    [PR_9CF88] = {Pool_class60_records, 0x20 * 0x10C}, [PR_A3B40] = {Pool_class80_records, 0x40 * 0x48}, [PR_A2D08] = {Pool_classC0_records, 0x10 * 0x24}, [PR_BF118] = {Pool_classE0_records, 0x20 * 0x50},
    [PR_BBA90] = {D_800BBA90, 0xB * 0x38}, [PR_W_888C] = {Pool_player_in_use, 4}, [PR_W_87E8] = {Pool_class20_in_use, 4}, [PR_W_8B20] = {Pool_class40_in_use, 4}, [PR_W_89F0] = {Pool_child_effect_in_use, 4},
    [PR_W_87CC] = {Pool_class60_in_use, 4}, [PR_W_8838] = {Pool_class80_in_use, 8}, [PR_W_87EC] = {(u8 *)Pool_classC0_in_use, 4}, [PR_W_89CC] = {Pool_classE0_in_use, 4},
};
#define POOL_TOTAL (2 * 0x5F4 + 0x3C00 + 0x1690 + 0x10C0 + 0x2180 + 0x1200 + 0x240 + 0xA00 + 0x268 + 4 * 6 + 8 + 4)


#define REC 0x00123000u
#define REC_LEN 0x200u
#define ENT 0x00156000u    /* the entry list in the scene's area */
#define IDTAB 0x00156800u  /* the sound id table: 0x120 halfwords */
#define SP_LO 0x30u
#define SP_LEN 0x110u

static const Ps1FnEntry r4_e[] = {{PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box}};
static const char *const r4_n[] = {"Map_clip_box"};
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

    memcpy(m->req, Stage_request, sizeof(m->req));
    memcpy(m->q7b0, D_800987B0, sizeof(m->q7b0));
    memcpy(m->fl, Sce_flag, sizeof(m->fl));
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
        return "Stage_request";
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
    Hit hit;          /* what Map_trigger_lookup will return, when found */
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

/* Pool_apply_flags(0x56, 5) on the image: the table above, one pool at a time. */
static void m_pool_call(Img *m) {
    static const struct {
        int region, bits, bank; /* the pool, the occupancy word's region, the word (0/1) of the two-word pool */
        u32 count, stride;
        int selected;           /* mask 0x56 picks it */
        int byte0_live;         /* also live while byte 0 has bit 0 or 1 set */
        int split;              /* Pool_class80_records only: 1 the records with byte +2 below 0x80 (pool 0x40), 2 those at 0x80 or above (pool 0x20) */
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

/* Stage_queue_sound_file: the request's sound file */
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
    /* the actor pools (first: Player_life lies in the players' pool, so the globals are set after): random records, and occupancy words that are random, empty or full (most records of a random word are live) */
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
    if (pct(70)) { /* a record that passes the gate (Stage_trigger_actor_can_use) */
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
        s.table[0] = PS1_FN_ADDR(Map_clip_box);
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
            p32((u8 *)Stage_sound_banks, 4u * (u32)k, PS1_KSEG0_BASE + IDTAB);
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

            p16(Stage_loaded_sound_bank, 0, sel == 0 ? (u32)id0 : rng() % 248);
            p16(Stage_loaded_sound_entry, 0, rng() % 248);
        }
        in.h1b78 = (u16)g16(Stage_loaded_sound_bank, 0);
        in.h1b7a = (u16)g16(Stage_loaded_sound_entry, 0);
    }
    /* the globals */
    for (k = 0; k < 0x100; k++)
        Sce_flag[k] = (u8)rng();
    for (k = 0; k < 0x80; k++)
        D_8008AA44[k] = (u8)rng();
    memcpy(in.tab, D_8008AA44, 0x80);
    D_800C1B10[0] = pct(50) ? 3 : (u8)rnd(0, 6);
    D_800C1B62[0] = pct(50) ? 0 : (u8)(1 + rng() % 5);
    p16((u8 *)Player_life, 0, pct(25) ? (u32)(0x10000 - 1 - (int)(rng() % 9)) : rng() % 100);
    Game_stage[0] = pct(30) ? 0xE : (u8)rnd(0, 20);
    for (k = 0; k < 0x100; k++)
        D_800C4C48[k] = (u8)rng();
    for (k = 0; k < 0x20; k++)
        Stage_request[k] = (u8)rng();
    for (k = 0; k < 0x10; k++)
        D_800987B0[k] = (u8)rng();
    p32(D_800C1C84, 0, rng());
    p16(D_800C1C8A, 0, rng());
    memset(Cd_request_queue, 0, 0x20);
    Cd_request_tail = PS1_A(Cd_request_queue);
    in.qaddr = PS1_A(Cd_request_queue);
    in.b1e0 = D_800C1B10[0];
    in.b62 = D_800C1B62[0];
    in.h521e = (s16)g16s((u8 *)Player_life, 0);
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
            ret = Stage_trigger_test(rec);
            load_img(&got);
            if (ret != (u16)want_ret)
                fprintf(stderr, "Stage_trigger_test case %u: type 0x%X par 0x%X: result %u want %u\n", n_cases, (unsigned)type, par, ret, want_ret);
            FT_CHECK(ret == (u16)want_ret);
            d = diff_img(&got, &want);
            if (d != NULL)
                fprintf(stderr, "Stage_trigger_test case %u: type 0x%X par 0x%X: %s differs\n", n_cases, (unsigned)type, par, d);
            FT_CHECK(d == NULL);
            FT_CHECK(memcmp(rec_before_ent, ent, 0x200) == 0);
            FT_CHECK(memcmp(area_before, ps1ram + TS_AREA, TS_AREA_LEN) == 0);
            n_cases++;
            n_ret0 += want_ret == 0;
            n_nonzero += want_ret != 0;
        }
    }
}

/* The truth table: predetermined fixtures, a second expectation written from the asm's description above and independent of `model()`: each row builds a
 * fixed state (below) and lists the request fields, queue words, flag bits and record bytes the call must change as literals, and everything else must stay as
 * the baseline left it.
 *
 * Baseline of every row: the record R is zero except the gate fields (halfwords +0x11E and +0x136 = 4), the position (+0x14, +0x16, +0x18 = the hit's position
 * 0x800, 0x10, 0x900 plus the row's `rd`), the word +0x1C = 0x00100000 and the angle +0x56 (default 0x400); the hit is the scene's (type, param) at that position;
 * the request record Stage_request is 0xC3 in all 0x20 bytes, the 0x10 bytes at 0x800987B0 are 0xB7, the flag bytes zero (plus the row's flags), D_800C1C84 =
 * 0x04030201, D_800C1C8A = 0x0B0A, the scene record D_800C4C48 0xA5, Player_life = 5, D_800C1B62 = 0, the table D_8008AA44.. byte i = (7 i + 3) & 0xFF,
 * the request queue empty, the sound id table {5, -1, 7, 8, 0...} behind every Stage_sound_banks slot, the file table's first word of file n = 0x2000 + 3 n, the loaded
 * bank Stage_loaded_sound_bank = 9 and Stage_loaded_sound_entry = 0, and the pools: every record zero except byte +6 = 5 on the records named in `fx_pools`, with the occupancy words
 * below. A `scene` row starts that scene (Scene_start_transition): byte 0 = 1, byte 1 = the scene, zeros at +4..+0x1F, +0x24..+0x63 and +0xA4..+0xA7. A `qadv` row
 * queues one kind 7 request (the row's FR_CDQ words) and advances the queue tail by 16. A `pool` row is Pool_apply_flags(0x56, 5) on the pools: the live records of
 * the four selected pools get byte +6 XOR 3 (5 -> 6): D_8009F108 records 0 and 2, Pool_class40_records record 1, Pool_class60_records records 5 (byte 0 bit 0) and 6 (the word), the
 * Pool_class80_records records 0 and 32 (byte +2 = 0x10, live); the live records of the unselected pools (the players', Pool_child_effect_records, Pool_class80_records records 31 and 63 with byte +2
 * = 0x90, Pool_classC0_records, Pool_classE0_records, the title record) and the dead ones stay at 5. */
enum { FR_NONE, FR_REQ, FR_Q7, FR_FL, FR_C84, FR_C8A, FR_REC, FR_CDQ };
typedef struct {
    u8 region;
    u16 off;
    u8 size;
    u32 val; /* FR_FL: the bits OR-ed in (a flag set); the others: the value stored, little-endian, `size` bytes */
} FxEff;
typedef struct {
    u16 fl;
    s16 kind, h4;
    u8 b6, b7;
    s16 pos[4], dst[4];
} FxEnt;
typedef struct {
    const char *name;
    u16 type, par;
    int nent;
    FxEnt ent[3];
    s16 rd[3];
    s16 ang;
    u8 rec1, rec9, recbd, rec74, b1e0, stage;
    s16 b1b78, b1b7a;
    int nflags;
    u16 flags[4];
    u16 ret;
    u8 scene;
    int qadv, pool, notfound;
    FxEff eff[28];
} Fx;

static const Fx fixtures[] = {
    {.name = "514FC finds nothing", .type = 0x1, .ret = 0x0, .notfound = 1},
    {.name = "gate: +0xBD nonzero", .type = 0x2, .nent = 1, .ent = {{0x8005, 0, 0, 0x61, 0x72, {2048, 16, 2304, 1024}, {4660, 32, 9029, 768}}}, .recbd = 0x1, .ret = 0x0},
    {.name = "gate: +0xBD = 0x80 (signed byte)", .type = 0x2, .nent = 1, .ent = {{0x8005, 0, 0, 0x61, 0x72, {2048, 16, 2304, 1024}, {4660, 32, 9029, 768}}}, .recbd = 0x80, .ret = 0x0},
    {.name = "type 1: matching entry", .type = 0x1, .nent = 1, .ent = {{0x0, 0, 0, 0x61, 0x72, {2048, 16, 2304, 0}, {4660, 32, 9029, 768}}}, .rd = {16, 4, 16}, .ret = 0x1, .eff = {{FR_REQ, 0x14, 1, 0xFF}, {FR_REQ, 0x8, 2, 0x1244}, {FR_REQ, 0xA, 2, 0x14}, {FR_REQ, 0xC, 2, 0x2355}, {FR_REQ, 0x12, 2, 0x400}, {FR_REQ, 0x16, 1, 0x61}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x17, 1, 0x72}}},
    {.name = "type 1: gate skipped (+1 high nibble): no request", .type = 0x1, .nent = 1, .ent = {{0x0, 0, 0, 0x61, 0x72, {2048, 16, 2304, 0}, {4660, 32, 9029, 768}}}, .rec1 = 0x10, .ret = 0x1},
    {.name = "type 1: entry differs in z", .type = 0x1, .nent = 1, .ent = {{0x0, 0, 0, 0x61, 0x72, {2048, 16, 2305, 0}, {4660, 32, 9029, 768}}}, .ret = 0x1},
    {.name = "type 1: entry differs in y", .type = 0x1, .nent = 1, .ent = {{0x0, 0, 0, 0x61, 0x72, {2048, 17, 2304, 0}, {4660, 32, 9029, 768}}}, .ret = 0x1},
    {.name = "type 1: entry differs in x", .type = 0x1, .nent = 1, .ent = {{0x0, 0, 0, 0x61, 0x72, {2049, 16, 2304, 0}, {4660, 32, 9029, 768}}}, .ret = 0x1},
    {.name = "type 1: 16-bit wrap of dst x and z", .type = 0x1, .nent = 1, .ent = {{0x0, 0, 0, 0xFE, 0x1, {2048, 16, 2304, 0}, {-16, 32, -8, 768}}}, .rd = {32, 0, 48}, .ret = 0x1, .eff = {{FR_REQ, 0x14, 1, 0xFF}, {FR_REQ, 0x8, 2, 0x10}, {FR_REQ, 0xA, 2, 0x10}, {FR_REQ, 0xC, 2, 0x28}, {FR_REQ, 0x12, 2, 0x400}, {FR_REQ, 0x16, 1, 0xFE}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x17, 1, 0x1}}},
    {.name = "type 2: request (angle equal), sound bank not loaded", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 4: request (angle equal), sound bank not loaded", .type = 0x4, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x4, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 5: request (angle equal), sound bank not loaded", .type = 0x5, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x5, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 6: request (angle equal), sound bank not loaded", .type = 0x6, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x6, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 2: angle window edge 0x200 accepts (sum 0x400)", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 512}, {2560, 48, 2816, 512}}}, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 2: angle 0x1FF rejects (sum 0x401)", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 511}, {2560, 48, 2816, 512}}}, .ret = 0x2},
    {.name = "type 2: angle 0x600 accepts (sum 0x000)", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1536}, {2560, 48, 2816, 512}}}, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 2: entry angle -0x9FF (sum 0xFFF) rejects", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, -2559}, {2560, 48, 2816, 512}}}, .ret = 0x2},
    {.name = "type 2: entry angle -0x200 (sum 0x800) rejects", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, -512}, {2560, 48, 2816, 512}}}, .ret = 0x2},
    {.name = "type 2: entry angle 0x1200 (sum -0xC00, 0x400 mod 0x1000) accepts", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 4608}, {2560, 48, 2816, 512}}}, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 2: first entry differs in z, second matches", .type = 0x2, .nent = 2, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2305, 1024}, {2560, 48, 2816, 512}}, {0x5, 0, 4660, 0x55, 0x66, {2048, 16, 2304, 1024}, {4369, 34, 13107, 1092}}}, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0x1111}, {FR_REQ, 0xA, 2, 0x22}, {FR_REQ, 0xC, 2, 0x3333}, {FR_REQ, 0xE, 2, 0x444}, {FR_REQ, 0x12, 2, 0x444}, {FR_REQ, 0x16, 1, 0x55}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x66}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 2: both entries match: the first wins", .type = 0x2, .nent = 2, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}, {0x5, 0, 4660, 0x55, 0x66, {2048, 16, 2304, 1024}, {4369, 34, 13107, 1092}}}, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 2: no entry matches", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2305, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x2},
    {.name = "type 2: gate fails (state 5)", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .rec9 = 0x5, .ret = 0x2},
    {.name = "type 2: gate state 4 passes", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .rec9 = 0x4, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 2: gate state 2 fails", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .rec9 = 0x2, .ret = 0x2},
    {.name = "type 2: gate skipped (+1 high nibble): not a gate pass", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .rec1 = 0x80, .ret = 0x2},
    {.name = "type 5: 800519E4 ends (flags 0x7E0 and 0x7C0)", .type = 0x5, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .nflags = 2, .flags = {0x7E0, 0x7C0}, .ret = 0x5, .eff = {{FR_FL, 0xFC, 1, 0x80}, {FR_FL, 0xF8, 1, 0x80}}},
    {.name = "type 5: 800519E4 ends (flag 0x7E0|5 and 0x7C0|5)", .type = 0x5, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .nflags = 2, .flags = {0x7E5, 0x7C5}, .ret = 0x5, .eff = {{FR_FL, 0xFC, 1, 0x4}, {FR_FL, 0xF8, 1, 0x4}}},
    {.name = "type 5: 9E4 posts (0x7E0 set, 0x7C0 clear), state 3", .type = 0x5, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .b1e0 = 0x3, .nflags = 1, .flags = {0x7E0}, .ret = 0x5, .eff = {{FR_FL, 0xFC, 1, 0x80}, {FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x34}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 6: 9E4 posts (0x7E5 set), game state 0: 63BC8 silent, the call ends", .type = 0x6, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .nflags = 1, .flags = {0x7E5}, .ret = 0x6, .eff = {{FR_FL, 0xFC, 1, 0x4}}},
    {.name = "type 4: A78 kind 2 (flag 0x28 clear) starts scene 0x18, no request", .type = 0x4, .nent = 1, .ent = {{0x5, 2, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x4, .scene = 0x18, .eff = {{FR_FL, 0x5, 1, 0x80}}},
    {.name = "type 4: A78 kind 3 starts scene 0x27", .type = 0x4, .nent = 1, .ent = {{0x5, 3, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x4, .scene = 0x27, .eff = {{FR_FL, 0x5, 1, 0x40}}},
    {.name = "type 4: A78 kind 1 (flag 0x2C set, b62 0) starts scene 0x1B", .type = 0x4, .nent = 1, .ent = {{0x5, 1, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .nflags = 1, .flags = {0x2C}, .ret = 0x4, .scene = 0x1B, .eff = {{FR_FL, 0x5, 1, 0x8}}},
    {.name = "type 4: A78 kind 2 but flag 0x28 set: the request", .type = 0x4, .nent = 1, .ent = {{0x5, 2, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .nflags = 1, .flags = {0x28}, .ret = 0x4, .qadv = 1, .eff = {{FR_FL, 0x5, 1, 0x80}, {FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 8: kind 2 ignored (no A78): the request", .type = 0x8, .nent = 1, .ent = {{0x5, 2, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .ret = 0x8, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 8: angle ignored", .type = 0x8, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 30583}, {2560, 48, 2816, 512}}}, .ret = 0x8, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 8: 9E4 ends", .type = 0x8, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x3, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .nflags = 2, .flags = {0x7E0, 0x7C0}, .ret = 0x8, .eff = {{FR_FL, 0xFC, 1, 0x80}, {FR_FL, 0xF8, 1, 0x80}}},
    {.name = "type 2: bank already loaded, entry id negative: no queue", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x0, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .b1b78 = 5, .ret = 0x2, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x0}}},
    {.name = "type 2: bank loaded, entry id equals the second id: no queue", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x1, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .b1b78 = 5, .b1b7a = 7, .ret = 0x2, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x1}}},
    {.name = "type 2: bank loaded, entry id 7: queue file 7", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x1, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .b1b78 = 5, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x1}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x2015}}},
    {.name = "type 2: bank loaded, entry id 8: queue file 8", .type = 0x2, .nent = 1, .ent = {{0x5, 0, 4660, 0x41, 0x2, {2048, 16, 2304, 1024}, {2560, 48, 2816, 512}}}, .b1b78 = 5, .b1b7a = 7, .ret = 0x2, .qadv = 1, .eff = {{FR_REQ, 0x14, 1, 0x2}, {FR_REQ, 0x8, 2, 0xA00}, {FR_REQ, 0xA, 2, 0x30}, {FR_REQ, 0xC, 2, 0xB00}, {FR_REQ, 0xE, 2, 0x200}, {FR_REQ, 0x12, 2, 0x200}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x19, 1, 0x15}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x2}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x2018}}},
    {.name = "type 3: request with the pool call and flag 0x7B0 (q1, record x above the hit's)", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .rd = {16, 0, 0}, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0x400}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0x400}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3: record x equal to the hit's (q1 does not skip)", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0x400}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0x400}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3: q1 skips (record x below the hit's)", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .rd = {-1, 0, 0}, .ret = 0x3},
    {.name = "type 3: entry flags bit 15 clear: flag 0x7B1, no request", .type = 0x3, .nent = 1, .ent = {{0x5, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .rd = {16, 0, 0}, .ret = 0x3, .eff = {{FR_FL, 0xF6, 1, 0x40}}},
    {.name = "type 3: 9E4 ends", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .rd = {16, 0, 0}, .nflags = 2, .flags = {0x7E0, 0x7C0}, .ret = 0x3, .eff = {{FR_FL, 0xFC, 1, 0x80}, {FR_FL, 0xF8, 1, 0x80}}},
    {.name = "type 3: 9E4 posts (63BC8 with h4) and ends", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .rd = {16, 0, 0}, .b1e0 = 0x3, .nflags = 1, .flags = {0x7E0}, .ret = 0x3, .eff = {{FR_FL, 0xFC, 1, 0x80}, {FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x77}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 3 q0 (angle 0x1000): record z below the hit's skips", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 4096}, {3072, 64, 3328, 768}}}, .rd = {0, 0, -1}, .ang = 4096, .ret = 0x3},
    {.name = "type 3 q0: record z equal proceeds", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 4096}, {3072, 64, 3328, 768}}}, .ang = 4096, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0x1000}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0x1000}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3 q0: record z above proceeds", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 4096}, {3072, 64, 3328, 768}}}, .rd = {0, 0, 5}, .ang = 4096, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0x1000}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0x1000}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3 q1 (angle 0x400): record x below skips", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .rd = {-1, 0, 0}, .ret = 0x3},
    {.name = "type 3 q2 (angle 0x800): record z above the hit's skips", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 2048}, {3072, 64, 3328, 768}}}, .rd = {0, 0, 1}, .ang = 2048, .ret = 0x3},
    {.name = "type 3 q2: record z equal proceeds", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 2048}, {3072, 64, 3328, 768}}}, .ang = 2048, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0x800}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0x800}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3 q3 (angle 0xC00): record x above the hit's skips", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 3072}, {3072, 64, 3328, 768}}}, .rd = {1, 0, 0}, .ang = 3072, .ret = 0x3},
    {.name = "type 3 q3: record x equal proceeds", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 3072}, {3072, 64, 3328, 768}}}, .ang = 3072, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0xC00}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0xC00}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3 q0 for the negative angle -0x300 (division toward zero): record z below skips", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, -768}, {3072, 64, 3328, 768}}}, .rd = {0, 0, -1}, .ang = -768, .ret = 0x3},
    {.name = "type 3 q0 for -0x300: record x above does not skip (q3 would)", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, -768}, {3072, 64, 3328, 768}}}, .rd = {16, 0, 0}, .ang = -768, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0xFFFFFD00}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0xFFFFFD00}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3: angle sum has bit 0x400 (entry angle -0x200 off): skipped", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 512}, {3072, 64, 3328, 768}}}, .ret = 0x3},
    {.name = "type 3: entry angle +0x200 off: sum 0 accepted", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1536}, {3072, 64, 3328, 768}}}, .rd = {16, 0, 0}, .ret = 0x3, .qadv = 1, .pool = 1, .eff = {{FR_REQ, 0x0, 2, 0x800}, {FR_REQ, 0x2, 2, 0x10}, {FR_REQ, 0x4, 2, 0x900}, {FR_REQ, 0x6, 2, 0x400}, {FR_REQ, 0x8, 2, 0xC00}, {FR_REQ, 0xA, 2, 0x40}, {FR_REQ, 0xC, 2, 0xD00}, {FR_REQ, 0xE, 2, 0x300}, {FR_REQ, 0x10, 2, 0x600}, {FR_REQ, 0x12, 2, 0x300}, {FR_REQ, 0x16, 1, 0x41}, {FR_REQ, 0x19, 1, 0xA}, {FR_REQ, 0x15, 1, 0x0}, {FR_REQ, 0x18, 1, 0x2}, {FR_REQ, 0x17, 1, 0x3}, {FR_FL, 0xF6, 1, 0x80}, {FR_CDQ, 0x0, 4, 0x7}, {FR_CDQ, 0x8, 4, 0x200F}}},
    {.name = "type 3: no matching entry", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2306, 1024}, {3072, 64, 3328, 768}}}, .ret = 0x3},
    {.name = "type 3: gate fails", .type = 0x3, .nent = 1, .ent = {{0x8005, 0, 1911, 0x41, 0x3, {2048, 16, 2304, 1024}, {3072, 64, 3328, 768}}}, .rec9 = 0x5, .ret = 0x3},
    {.name = "type 0x10: nudge (flag 0x60F set, +0x74 zero)", .type = 0x10, .nflags = 1, .flags = {0x60F}, .ret = 0x10, .eff = {{FR_FL, 0xC1, 1, 0x1}, {FR_REC, 0x14, 2, 0x808}, {FR_REC, 0x1C, 4, 0x180000}}},
    {.name = "type 0x10: +0x74 nonzero: nothing", .type = 0x10, .rec74 = 0x1, .nflags = 1, .flags = {0x60F}, .ret = 0x10, .eff = {{FR_FL, 0xC1, 1, 0x1}}},
    {.name = "type 0x10: flag 0x60F clear: nothing", .type = 0x10, .ret = 0x10},
    {.name = "type 0x10: +0x74 = 0x80 (signed nonzero): nothing", .type = 0x10, .rec74 = 0x80, .nflags = 1, .flags = {0x60F}, .ret = 0x10, .eff = {{FR_FL, 0xC1, 1, 0x1}}},
    {.name = "type 0x20: call with table[0x20] + param low nibble", .type = 0x20, .par = 0x5, .b1e0 = 0x3, .ret = 0x20, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x74}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x27: call with table[0x27] + param low nibble", .type = 0x27, .par = 0x1F, .b1e0 = 0x3, .ret = 0x27, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0xAF}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x2A: call with table[0x2A] + param low nibble", .type = 0x2A, .b1e0 = 0x3, .ret = 0x2A, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0xB5}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x2B: call with table[0x2B] + param low nibble", .type = 0x2B, .par = 0x9, .b1e0 = 0x3, .ret = 0x2B, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0xC5}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x30: call with table[0x30] + param low nibble", .type = 0x30, .par = 0x3, .b1e0 = 0x3, .ret = 0x30, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0xE2}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x37: call with table[0x37] + param low nibble", .type = 0x37, .par = 0x2, .b1e0 = 0x3, .ret = 0x37, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x12}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x39: call with table[0x39] + param low nibble", .type = 0x39, .par = 0xE, .b1e0 = 0x3, .ret = 0x39, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x2C}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x3C: call with table[0x3C] + param low nibble", .type = 0x3C, .par = 0x4, .b1e0 = 0x3, .ret = 0x3C, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x37}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x3F: call with table[0x3F] + param low nibble", .type = 0x3F, .par = 0xF, .b1e0 = 0x3, .ret = 0x3F, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x57}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x40: call with table[0x40] + param low nibble", .type = 0x40, .b1e0 = 0x3, .ret = 0x40, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x4F}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x43: call with table[0x43] + param low nibble", .type = 0x43, .par = 0x7, .b1e0 = 0x3, .ret = 0x43, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x6B}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x45: call with table[0x45] + param low nibble", .type = 0x45, .par = 0x10, .b1e0 = 0x3, .ret = 0x45, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x72}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x49: call with table[0x49] + param low nibble", .type = 0x49, .par = 0xB, .b1e0 = 0x3, .ret = 0x49, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x99}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x55: call with table[0x55] + param low nibble", .type = 0x55, .par = 0x6, .b1e0 = 0x3, .ret = 0x55, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0xE8}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x20 with game state 4: 63BC8 silent", .type = 0x20, .par = 0x1, .b1e0 = 0x4, .ret = 0x20},
    {.name = "type 0x20: gate fails: nothing", .type = 0x20, .par = 0x1, .rec9 = 0x5, .b1e0 = 0x3, .ret = 0x20},
    {.name = "type 0x20: gate skipped: nothing", .type = 0x20, .par = 0x1, .rec1 = 0x20, .b1e0 = 0x3, .ret = 0x20},
    {.name = "type 0x61: a1 0x10, table[0x14+type] + nibble", .type = 0x61, .par = 0x3, .b1e0 = 0x3, .ret = 0x61, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x10}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x39}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x62: a1 0x10, table[0x14+type] + nibble", .type = 0x62, .par = 0xF, .b1e0 = 0x3, .ret = 0x62, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x10}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x4C}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x63: a1 0x10, table[0x14+type] + nibble", .type = 0x63, .b1e0 = 0x3, .ret = 0x63, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x10}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x44}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x64: a1 0x10, table[0x14+type] + nibble", .type = 0x64, .par = 0x5, .b1e0 = 0x3, .ret = 0x64, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x10}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x50}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x2C: table at +0x28 by the low nibble", .type = 0x2C, .par = 0x13, .b1e0 = 0x3, .ret = 0x2C, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x30}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x2D: table at +0x28 by the low nibble", .type = 0x2D, .par = 0x1A, .b1e0 = 0x3, .ret = 0x2D, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x61}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x2F: table at +0x0 by the low nibble", .type = 0x2F, .par = 0x1D, .b1e0 = 0x3, .ret = 0x2F, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x5E}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x38: table at +0x1C by the low nibble", .type = 0x38, .par = 0x1B, .b1e0 = 0x3, .ret = 0x38, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x14}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x3B: table at +0x24 by the low nibble", .type = 0x3B, .par = 0x1C, .b1e0 = 0x3, .ret = 0x3B, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x53}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x44: table at +0xC by the low nibble", .type = 0x44, .par = 0x1F, .b1e0 = 0x3, .ret = 0x44, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0xC0}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x60: a1 0x10, table at +0x2C by the low nibble", .type = 0x60, .par = 0x1B, .b1e0 = 0x3, .ret = 0x60, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x10}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x84}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x50: low byte 0: call with 6", .type = 0x50, .par = 0x4100, .b1e0 = 0x3, .ret = 0x50, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x6}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x50: low byte nonzero, stage 0xE, flag 0x1E clear: flag 0x608", .type = 0x50, .par = 0x1, .stage = 0xE, .ret = 0x50, .eff = {{FR_FL, 0xC1, 1, 0x80}}},
    {.name = "type 0x50: stage 0xE, flag 0x1E set: nothing", .type = 0x50, .par = 0x1, .stage = 0xE, .nflags = 1, .flags = {0x1E}, .ret = 0x50, .eff = {{FR_FL, 0x3, 1, 0x2}}},
    {.name = "type 0x50: other stage, flag 0x27 clear: flag 0x605", .type = 0x50, .par = 0x80, .stage = 0x3, .ret = 0x50, .eff = {{FR_FL, 0xC0, 1, 0x4}}},
    {.name = "type 0x50: other stage, flag 0x27 set: nothing", .type = 0x50, .par = 0x80, .stage = 0x3, .nflags = 1, .flags = {0x27}, .ret = 0x50, .eff = {{FR_FL, 0x4, 1, 0x1}}},
    {.name = "type 0x50: stage 0xF counts as other", .type = 0x50, .par = 0x80, .stage = 0xF, .ret = 0x50, .eff = {{FR_FL, 0xC0, 1, 0x4}}},
    {.name = "type 0x52: low byte 0, flag 0x44 clear: call 0xC", .type = 0x52, .par = 0x300, .b1e0 = 0x3, .ret = 0x52, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0xC}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x52: low byte 0, flag 0x44 set: nothing", .type = 0x52, .par = 0x300, .b1e0 = 0x3, .nflags = 1, .flags = {0x44}, .ret = 0x52, .eff = {{FR_FL, 0x8, 1, 0x8}}},
    {.name = "type 0x52: low byte nonzero, flag 0x49 clear: call 0x11", .type = 0x52, .par = 0x1, .b1e0 = 0x3, .ret = 0x52, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x11}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x52: low byte nonzero, flag 0x49 set: nothing", .type = 0x52, .par = 0x1, .b1e0 = 0x3, .nflags = 1, .flags = {0x49}, .ret = 0x52, .eff = {{FR_FL, 0x9, 1, 0x40}}},
    {.name = "type 0x52: low byte nonzero, flag 0x44 set only: call 0x11", .type = 0x52, .par = 0x1, .b1e0 = 0x3, .nflags = 1, .flags = {0x44}, .ret = 0x52, .eff = {{FR_FL, 0x8, 1, 0x8}, {FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x11}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x53: low byte nonzero: nothing", .type = 0x53, .par = 0x1, .b1e0 = 0x3, .ret = 0x53},
    {.name = "type 0x53: low byte 0, flag 0x56 clear: D_800C1C8A |= 0x40", .type = 0x53, .par = 0x100, .b1e0 = 0x3, .ret = 0x53, .eff = {{FR_C8A, 0x0, 2, 0xB4A}}},
    {.name = "type 0x53: low byte 0, flag 0x56 set: call 1", .type = 0x53, .par = 0x100, .b1e0 = 0x3, .nflags = 1, .flags = {0x56}, .ret = 0x53, .eff = {{FR_FL, 0xA, 1, 0x2}, {FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x1}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x54: bit 5", .type = 0x54, .par = 0x25, .ret = 0x54, .eff = {{FR_C84, 0x0, 4, 0x4030221}}},
    {.name = "type 0x54: bit 31 (param 0x1F)", .type = 0x54, .par = 0x1F, .ret = 0x54, .eff = {{FR_C84, 0x0, 4, 0x84030201}}},
    {.name = "type 0x54: bit 0 (param 0x20: & 0x1F)", .type = 0x54, .par = 0x20, .ret = 0x54, .eff = {{FR_C84, 0x0, 4, 0x4030201}}},
    {.name = "type 0x54: gate fails: nothing", .type = 0x54, .par = 0x5, .rec9 = 0x5, .ret = 0x54},
    {.name = "type 0x56: low byte 0: call 0x1C", .type = 0x56, .par = 0x200, .b1e0 = 0x3, .ret = 0x56, .eff = {{FR_Q7, 0x0, 1, 0x1}, {FR_Q7, 0x1, 1, 0x0}, {FR_Q7, 0x2, 2, 0x0}, {FR_Q7, 0x4, 1, 0x0}, {FR_Q7, 0x5, 1, 0x1C}, {FR_Q7, 0x6, 2, 0x0}, {FR_Q7, 0x8, 4, 0x0}}},
    {.name = "type 0x56: low byte nonzero: nothing", .type = 0x56, .par = 0x201, .b1e0 = 0x3, .ret = 0x56},
    {.name = "type 0x7: nothing (returns the type)", .type = 0x7, .par = 0x3, .b1e0 = 0x3, .ret = 0x7},
    {.name = "type 0x9: nothing (returns the type)", .type = 0x9, .par = 0x3, .b1e0 = 0x3, .ret = 0x9},
    {.name = "type 0xA: nothing (returns the type)", .type = 0xA, .par = 0x3, .b1e0 = 0x3, .ret = 0xA},
    {.name = "type 0xF: nothing (returns the type)", .type = 0xF, .par = 0x3, .b1e0 = 0x3, .ret = 0xF},
    {.name = "type 0x11: nothing (returns the type)", .type = 0x11, .par = 0x3, .b1e0 = 0x3, .ret = 0x11},
    {.name = "type 0x1F: nothing (returns the type)", .type = 0x1F, .par = 0x3, .b1e0 = 0x3, .ret = 0x1F},
    {.name = "type 0x28: nothing (returns the type)", .type = 0x28, .par = 0x3, .b1e0 = 0x3, .ret = 0x28},
    {.name = "type 0x29: nothing (returns the type)", .type = 0x29, .par = 0x3, .b1e0 = 0x3, .ret = 0x29},
    {.name = "type 0x2E: nothing (returns the type)", .type = 0x2E, .par = 0x3, .b1e0 = 0x3, .ret = 0x2E},
    {.name = "type 0x4A: nothing (returns the type)", .type = 0x4A, .par = 0x3, .b1e0 = 0x3, .ret = 0x4A},
    {.name = "type 0x4F: nothing (returns the type)", .type = 0x4F, .par = 0x3, .b1e0 = 0x3, .ret = 0x4F},
    {.name = "type 0x51: nothing (returns the type)", .type = 0x51, .par = 0x3, .b1e0 = 0x3, .ret = 0x51},
    {.name = "type 0x57: nothing (returns the type)", .type = 0x57, .par = 0x3, .b1e0 = 0x3, .ret = 0x57},
    {.name = "type 0x5F: nothing (returns the type)", .type = 0x5F, .par = 0x3, .b1e0 = 0x3, .ret = 0x5F},
    {.name = "type 0x65: nothing (returns the type)", .type = 0x65, .par = 0x3, .b1e0 = 0x3, .ret = 0x65},
    {.name = "type 0x66: outside the jump table", .type = 0x66, .par = 0x3, .b1e0 = 0x3, .ret = 0x66},
    {.name = "type 0x80: outside the jump table", .type = 0x80, .par = 0x3, .b1e0 = 0x3, .ret = 0x80},
    {.name = "type 0xFF: outside the jump table", .type = 0xFF, .par = 0x3, .b1e0 = 0x3, .ret = 0xFF},
};

static void fx_put(u8 *p, u8 size, u32 v) {
    u8 k;

    for (k = 0; k < size; k++)
        p[k] = (u8)(v >> (8 * k));
}

/* the baseline pools: records zero, byte +6 = 5 on the named ones, the occupancy words */
static void fx_pools(void) {
    static const struct {
        int region;
        u32 stride, idx;
    } b6[] = {{PR_PLAYERS, 0x5F4, 0}, {PR_PLAYERS, 0x5F4, 1}, {PR_9F108, 0x3C0, 0}, {PR_9F108, 0x3C0, 1}, {PR_9F108, 0x3C0, 2}, {PR_C3580, 0x5A4, 0}, {PR_C3580, 0x5A4, 1},
              {PR_BFB20, 0x10C, 0}, {PR_BFB20, 0x10C, 1}, {PR_9CF88, 0x10C, 4}, {PR_9CF88, 0x10C, 5}, {PR_9CF88, 0x10C, 6}, {PR_A3B40, 0x48, 0}, {PR_A3B40, 0x48, 1},
              {PR_A3B40, 0x48, 31}, {PR_A3B40, 0x48, 32}, {PR_A3B40, 0x48, 63}, {PR_A2D08, 0x24, 0}, {PR_BF118, 0x50, 0}, {PR_BBA90, 0x38, 0}};
    unsigned k;
    int r;

    for (r = 0; r < PR_N; r++)
        memset(pool_reg[r].base, 0, pool_reg[r].len);
    for (k = 0; k < sizeof(b6) / sizeof(b6[0]); k++)
        pool_reg[b6[k].region].base[b6[k].stride * b6[k].idx + 6] = 5;
    p32(Pool_player_in_use, 0, (1u << 31));
    p32(Pool_class20_in_use, 0, 0xA0000000u);
    p32(Pool_class40_in_use, 0, 0x40000000u);
    p32(Pool_child_effect_in_use, 0, (1u << 31));
    p32(Pool_class60_in_use, 0, 0x02000000u);
    Pool_class60_records[5 * 0x10C] = 1;
    p32(Pool_class80_in_use, 0, (1u << 31 | 1u));
    p32(Pool_class80_in_use, 4, (1u << 31 | 1u));
    Pool_class80_records[0 * 0x48 + 2] = 0x10;
    Pool_class80_records[1 * 0x48 + 2] = 0x10;
    Pool_class80_records[31 * 0x48 + 2] = 0x90;
    Pool_class80_records[32 * 0x48 + 2] = 0x10;
    Pool_class80_records[63 * 0x48 + 2] = 0x90;
    p32((u8 *)Pool_classC0_in_use, 0, (1u << 31));
    p32(Pool_classE0_in_use, 0, (1u << 31));
    D_800BBA90[0] = 1;
}

/* the records Pool_apply_flags(0x56, 5) changes (5 -> 6) */
static void fx_pool_effect(Img *w) {
    static const struct {
        int region;
        u32 stride, idx;
    } t[] = {{PR_9F108, 0x3C0, 0}, {PR_9F108, 0x3C0, 2}, {PR_C3580, 0x5A4, 1}, {PR_9CF88, 0x10C, 5}, {PR_9CF88, 0x10C, 6}, {PR_A3B40, 0x48, 0}, {PR_A3B40, 0x48, 32}};
    unsigned k;

    for (k = 0; k < sizeof(t) / sizeof(t[0]); k++)
        w->pool[pool_off(t[k].region) + t[k].stride * t[k].idx + 6] = 6;
}

static unsigned fx_fail;

static void fx_run(const Fx *x) {
    static TsScene s;
    static Img want, got, mdl;
    static In in;
    static u8 area_before[TS_AREA_LEN];
    u8 *rec = ps1ram + REC;
    u8 *ent = ps1ram + ENT;
    u8 *id = ps1ram + IDTAB;
    u32 mret;
    const char *md;
    s16 hx = 0x800, hy = 0x10, hz = 0x900, ox = 10, oy = -5, oz = 20;
    u16 ret;
    const char *d;
    int i, k;
    unsigned e;

    /* pools first: Player_life lies in the players' pool */
    fx_pools();
    memset(rec, 0, REC_LEN);
    p16(rec, 0x11E, 4);
    p16(rec, 0x136, 4);
    p16(rec, 0x14, (u16)(hx + x->rd[0]));
    p16(rec, 0x16, (u16)(hy + x->rd[1]));
    p16(rec, 0x18, (u16)(hz + x->rd[2]));
    p32(rec, 0x1C, 0x00100000u);
    p16(rec, 0x56, (u16)(x->ang ? x->ang : 0x400));
    rec[1] = x->rec1;
    rec[9] = x->rec9;
    rec[0xBD] = x->recbd;
    rec[0x74] = x->rec74;
    /* the scene: the box and part centred on the hit */
    memset(&s, 0, sizeof(s));
    s.orgx = 62;
    s.orgz = 62;
    for (i = 0; i < TS_W * TS_H; i++)
        s.tile[i] = 1;
    {
        TsRec *q = &s.rec[1];
        TsBox *b;
        s16 shift = x->notfound ? 400 : 0;

        q->org[0] = (u16)ox;
        q->org[1] = (u16)oy;
        q->org[2] = (u16)oz;
        q->hi = 0x80;
        q->l8.nbox = 1;
        b = &q->l8.box[0];
        b->x0 = (u16)(hx - ox - 64 + shift);
        b->x1 = (u16)(hx - ox + 64 + shift);
        b->z0 = (u16)(hz - oz - 64);
        b->z1 = (u16)(hz - oz + 64);
        b->cnt = 1;
        b->part[0].y0 = (u16)(hy - oy - 32);
        b->part[0].y1 = (u16)(hy - oy + 32);
        b->part[0].type = (u16)(((u32)x->type << 8) | 3);
        b->part[0].param = x->par;
        s.table[0] = PS1_FN_ADDR(Map_clip_box);
    }
    ts_write(&s);
    memset(ent, 0, 0x200);
    for (e = 0; e < (unsigned)x->nent; e++) {
        u8 *p = ent + 0x18 * e;

        p16(p, 0, x->ent[e].fl);
        p16(p, 2, (u16)x->ent[e].kind);
        p16(p, 4, (u16)x->ent[e].h4);
        p[6] = x->ent[e].b6;
        p[7] = x->ent[e].b7;
        for (k = 0; k < 4; k++) {
            p16(p, 8 + 2u * (u32)k, (u16)x->ent[e].pos[k]);
            p16(p, 0x10 + 2u * (u32)k, (u16)x->ent[e].dst[k]);
        }
    }
    p16(ent, 0x18u * (u32)x->nent, 0xFFFF);
    p32(g_scratch, 0x50, PS1_KSEG0_BASE + ENT);
    /* the sound tables */
    memset(id, 0, 0x240);
    p16(id, 0, 5);
    p16(id, 2, 0xFFFF);
    p16(id, 4, 7);
    p16(id, 6, 8);
    for (k = 0; k < 256; k++)
        p32((u8 *)Stage_sound_banks, 4u * (u32)k, PS1_KSEG0_BASE + IDTAB);
    memset(Cd_file_table, 0, 12 * 248);
    for (k = 0; k < 248; k++)
        p32(Cd_file_table, 12u * (u32)k, 0x2000u + 3u * (u32)k);
    p16(Stage_loaded_sound_bank, 0, (u16)x->b1b78);
    p16(Stage_loaded_sound_entry, 0, (u16)x->b1b7a);
    /* the globals */
    memset(Sce_flag, 0, 0x100);
    for (k = 0; k < x->nflags; k++)
        Sce_flag[x->flags[k] >> 3] |= (u8)(0x80u >> (x->flags[k] & 7));
    for (k = 0; k < 0x80; k++)
        D_8008AA44[k] = (u8)(7 * k + 3);
    D_800C1B10[0] = x->b1e0;
    D_800C1B62[0] = 0;
    p16((u8 *)Player_life, 0, 5);
    Game_stage[0] = (s8)x->stage;
    memset(D_800C4C48, 0xA5, 0x100);
    memset(Stage_request, 0xC3, 0x20);
    memset(D_800987B0, 0xB7, 0x10);
    p32(D_800C1C84, 0, 0x04030201u);
    p16(D_800C1C8A, 0, 0x0B0A);
    memset(Cd_request_queue, 0, 0x20);
    Cd_request_tail = PS1_A(Cd_request_queue);
    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    load_img(&want);
    for (k = 0; k < 28 && x->eff[k].region != FR_NONE; k++) {
        const FxEff *f = &x->eff[k];
        u8 *dst = NULL;

        switch (f->region) {
        case FR_REQ: dst = want.req; break;
        case FR_Q7: dst = want.q7b0; break;
        case FR_FL: dst = want.fl; break;
        case FR_C84: dst = want.c84; break;
        case FR_C8A: dst = want.c8a; break;
        case FR_REC: dst = want.rec; break;
        case FR_CDQ: dst = want.cdq; break;
        }
        if (f->region == FR_FL)
            dst[f->off] |= (u8)f->val;
        else
            fx_put(dst + f->off, f->size, f->val);
    }
    if (x->scene) {
        static const struct {
            u32 from, to;
        } cleared[] = {{4, 0x20}, {0x24, 0x64}, {0xA4, 0xA8}};
        unsigned c;
        u32 j;

        want.scn[0] = 1;
        want.scn[1] = x->scene;
        for (c = 0; c < sizeof(cleared) / sizeof(cleared[0]); c++)
            for (j = cleared[c].from; j < cleared[c].to; j++)
                want.scn[j] = 0;
    }
    if (x->qadv) {
        u32 t = PS1_A(Cd_request_queue) + 16;

        memcpy(want.cdtail, &t, 4);
    }
    if (x->pool)
        fx_pool_effect(&want);
    /* the asm model on this same input (a snapshot of the state above: the request and the globals as the row set them, the hit the scene yields at the
     * baseline position): its result and its whole image must equal the literal row's, and so must the C's */
    memset(&in, 0, sizeof(in));
    in.found = !x->notfound;
    in.hit.pos[0] = hx;
    in.hit.pos[1] = hy;
    in.hit.pos[2] = hz;
    in.hit.pos[3] = (s16)(x->ang ? x->ang : 0x400);
    in.hit.type = x->type;
    in.hit.param = x->par;
    in.ent = PS1_KSEG0_BASE + ENT;
    in.b1e0 = D_800C1B10[0];
    in.b62 = D_800C1B62[0];
    in.h521e = (s16)g16s((u8 *)Player_life, 0);
    in.stage = (u8)Game_stage[0];
    in.qaddr = PS1_A(Cd_request_queue);
    memcpy(in.tab, D_8008AA44, 0x80);
    in.idtab = id;
    in.ftab = (u8 *)Cd_file_table;
    in.h1b78 = (u16)g16(Stage_loaded_sound_bank, 0);
    in.h1b7a = (u16)g16(Stage_loaded_sound_entry, 0);
    load_img(&mdl);
    mret = model(&mdl, &in);
    md = diff_img(&mdl, &want);
    if ((u16)mret != x->ret || md != NULL) {
        fprintf(stderr, "Stage_trigger_test fixture \"%s\": the asm model disagrees with the row: result 0x%X want 0x%X; %s differs\n", x->name, (unsigned)(u16)mret, x->ret,
                md != NULL ? md : "nothing");
        fx_fail++;
    }
    FT_CHECK((u16)mret == x->ret);
    FT_CHECK(md == NULL);
    ret = Stage_trigger_test(rec);
    load_img(&got);
    d = diff_img(&got, &want);
    if (ret != x->ret || d != NULL) {
        fprintf(stderr, "Stage_trigger_test fixture \"%s\": result 0x%X want 0x%X; %s differs\n", x->name, ret, x->ret, d != NULL ? d : "nothing");
        fx_fail++;
    }
    FT_CHECK(ret == x->ret);
    FT_CHECK(d == NULL);
    FT_CHECK(ret == (u16)mret);
    FT_CHECK(diff_img(&got, &mdl) == NULL);
    FT_CHECK(memcmp(area_before, ps1ram + TS_AREA, TS_AREA_LEN) == 0);
}

static void run_fixtures(void) {
    unsigned f;

    for (f = 0; f < sizeof(fixtures) / sizeof(fixtures[0]); f++)
        fx_run(&fixtures[f]);
}

void functest_Stage_trigger_test(void) {
    int i;
    unsigned miss = 0;

    pc_r4_install(&r4_t);
    keep(D_80092348, sizeof(s16) * 1025);
    keep(g_scratch + SP_LO, SP_LEN);
    keep(g_scratch + 0x50, 4);
    keep(ps1ram + TS_AREA, TS_AREA_LEN);
    keep(ps1ram + REC, REC_LEN);
    keep(Stage_request, 0x20);
    keep(D_800987B0, 0x10);
    keep(Sce_flag, 0x100);
    keep(D_800C1C84, 4);
    keep(D_800C1C8A, 2);
    keep(Cd_request_queue, 0x20);
    keep(&Cd_request_tail, 4);
    keep(D_800C4C48, 0x100);
    keep(Stage_sound_banks, 0x400);
    keep(Cd_file_table, 12 * 248);
    keep(D_8008AA44, 0x80);
    keep(Map_box_tests, 32);
    keep(D_800C1B10, 1);
    keep(D_800C1B62, 1);
    keep(Stage_loaded_sound_bank, 2);
    keep(Stage_loaded_sound_entry, 2);
    keep(Player_life, 2);
    keep(Game_stage, 1);
    for (i = 0; i < PR_N; i++)
        keep(pool_reg[i].base, pool_reg[i].len);
    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    run_fixtures();
    for (i = 0; i < 20000; i++)
        run_case();
    for (i = 0; i < NPATH; i++)
        if (path_name[i] != NULL && path[i] == 0) {
            fprintf(stderr, "Stage_trigger_test: path %d (%s) was not reached\n", i, path_name[i]);
            miss++;
        }
    FT_CHECK(miss == 0);
    FT_CHECK(n_ret0 > 100 && n_nonzero > 1000);
    restore_all();
    pc_r4_install(NULL);
}
