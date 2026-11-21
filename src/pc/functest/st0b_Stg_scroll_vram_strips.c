/* DATA-OK: synthetic packets and RAM offsets; no game bytes. */
/* Assembly model: four independent strips consume 24-byte packets at scratch+70.
 * Each emits the lower part, then (if the byte is nonzero) the wrapped upper
 * part, prepending each to display+88. A/B are lbu, C/D lb. Decrements reload
 * the byte as lbu and wrap on sb; zero reloads 62/31. SetDrawMove is the real HLE. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st0b__Stg_scroll_vram_strips(StgRec *obj);
#define REC 0x140000u
#define DB 0x141000u
#define BUF 0x142000u
#define DBPTR 0x98934u
#define LINK_MASK ((1u << 24) - 1)

static u32 seed = 0x17F301u;
static u32 rng(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 pair(int x, int y) { return (u16)x | ((u32)(u16)y << 16); }

/* No production macros: model GP0 move words and the two tag writes separately. */
static void packet(u8 *buf, u32 *head, int n, int x, int sy, int w, int h, int dy) {
    u8 *p = buf + 24 * n; /* PS1-layout: packet byte buffer, 24 bytes per command. */
    put32(p, ((h != 0 ? 5u : 0u) << 24) | (*head & LINK_MASK));
    put32(p + 4, 1u << 24); /* PS1-layout: GP0 packet words. */
    put32(p + 8, 0x80u << 24); /* PS1-layout: GP0 packet words. */
    put32(p + 12, pair(x, sy)); /* PS1-layout: GP0 packet words. */
    put32(p + 16, pair(x, dy)); /* PS1-layout: GP0 packet words. */
    put32(p + 20, pair(w, h)); /* PS1-layout: GP0 packet words. */
    *head = (*head & ~LINK_MASK) | (BUF + 24u * n);
}

static void model(u8 *rec, u8 *buf, u32 *head, int *count, int mutant) {
    static const int x[4] = {720, 712, 880, 872};
    static const int y[4] = {320, 288, 320, 352};
    int i, n = 0;
    for (i = 0; i < 4; i++) {
        int v = i < 2 || mutant == 1 ? rec[10 + i] : (s8)rec[10 + i];
        int height = i & 1 ? 32 : 64;
        int step = i & 1 ? 1 : 2;
        packet(buf, head, n++, x[i], y[i] + v, i & 1 ? 8 : 16, height - v, y[i] - height);
        if (v) packet(buf, head, n++, x[i], y[i], i & 1 ? 8 : 16, v, y[i] - v);
        rec[10 + i] = v ? rec[10 + i] - step : height - step;
    }
    *count = n;
}

void functest_st0b_Stg_scroll_vram_strips(void) {
    static const u8 edge[] = {0, 1, 2, 31, 32, 62, 63, 64, 127, 128, 254, 255};
    u8 saved_rec[0x500], saved_db[0x100], saved_buf[216], saved_ptr[4], saved_sp[4];
    u8 expected_rec[0x500], expected_buf[216], mutant_rec[0x500], mutant_buf[216];
    u32 i, j, want, initial, mutated;
    int n, mn, killed = 0;
    memcpy(saved_rec, ps1ram + REC, sizeof(saved_rec));
    memcpy(saved_db, ps1ram + DB, sizeof(saved_db));
    memcpy(saved_buf, ps1ram + BUF, sizeof(saved_buf));
    memcpy(saved_ptr, ps1ram + DBPTR, 4);
    memcpy(saved_sp, g_scratch + 0x70, 4);
    for (i = 0; i < 5000; i++) {
        for (j = 0; j < sizeof(expected_rec); j++) expected_rec[j] = (u8)rng();
        if (i < sizeof(edge) * 4u) {
            memset(expected_rec + 10, 0, 4);
            expected_rec[10 + i / sizeof(edge)] = edge[i % sizeof(edge)];
        }
        memcpy(ps1ram + REC, expected_rec, sizeof(expected_rec));
        memset(ps1ram + BUF, 0xA5, sizeof(expected_buf));
        memset(expected_buf, 0xA5, sizeof(expected_buf));
        initial = rng(); want = initial; mutated = initial;
        memcpy(mutant_rec, expected_rec, sizeof(mutant_rec));
        memcpy(mutant_buf, expected_buf, sizeof(mutant_buf));
        put32(ps1ram + DBPTR, (u32)PS1_KSEG0_BASE | DB);
        put32(ps1ram + DB + 0x88, initial);
        put32(g_scratch + 0x70, (u32)PS1_KSEG0_BASE | BUF);
        model(expected_rec, expected_buf, &want, &n, 0);
        model(mutant_rec, mutant_buf, &mutated, &mn, 1);
        killed += memcmp(expected_buf, mutant_buf, sizeof(expected_buf)) != 0;
        st0b__Stg_scroll_vram_strips((StgRec *)(ps1ram + REC));
        FT_CHECK(memcmp(ps1ram + REC, expected_rec, sizeof(expected_rec)) == 0);
        FT_CHECK(memcmp(ps1ram + BUF, expected_buf, sizeof(expected_buf)) == 0);
        FT_CHECK(get32(ps1ram + DB + 0x88) == want);
        FT_CHECK(get32(g_scratch + 0x70) == ((u32)PS1_KSEG0_BASE | (BUF + 24u * n)));
    }
    FT_CHECK(killed > 100);
    memcpy(ps1ram + REC, saved_rec, sizeof(saved_rec));
    memcpy(ps1ram + DB, saved_db, sizeof(saved_db));
    memcpy(ps1ram + BUF, saved_buf, sizeof(saved_buf));
    memcpy(ps1ram + DBPTR, saved_ptr, 4);
    memcpy(g_scratch + 0x70, saved_sp, 4);
}
