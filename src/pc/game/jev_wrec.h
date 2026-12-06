#ifndef PC_GAME_JEV_WREC_H
#define PC_GAME_JEV_WREC_H

#include "common.h"
#include "stagedata.h"

#include <stdio.h>
#include <string.h>

/* --jev-wrec's `wd<G>_<R>` (jev_link.c; m7-uptown2, m7-uptown2fix): the live halfword d (+6, low 12 bits) of record r of the stage index
 * `idx`, as Stage_idx_save_choices's walk reads it, or -1 when that walk does not reach record r. The walk (src/main/game_80037534.c) visits
 * records from 0 and stops at the first one whose address word is 0, but slot 0 is its sentinel: the walk sets slot 0's word to 1 before
 * it starts, skips its payload, and sets it back to 0 after a complete walk. So a zero (or one) in slot 0 is not a terminator, the scan
 * of real records starts at slot 1, and record 0 has no d of its own: its result is -1. Header-only, so that pc_selftest checks it on a
 * synthetic index. */
static inline int jev_wrec_live_d(const IdxRecord *idx, u32 r) {
    u32 n;

    if (r == 0 || r >= 0x800) {
        return -1;
    }
    for (n = 1; n <= r; n++) {
        if (idx[n].node == 0) {
            return -1;
        }
    }
    return idx[r].d & 0xFFF;
}

/* The state line's `wrcut` (jev_link.c; m7-segroute113, m7-segroute113fix): how many records of the stage index `idx` the next
 * Stage_idx_save_choices would clear AND write to the save's group of 2-bit words. A record qualifies when its object's flag word has a bit in its
 * top nibble and its halfword d (+6) has none in 0xFFF. The walk keeps one 16-record word in a register and stores it only once all 16
 * records were visited: at the first record whose address word is 0 it returns, so the clears in that last, partial word are never
 * written (a qualifying record 17 with the terminator at 18 counts 0). `flag_top(rec, ctx)` tells whether rec's object's flag word has a
 * top-nibble bit (1 / 0), or -1 when it cannot be read; then the result is -2. Slot 0 is the walk's sentinel (see above) and never
 * qualifies; its word still holds records 1..15. Header-only, so that pc_selftest checks it on a synthetic index. */
typedef int (*JevWrcutFlagTop)(const IdxRecord *rec, void *ctx);

static inline int jev_wrcut_count(const IdxRecord *idx, JevWrcutFlagTop flag_top, void *ctx) {
    int total = 0, word = 0;
    u32 n;

    for (n = 1; n < 0x800; n++) {
        int top;

        if (idx[n].node == 0) {
            return total;            /* the save returns here: `word` is never stored */
        }
        top = flag_top(&idx[n], ctx);
        if (top < 0) {
            return -2;
        }
        if (top != 0 && (idx[n].d & 0xFFF) == 0) {
            word++;
        }
        if ((n & 15) == 15) {
            total += word;           /* the walk stores this word */
            word = 0;
        }
    }
    return total;
}

/* --jev-wrec's fields (jev_link.c; m7-uptown2): ` wr<G>_<R>=<state> wd<G>_<R>=<d>` for each of the `n` names in `wrec` (G = name >> 11,
 * R = name & 0x7FF): the record's 2-bit state in group G of `states` (Stage_choice_words: 0x80 words a group, 16 records a word) and, when the
 * stage's window group `group` is G, its live d in `idx` (jev_wrec_live_d), else -1. Header-only, so that pc_selftest checks the state
 * line's tail (with the pieces below) at the buffer's end (m7-segroute114fix). */
static inline void jev_wrec_text(char *buf, size_t size, const u16 *wrec, int n, const s32 *states, int group, const IdxRecord *idx) {
    int i;

    for (i = 0; i < n; i++) {
        u32 g = wrec[i] >> 11, r = wrec[i] & 0x7FF;
        size_t used = strlen(buf);
        int d = -1;

        if (group == (s8)g) {
            d = jev_wrec_live_d(idx, r);
        }
        snprintf(buf + used, size - used, " wr%u_%u=%u wd%u_%u=%d", (unsigned)g, (unsigned)r,
                 (unsigned)(((u32)states[g * 0x80 + (r >> 4)] >> ((r & 15) * 2)) & 3), (unsigned)g, (unsigned)r, d);
    }
}

/* --jev-recs' ` pieces=p<R>:<x>:<z>:<d>,...` (jev_link.c; m7-segroute114): every record of `idx` whose flag_top is 1, up to the walk's
 * terminator (a record whose flag word cannot be read ends the list), with its index, its halfwords +0 and +4 (signed) and its live d;
 * `pieces=-` with none or when `ok` is 0. It is the state line's last field (m7-segroute114fix, segroute114 review P2: it came before
 * --jev-wrec's fields and could crowd them out of the buffer), it writes only whole items (a list cut short at the buffer's end still
 * parses), and it writes nothing at all when ` pieces=-` itself would not fit, so it never leaves a cut field either. */
static inline void jev_pieces_text(char *buf, size_t size, const IdxRecord *idx, int ok, JevWrcutFlagTop flag_top, void *ctx) {
    static const char head[] = " pieces=";
    size_t used = strlen(buf);
    int any = 0;
    u32 n;

    if (used + sizeof(head) + 1 > size) {   /* " pieces=" + "-" + the NUL */
        return;
    }
    memcpy(buf + used, head, sizeof(head));
    used += sizeof(head) - 1;
    if (ok) {
        for (n = 1; n < 0x800 && idx[n].node != 0; n++) {
            char item[48];
            size_t len;
            int top = flag_top(&idx[n], ctx);

            if (top < 0) {
                break;
            }
            if (top == 0) {
                continue;
            }
            snprintf(item, sizeof(item), "%sp%u:%d:%d:%d", any ? "," : "", (unsigned)n, (int)(s16)idx[n].a, (int)(s16)idx[n].c,
                     idx[n].d & 0xFFF);
            len = strlen(item);
            if (used + len + 1 > size) {
                break;
            }
            memcpy(buf + used, item, len + 1);
            used += len;
            any = 1;
        }
    }
    if (!any) {
        memcpy(buf + used, "-", 2);
    }
}

/* the state line's tail (m7-segroute114fix2, segroute114fix review P2): --jev-wrec's `n` fields, then, with --jev-recs (`pieces`), the
 * pieces as its last field. The one place that order lives: jev_link.c's pc_jev_state_text writes the tail through it and pc_selftest's
 * check_tail drives it at every fill to the buffer's end, so a swapped order fails the selftest. */
static inline void jev_state_tail(char *buf, size_t size, const u16 *wrec, int n, const s32 *states, int group, const IdxRecord *idx,
                                  int pieces, int pieces_ok, JevWrcutFlagTop flag_top, void *ctx) {
    jev_wrec_text(buf, size, wrec, n, states, group, idx);
    if (pieces) {
        jev_pieces_text(buf, size, idx, pieces_ok, flag_top, ctx);
    }
}

#endif
