/* --jev-wrec's `wd` scan (src/pc/game/jev_wrec.h; m7-uptown2fix): on a synthetic stage index, slot 0 is Stage_idx_save_choices's sentinel and
 * never a terminator (0 after a complete walk, 1 during one), a live record after it, then the real terminator (address word 0), and
 * the defined result -1 for slot 0, past the terminator and past the 0x800 records. No game function runs. */
#include "selftest_cases.h"

#include "../game/jev_wrec.h"

#include <stdio.h>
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

/* m7-segroute114fix (segroute114 review P2): the state line's tail as jev_link.c writes it with --jev-recs and --jev-wrec, through
 * the same jev_state_tail (m7-segroute114fix2: swapping its two calls fails these checks): the wrec fields, then the pieces, in a
 * 4096-byte buffer whose recs / shots already filled most of it. The wrec fields come out whole, the pieces list holds whole items
 * only, and ` pieces=` is left out when even ` pieces=-` would not fit. */
static int piece_top(const IdxRecord *rec, void *ctx) {
    (void)ctx;
    return rec->node == 0xDEAD ? -1 : (int)(rec->node & 1);
}

static int pieces_whole(const char *list) {   /* "-" or p<R>:<x>:<z>:<d> items joined by ',' */
    unsigned r;
    int x, z, d, len;

    if (strcmp(list, "-") == 0) {
        return 1;
    }
    for (;;) {
        if (sscanf(list, "p%u:%d:%d:%d%n", &r, &x, &z, &d, &len) != 4 || d < 0 || d > 0xFFF) {
            return 0;
        }
        list += len;
        if (*list == '\0') {
            return 1;
        }
        if (*list++ != ',') {
            return 0;
        }
    }
}

static void tail_at(char *buf, size_t size, size_t fill, const u16 *wrec, int n, const s32 *states) {
    memset(buf, 'x', fill);
    buf[fill] = '\0';
    jev_state_tail(buf, size, wrec, n, states, 0, idx, 1, 1, piece_top, NULL);   /* the production tail (jev_link.c), its order */
}

static void check_tail(void) {
    static char buf[4096];
    static s32 states[4 * 0x80];
    static const u16 wrec[2] = {(0 << 11) | 79, (0 << 11) | 82};
    static const char want[] = " wr0_79=2 wd0_79=15 wr0_82=0 wd0_82=0";
    const char *p;
    size_t fill;
    u32 n;

    memset(idx, 0, sizeof(idx));
    for (n = 1; n < 0x400; n++) {     /* 1,023 pieces, each about 20 characters: far more than the buffer holds */
        idx[n].node = 0x1001 + 2 * n;
        idx[n].a = (u16)(s16)-1024;
        idx[n].c = 5632;
        idx[n].d = 0x8000 | (n & 0xFF);
    }
    idx[79].d = 15;
    idx[82].d = 0;
    states[79 >> 4] = 2 << ((79 & 15) * 2);
    /* the whole tail at every fill from 3,900 to the buffer's end: the wrec fields whole (or, when they no longer fit, the line is the
     * filler and the fields as snprintf cuts them, never cut by pieces), the pieces whole items or left out */
    for (fill = 3900; fill < sizeof(buf); fill++) {
        tail_at(buf, sizeof(buf), fill, wrec, 2, states);
        CHECK(strlen(buf) < sizeof(buf));
        if (fill + sizeof(want) <= sizeof(buf)) {
            CHECK(strncmp(buf + fill, want, sizeof(want) - 1) == 0);
            p = buf + fill + sizeof(want) - 1;
            if (*p != '\0') {
                CHECK(strncmp(p, " pieces=", 8) == 0 && pieces_whole(p + 8));
            } else {
                CHECK(fill + sizeof(want) - 1 + 10 > sizeof(buf));   /* left out only when " pieces=-" and the NUL do not fit */
            }
        }
    }
    /* the boundary: exactly room for " pieces=-": written, with no item (the first item needs more) */
    fill = sizeof(buf) - (sizeof(want) - 1) - 10;
    tail_at(buf, sizeof(buf), fill, wrec, 2, states);
    CHECK(strcmp(buf + fill, " wr0_79=2 wd0_79=15 wr0_82=0 wd0_82=0 pieces=-") == 0);
    /* one byte less: left out, the wrec fields still whole */
    tail_at(buf, sizeof(buf), fill + 1, wrec, 2, states);
    CHECK(strcmp(buf + fill + 1, want) == 0);
    /* room for the first item only */
    fill = sizeof(buf) - (sizeof(want) - 1) - 1 - strlen(" pieces=p1:-1024:5632:1");
    tail_at(buf, sizeof(buf), fill, wrec, 2, states);
    CHECK(strcmp(buf + fill + sizeof(want) - 1, " pieces=p1:-1024:5632:1") == 0);
    /* a short line: the whole list, the wrec fields ahead of it */
    tail_at(buf, sizeof(buf), 0, wrec, 2, states);
    CHECK(strncmp(buf, want, sizeof(want) - 1) == 0 && strncmp(buf + sizeof(want) - 1, " pieces=p1:", 11) == 0);
    /* not ok (outside gmode 3 / no group): pieces=- */
    buf[0] = '\0';
    jev_pieces_text(buf, sizeof(buf), idx, 0, piece_top, NULL);
    CHECK(strcmp(buf, " pieces=-") == 0);
    /* an unreadable flag word ends the list; a record with no top-nibble bit is skipped */
    idx[3].node = 0xDEAD;
    idx[2].node = 0x1000;
    buf[0] = '\0';
    jev_pieces_text(buf, sizeof(buf), idx, 1, piece_top, NULL);
    CHECK(strcmp(buf, " pieces=p1:-1024:5632:1") == 0);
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
    check_tail();
}
