/* --jev-wrec's `wd` scan (src/pc/game/jev_wrec.h; m7-uptown2fix): on a synthetic stage index, slot 0 is func_8003B140's sentinel and
 * never a terminator (0 after a complete walk, 1 during one), a live record after it, then the real terminator (address word 0), and
 * the defined result -1 for slot 0, past the terminator and past the 0x800 records. No game function runs. */
#include "selftest_cases.h"

#include "../game/jev_wrec.h"

#include <string.h>

static SelftestCheckFn chk;
#define CHECK(cond) chk((cond) != 0, #cond, __FILE__, __LINE__)

static IdxRecord idx[0x800];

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
}
