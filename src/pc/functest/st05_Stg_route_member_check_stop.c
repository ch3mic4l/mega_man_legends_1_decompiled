/* DATA-OK: synthetic fixtures. Family 507 (228 B, MATCHING, three copies: st05 Stg_route_member_check_stop, st06 Stg_route_member_check_stop,
 * st08 Stg_route_member_check_stop; all three bodies changed in m7-stgunblock5 r1's formlint repair: the locals `a` and `f` u8 -> u32).
 * The model is written from the st05 asm with the record's asm offsets (PS1-layout), never from the C:
 *   a = lbu [lw +0xCC + lbu +0xDA * 8 + 2]; f = lbu +0xDB. f & 0x20: return. f & 0x10: sh 0 at +0xDC; lh +0x44 != 0:
 *   return; a & 0x80: sb lbu +0xDB | 0x60, sh (a & 0xE0) == 0x80 ? 0xF : == 0xA0 ? 0x1E : 0xF0 at +0xE8; else sb
 *   lbu +0xDB | 0x20; then sh 0 at +0x4C. Else f & 2: return; sh f & 1 ? 0x140 : lbu [lw +0xD0 + lb +0x0D * 8 + 2] << 4
 *   at +0xDC. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st05__Stg_route_member_check_stop(StgRec *);
void st06__Stg_route_member_check_stop(StgRec *);
void st08__Stg_route_member_check_stop(StgRec *);

#define RM_REC 0x150000u
#define RM_LEN 0x110u
#define RM_TA 0x151000u /* the table at fCC */
#define RM_TB 0x151800u /* the table at fD0, indexed from its middle by the signed f0D */
#define RM_TLEN 0x800u

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r32(const u8 *p) { u32 x; memcpy(&x, p, 4); return x; }
static u8 *ps1(u8 *ram, u32 addr) { return ram + (addr - PS1_KSEG0_BASE); }

static void model(u8 *ram) {
    u8 *r = ram + RM_REC;
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    u32 a = ps1(ram, r32(r + 0xCC) + r[0xDA] * 8u)[2]; /* PS1-layout */
    u32 f = r[0xDB]; /* PS1-layout */
    if (f & 0x20) return;
    if (f & 0x10) {
        w16(r + 0xDC, 0); /* PS1-layout */
        if (r[0x44] != 0 || r[0x45] != 0) return; /* PS1-layout */
        if (a & 0x80) {
            r[0xDB] = (u8)(r[0xDB] | 0x60); /* PS1-layout */
            w16(r + 0xE8, (a & 0xE0) == 0x80 ? 0xF : (a & 0xE0) == 0xA0 ? 0x1E : 0xF0); /* PS1-layout */
        } else {
            r[0xDB] = (u8)(r[0xDB] | 0x20); /* PS1-layout */
        }
        w16(r + 0x4C /* PS1-layout */, 0);
        return;
    }
    if (f & 2) return;
    w16(r + 0xDC /* PS1-layout */, (f & 1) ? 0x140 : (u32)ps1(ram, r32(r + 0xD0 /* PS1-layout */) + (s32)(s8)r[0x0D] /* PS1-layout */ * 8)[2] << 4);
}

static void run(void (*fn)(StgRec *)) {
    static const u8 flags[] = {0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x20, 0x30, 0x0C, 0x1C, 0xFF, 0x80, 0x90, 0x41};
    static const u8 tops[] = {0x80, 0xA0, 0xC0, 0xE0, 0x00, 0x60, 0x9F, 0xBF};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < sizeof flags * sizeof tops * 2; c++) {
        unsigned j;
        u8 *r = ps1ram + RM_REC;
        u8 fda = (u8)(c * 37 + 5), fd = (u8)(c * 53 + 0x81);
        for (j = 0; j < RM_LEN; j++) r[j] = (u8)(j * 67 + c * 23 + 11);
        for (j = 0; j < RM_TLEN; j++) ps1ram[RM_TA + j] = (u8)(j * 13 + c);
        for (j = 0; j < RM_TLEN * 2; j++) ps1ram[RM_TB - RM_TLEN + j] = (u8)(j * 29 + c * 3 + 7);
        /* PS1-layout: the record's asm offsets */
        w32(r + 0xCC, PS1_KSEG0_BASE + RM_TA);
        w32(r + 0xD0, PS1_KSEG0_BASE + RM_TB);
        r[0xDA] = fda;
        r[0x0D] = fd;
        r[0xDB] = flags[(c / 2) % sizeof flags];
        ps1ram[RM_TA + fda * 8u + 2] = (u8)(tops[(c / 2 / sizeof flags) % sizeof tops] | (c & 0x1F));
        w16(r + 0x44, c % 2 ? 0 : (c % 4 == 0 ? 0x0100 : 0x0001));
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want);
        fn((StgRec *)(ps1ram + RM_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st05_Stg_route_member_check_stop(void) {
    run(st05__Stg_route_member_check_stop);
    run(st06__Stg_route_member_check_stop);
    run(st08__Stg_route_member_check_stop);
}
