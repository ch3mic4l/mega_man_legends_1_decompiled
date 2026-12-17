/* --jev-foe-sel's picker (src/pc/game/jev_foe.h; m7-pcplay11, P18): on a synthetic 16-record pool, the nearest live record of the
 * selector set, and each rule that leaves a record out (its in-use bit, flag & mask & 1, a selector outside the set, life 0 or below),
 * the count, the x/z distance (y ignored) and the first of two at the same distance. No game function runs. */
#include "selftest_cases.h"

#include "../game/jev_foe.h"
#include "../game/jev_shots.h"

#include <string.h>

static SelftestCheckFn chk;
#define CHECK(cond) chk((cond) != 0, #cond, __FILE__, __LINE__)

static u8 pool[JEV_FOE_POOL_RECORDS * JEV_FOE_POOL_STRIDE];

static JevFoe *rec(int i) {
    return (JevFoe *)(pool + i * JEV_FOE_POOL_STRIDE);
}

/* record i: in use and run, selector k, life, at (x, y, z) */
static u32 put(u32 inuse, int i, u8 k, s16 life, s16 x, s16 y, s16 z) {
    JevFoe *r = rec(i);

    r->flag = 3;
    r->mask = 0x83;
    r->kind = k;
    r->life = life;
    r->x = x;
    r->y = y;
    r->z = z;
    return inuse | ((1u << 31) >> i);
}

