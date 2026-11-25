/* DATA-OK: synthetic PS1-layout record, no game data.
 * st05 St05_swap_route_descriptors (80 B asm, MATCHING; m7-stgapply70 r1): swaps the route descriptors f340 and f344. The asm, in order:
 * lw +0x340, lw +0x344 (twice); lhu old340[0] -> sb +0x351; lhu old344[2]; lw +0x340 again; sh it to +0x348; lw +0x344 again;
 * sh 0 +0x34A; lhu (that f344)[3]; lbu +0x352; sw the first f344 to +0x340, the reloaded f340 to +0x344; sb (+0x352 + 2) & 3;
 * sh the [3] halfword to +0x34C. Descriptors outside the record and inside it (at +0x340..+0x34C, so the stores to +0x348, +0x34A
 * and +0x351 change what the later loads read): every byte of the window compared. */
#include "functest.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void st05__St05_swap_route_descriptors(u8 *rec);
#define REC 0x140000u
#define WIN 0x400
static u8 expected[WIN];
static unsigned r16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void w16(u8 *p, unsigned v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 r32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u8 *at(u8 *e, u32 a) { return e + (a - PS1_KSEG0_BASE - REC); }
/* the asm, in its order (PS1-layout record offsets) */
static void model(u8 *e) {
    /* PS1-layout: the descriptor words at +0x340 and +0x344 */
    u32 d340 = r32(e + 0x340), d344 = r32(e + 0x344), first344 = r32(e + 0x344), re340, re344;
    unsigned h2, h3, b;
    e[0x351] = (u8)r16(at(e, d340)); /* PS1-layout */
    h2 = r16(at(e, d344) + 4);
    re340 = r32(e + 0x340); /* PS1-layout */
    w16(e + 0x348, h2); /* PS1-layout */
    re344 = r32(e + 0x344); /* PS1-layout */
    w16(e + 0x34A, 0); /* PS1-layout */
    h3 = r16(at(e, re344) + 6);
    b = e[0x352]; /* PS1-layout */
    w32(e + 0x340, first344); /* PS1-layout */
    w32(e + 0x344, re340); /* PS1-layout */
    e[0x352] = (u8)((b + 2) & 3); /* PS1-layout */
    w16(e + 0x34C, h3); /* PS1-layout */
}
void functest_st05_St05_swap_route_descriptors(void) {
    /* descriptor offsets in the window: outside the record's tail, and inside it over +0x340..+0x351 */
    static const u32 offs[] = {0x380, 0x3A0, 0x3C8, 0x340, 0x342, 0x344, 0x346, 0x348, 0x34A, 0x34C};
    enum { NOFF = sizeof(offs) / sizeof(offs[0]) };
    u8 *active = ps1ram + REC, saved[WIN];
    unsigned i, j, k, n;
    memcpy(saved, active, WIN);
    for (i = 0; i < NOFF; i++) for (j = 0; j < NOFF; j++) for (k = 0; k < 6; k++) {
        for (n = 0; n < WIN; n++) expected[n] = (u8)(n * 29 + i * 7 + j * 13 + k * 41 + (n >> 5));
        w32(expected + 0x340, PS1_KSEG0_BASE + REC + offs[i]); /* PS1-layout */
        w32(expected + 0x344, PS1_KSEG0_BASE + REC + offs[j]); /* PS1-layout */
        expected[0x352] = (u8)(k * 0x35 + 1); /* PS1-layout: the step byte, every residue mod 4 and high bits */
        memcpy(active, expected, WIN);
        model(expected);
        st05__St05_swap_route_descriptors(active);
        FT_CHECK(memcmp(active, expected, WIN) == 0);
    }
    memcpy(active, saved, WIN);
}
