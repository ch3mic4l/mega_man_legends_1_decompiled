/* --jev-wrec's `wd` scan (src/pc/game/jev_wrec.h; m7-uptown2fix): on a synthetic stage index, slot 0 is func_8003B140's sentinel and
 * never a terminator (0 after a complete walk, 1 during one), a live record after it, then the real terminator (address word 0), and
 * the defined result -1 for slot 0, past the terminator and past the 0x800 records. No game function runs. */
#include "selftest_cases.h"

#include "../game/jev_wrec.h"

#include <string.h>

static SelftestCheckFn chk;
#define CHECK(cond) chk((cond) != 0, #cond, __FILE__, __LINE__)

static IdxRecord idx[0x800];

/* m7-segroute113fix: jev_wrcut_count's flag test on the synthetic index: a record's flag word has a top-nibble bit when its node is odd
 * (bit 0 of the address word stands for it here), and node 0xDEAD is unreadable */
static int flag_top(const IdxRecord *rec, void *ctx) {
    (void)ctx;
    return rec->node == 0xDEAD ? -1 : (int)(rec->node & 1);
}

static void wrcut_index(u32 terminator) {
    u32 n;

    memset(idx, 0, sizeof(idx));
    idx[0].node = 0;                 /* the sentinel: never a terminator, never counted */
    for (n = 1; n < terminator; n++) {
        idx[n].node = 0x1000 + 2 * n;   /* even: an empty top nibble */
        idx[n].d = 0x0001;
    }
}

static void check_wrcut(void) {
    wrcut_index(18);
    idx[17].node |= 1;               /* record 17 qualifies (flag top nibble, d 0) ... */
    idx[17].d = 0xF000;
    CHECK(jev_wrcut_count(idx, flag_top, NULL) == 0);   /* ... but the terminator at 18 ends the walk inside word 1: never stored */
    wrcut_index(31);
    idx[17].node |= 1;
    idx[17].d = 0xF000;
    CHECK(jev_wrcut_count(idx, flag_top, NULL) == 0);   /* terminator at 31, word 1's last slot: still not stored */
    wrcut_index(32);
    idx[17].node |= 1;
    idx[17].d = 0xF000;
    CHECK(jev_wrcut_count(idx, flag_top, NULL) == 1);   /* terminator at 32: records 16..31 walked, word 1 stored */
    wrcut_index(18);
    idx[5].node |= 1;                /* word 0 (records 1..15) complete: counted */
    idx[5].d = 0;
    idx[16].node |= 1;               /* qualifies in the partial word: not counted */
    idx[16].d = 0;
    idx[7].node |= 1;                /* a top-nibble bit but d non-zero in 0xFFF: kept, not cleared */
    idx[7].d = 0x0800;
    CHECK(jev_wrcut_count(idx, flag_top, NULL) == 1);
    idx[3].node = 0xDEAD;            /* an unreadable flag word */
    CHECK(jev_wrcut_count(idx, flag_top, NULL) == -2);
    wrcut_index(0x800);              /* no terminator: every word stored */
    idx[0x7FF].node |= 1;
    idx[0x7FF].d = 0;
    CHECK(jev_wrcut_count(idx, flag_top, NULL) == 1);
}

void selftest_jev_wrec(SelftestCheckFn check) {
    chk = check;
    memset(idx, 0, sizeof(idx));
    idx[0].d = 0x123;                /* the sentinel's payload, which the walk skips */
    idx[1].node = 0x1000;            /* a live record (any non-zero address word) */
    idx[1].d = 0xA004;               /* d 4 in the low 12 bits */
    idx[2].node = 0x1040;
    idx[2].d = 0;                    /* a destroyed piece: d 0 */
    /* idx[3].node = 0: the real terminator */

    idx[0].node = 0;                 /* after a complete walk */
    CHECK(jev_wrec_live_d(idx, 1) == 4);
    CHECK(jev_wrec_live_d(idx, 2) == 0);
    CHECK(jev_wrec_live_d(idx, 3) == -1);
    CHECK(jev_wrec_live_d(idx, 59) == -1);
    CHECK(jev_wrec_live_d(idx, 0) == -1);
    idx[0].node = 1;                 /* during a walk */
    CHECK(jev_wrec_live_d(idx, 1) == 4 && jev_wrec_live_d(idx, 3) == -1 && jev_wrec_live_d(idx, 0) == -1);
    idx[3].node = 0x1080;            /* the terminator moves on: record 3 is reached, record 4 is not */
    idx[3].d = 0x0FFF;
    CHECK(jev_wrec_live_d(idx, 3) == 0xFFF && jev_wrec_live_d(idx, 4) == -1);
    idx[1].node = 0;                 /* a terminator at slot 1 hides every record after it */
    CHECK(jev_wrec_live_d(idx, 1) == -1 && jev_wrec_live_d(idx, 3) == -1);
    CHECK(jev_wrec_live_d(idx, 0x800) == -1);
    check_wrcut();
}