void selftest_jev_foe(SelftestCheckFn check) {
    u32 sel[8] = {0};
    u32 inuse = 0;
    int n = -1;

    chk = check;
    memset(pool, 0, sizeof(pool));
    sel[0x1C >> 5] |= 1u << (0x1C & 31);
    CHECK(jev_foe_sel_has(sel, 0x1C) && !jev_foe_sel_has(sel, 0x1A) && !jev_foe_sel_has(sel, 0x3C));
    CHECK(jev_foe_pick(pool, inuse, sel, 0, 0, &n) == -1 && n == 0);                 /* an empty pool */

    /* st05 area 1's three robots and the 0x1A records above them, as the pool held them at pass 8000 (m7-pcplay11) */
    inuse = put(inuse, 8, 0x1C, 768, 1664, -1, 8448);
    inuse = put(inuse, 9, 0x1C, 896, 384, -1, 8448);
    inuse = put(inuse, 10, 0x1C, 1856, 1016, -1, 8120);
    inuse = put(inuse, 13, 0x1A, 0, 1016, -168, 8120);
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 10 && n == 3);           /* the one in front */
    CHECK(jev_foe_pick(pool, inuse, sel, 384, 9000, &n) == 9 && n == 3);             /* x/z distance */
    rec(10)->life = 0;                                                               /* shot down */
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 9 && n == 2);
    rec(10)->life = -5;
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 9 && n == 2);
    rec(10)->life = 1856;
    rec(10)->y = -30000;                                                             /* y is not part of the distance */
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 10 && n == 3);
    CHECK(jev_foe_pick(pool, inuse & ~((1u << 31) >> 10), sel, 1016, 7587, &n) == 9 && n == 2);   /* not in use */
    rec(10)->mask = 0x82;                                                            /* flag & mask & 1 clear: not run */
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 9 && n == 2);
    rec(10)->mask = 0x83;
    rec(10)->flag = 2;
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 9 && n == 2);
    rec(10)->flag = 3;
    sel[0x1A >> 5] |= 1u << (0x1A & 31);                                             /* 0x1A in the set: life 0, still out */
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 10 && n == 3);
    rec(13)->life = 50;                                                              /* nearer than robot 10? the same x/z: the first wins */
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 10 && n == 4);
    inuse = put(inuse, 0, 0x1C, 10, 1016, -1, 8120);                                 /* record 0 at the same point: the lower index */
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 0 && n == 5);
    inuse = put(inuse, 15, 0x1C, 10, 1016, -1, 7600);                                /* the last record: bit 16 of the word */
    CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == 15 && n == 6);
    CHECK(jev_foe_pick(pool, 0x0000FFFFu, sel, 1016, 7587, &n) == -1 && n == 0);     /* bits of no record */

    /* m7-pcplay37: the big-actor pool's geometry (4 records of 0x5A4): st13's three boss bodies, selector 0x11, the first one dead */
    {
        static u8 big[JEV_FOE_POOL3_RECORDS * JEV_FOE_POOL3_STRIDE];
        static const s16 at[3][2] = {{-512, 1024}, {512, 1024}, {0, 2048}};
        u32 used = 0;
        long long d = -1;
        int i;

        memset(big, 0, sizeof(big));
        memset(sel, 0, sizeof(sel));
        sel[0x11 >> 5] |= 1u << (0x11 & 31);
        for (i = 0; i < 3; i++) {
            JevFoe *r = (JevFoe *)(big + i * JEV_FOE_POOL3_STRIDE);

            r->flag = 1;
            r->mask = 1;
            r->kind = 0x11;
            r->life = i == 0 ? 0 : 576;
            r->x = at[i][0];
            r->z = at[i][1];
            used |= (1u << 31) >> i;
        }
        CHECK(jev_foe_pick_in(big, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, used, sel, -512, 1100, &n, &d) == 1 && n == 2 && d == 1024LL * 1024 + 76 * 76);
        CHECK(jev_foe_pick_in(big, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, used, sel, 0, 2000, &n, 0) == 2 && n == 2);
        CHECK(jev_foe_pick_in(big, JEV_FOE_POOL3_RECORDS, JEV_FOE_POOL3_STRIDE, used & ~((1u << 31) >> 2), sel, 0, 2000, &n, 0) == 1 && n == 1);
        CHECK(jev_foe_pick(pool, inuse, sel, 1016, 7587, &n) == -1 && n == 0);       /* the 0x1C records are not of the set */
    }
    /* m7-segroute60, --jev-recs: every in-use record, sleeping (run bit 0) or not, in index order; a full buffer keeps whole items */
    {
        char buf[96];
        u32 used;
        JevFoe *r;

        memset(pool, 0, sizeof(pool));
        used = put(0, 3, 0x0E, 448, 2560, -523, 2560);
        used = put(used, 9, 0x02, 480, -3200, 0, -2300);
        r = rec(9);
        r->flag = 2;                                    /* asleep: flag & mask & 1 is 0 */
        r->mode = 4;
        r->sub = 1;
        put(0, 5, 0x57, 2560, 1, 2, 3);                 /* not in use: left out */
        strcpy(buf, "recs=");
        CHECK(jev_recs_text(buf, sizeof(buf), 'f', pool, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, used) == 2);
        CHECK(strcmp(buf, "recs=f3:14:448:2560:-523:2560:0:0:1,f9:2:480:-3200:0:-2300:4:1:0") == 0);
        CHECK(jev_recs_text(buf, sizeof(buf), 'b', pool, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, 0) == 0);
        CHECK(strlen(buf) == strlen("recs=f3:14:448:2560:-523:2560:0:0:1,f9:2:480:-3200:0:-2300:4:1:0"));
        strcpy(buf, "recs=");
        CHECK(jev_recs_text(buf, 48, 'f', pool, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, used) == 1);
        CHECK(strcmp(buf, "recs=f3:14:448:2560:-523:2560:0:0:1") == 0);
    }
    /* m7-segroute62, --jev-recs' shots=: the same items over a pool of 0x10C records (Pool_class60_records's geometry; the arena boss's kind-0x30
     * shot in record 4, the head read at the same offsets) */
    {
        static u8 shots[JEV_SHOT_POOL_RECORDS * JEV_SHOT_POOL_STRIDE];
        char buf[96];
        JevFoe *r = (JevFoe *)(shots + 4 * JEV_SHOT_POOL_STRIDE);

        memset(shots, 0, sizeof(shots));
        r->flag = 1;
        r->mask = 1;
        r->kind = 0x30;
        r->x = -189;
        r->y = -200;
        r->z = -289;
        r->mode = 1;
        strcpy(buf, "shots=");
        CHECK(jev_recs_text(buf, sizeof(buf), 's', shots, JEV_SHOT_POOL_RECORDS, JEV_SHOT_POOL_STRIDE, (1u << 31) >> 4) == 1);
        CHECK(strcmp(buf, "shots=s4:48:0:-189:-200:-289:1:0:1") == 0);
        CHECK(jev_recs_text(buf, sizeof(buf), 't', shots, JEV_SHOT_POOL2_RECORDS, JEV_SHOT_POOL_STRIDE, 0) == 0);
    }
}
