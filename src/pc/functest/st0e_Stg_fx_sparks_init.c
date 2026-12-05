/* DATA-OK: synthetic records and table rows, expected writes derived from the asm. m7-stgunblock6 r1: the three
 * copies of Stg_fx_sparks_init (were st0e func_8010DE44, st14 func_80105898, st1a func_80128E1C; 272 B each,
 * MATCHING, the same asm), tested for the st0e / st14 devicelint D7 repair (the entry pointer formed by hand from
 * the index and the base, a do-while on an s32 counter masked to a byte, replaced by st1a's form: a u8 counter and
 * `ents[i]`). The asm of each, with the record's asm offsets (PS1-layout):
 *   sb 1 -> +0x08; sb 0 -> +0x09, +0x0A, +0x0B, +0x0D, +0x0E, +0x0F; then for i = 0..3 (a counter narrowed by
 *   `andi 0xFF`), entry e = record + 0x28 + i * 8: five rand() calls r0..r4 in order, e[0] = r0 & 0x1F,
 *   e[1] = r1 & 0xF, e[2] = (r2 & 0x3F) + 1, e[3] = row.byte0 + (r3 & 0x1F), e[4] = (u8)row.half2,
 *   e[6..7] = row.half4 + (r4 & 0x3F), row = the 8-byte table row the record's byte +0x03 indexes (st0e St0e_sparks_subtype_parameters,
 *   st14 St14_sparks_subtype_parameters, st1a D_80138D08 / D_80138D0A / D_80138D0C), reread for every entry; e[5] is not written.
 * rand is a recording double (FTG_RAND through ft_gen_hook) that hands out a scripted sequence. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st0e__Stg_fx_sparks_init(StgRec *rec);
void st14__Stg_fx_sparks_init(StgRec *rec);
void st1a__Stg_fx_sparks_init(StgRec *rec);
_Static_assert(FT_SAME_TYPE(st0e__Stg_fx_sparks_init, StgFn), "stage handler signature");
_Static_assert(FT_SAME_TYPE(st14__Stg_fx_sparks_init, StgFn), "stage handler signature");
_Static_assert(FT_SAME_TYPE(st1a__Stg_fx_sparks_init, StgFn), "stage handler signature");
/* the tables as raw bytes (two 8-byte rows each, the only rows before the next symbol) */
extern u8 St0e_sparks_subtype_parameters[], St14_sparks_subtype_parameters[], D_80138D08[], D_80138D0A[], D_80138D0C[];

#define T_REC 0x150000u
#define T_WIN 0x80u

static unsigned rands, rand_base;
static int other_calls;

static u32 seq(unsigned n) { return (n * 0x41C64E6Du + 12345u + rand_base * 0x9E37u) & 0x7FFFu; }
static long long record_call(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (kind != FTG_RAND) { other_calls++; return 0; }
    return (long long)seq(rands++);
}
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }

/* the row's three fields, written where each copy reads them */
static void put_row(int f, unsigned row, u32 byte0, u32 half2, u32 half4) {
    if (f == 0) { St0e_sparks_subtype_parameters[row * 8] = (u8)byte0; w16(St0e_sparks_subtype_parameters + row * 8 + 2, half2); w16(St0e_sparks_subtype_parameters + row * 8 + 4, half4); }
    if (f == 1) { St14_sparks_subtype_parameters[row * 8] = (u8)byte0; w16(St14_sparks_subtype_parameters + row * 8 + 2, half2); w16(St14_sparks_subtype_parameters + row * 8 + 4, half4); }
    if (f == 2) { D_80138D08[row * 8] = (u8)byte0; w16(D_80138D0A + row * 8, half2); w16(D_80138D0C + row * 8, half4); }
}

void functest_st0e_Stg_fx_sparks_init(void) {
    static const u32 byte0s[] = {0x00, 0x24, 0xE0, 0xFF};
    static const u32 half2s[] = {0x0000, 0x000A, 0x01FF, 0xFFFF};
    static const u32 half4s[] = {0x0000, 0x0040, 0x7FC0, 0xFFE0};
    static StgFn *const fns[] = {st0e__Stg_fx_sparks_init, st14__Stg_fx_sparks_init, st1a__Stg_fx_sparks_init};
    u8 saved[T_WIN], expected[T_WIN], tab_save[3][5][16];
    u8 *record = ps1ram + T_REC;
    unsigned f, row, v, k, i, cases = 0;

    memcpy(tab_save[0][0], St0e_sparks_subtype_parameters, 16); memcpy(tab_save[1][0], St14_sparks_subtype_parameters, 16);
    memcpy(tab_save[2][0], D_80138D08, 2); memcpy(tab_save[2][1], D_80138D0A, 2); memcpy(tab_save[2][2], D_80138D0C, 2);
    memcpy(tab_save[2][3], D_80138D08 + 8, 2); memcpy(tab_save[2][4], D_80138D0A + 8, 2);
    memcpy(tab_save[2][4] + 2, D_80138D0C + 8, 2);
    memcpy(saved, record, T_WIN);
    ft_gen_hook = record_call;
    for (f = 0; f < 3; f++) for (row = 0; row < 2; row++) for (v = 0; v < 4; v++) {
        u32 b0 = byte0s[v], h2 = half2s[(v + row) & 3], h4 = half4s[(v + 2 * row) & 3];

        put_row(f, row, b0, h2, h4);
        put_row(f, row ^ 1, b0 ^ 0x5A, h2 ^ 0x1234, h4 ^ 0x4321); /* the other row: a wrong index shows */
        for (i = 0; i < T_WIN; i++) record[i] = (u8)(0xA5 + i * 11 + v * 3 + row * 7 + f);
        record[0x03] = (u8)row; /* PS1-layout */
        memcpy(expected, record, T_WIN);
        rand_base = cases;
        /* the asm model */
        expected[0x08] = 1; /* PS1-layout: the header bytes */
        expected[0x09] = expected[0x0A] = expected[0x0B] = 0;
        expected[0x0D] = expected[0x0E] = expected[0x0F] = 0;
        for (k = 0; k < 4; k++) {
            u8 *e = expected + 0x28 + k * 8; /* PS1-layout: the four 8-byte entries */
            e[0] = (u8)(seq(k * 5 + 0) & 0x1F);
            e[1] = (u8)(seq(k * 5 + 1) & 0xF);
            e[2] = (u8)((seq(k * 5 + 2) & 0x3F) + 1);
            e[3] = (u8)(b0 + (seq(k * 5 + 3) & 0x1F));
            e[4] = (u8)h2;
            w16(e + 6, h4 + (seq(k * 5 + 4) & 0x3F));
        }
        rands = 0;
        other_calls = 0;
        fns[f]((StgRec *)record);
        FT_CHECK(rands == 20);
        FT_CHECK(other_calls == 0);
        FT_CHECK(memcmp(record, expected, T_WIN) == 0);
        FT_CHECK(r16(record + 0x2E /* PS1-layout: entry 0's e[6..7] */) == r16(expected + 0x2E));
        cases++;
    }
    FT_CHECK(cases == 3 * 2 * 4);
    ft_gen_hook = NULL;
    memcpy(record, saved, T_WIN);
    memcpy(St0e_sparks_subtype_parameters, tab_save[0][0], 16); memcpy(St14_sparks_subtype_parameters, tab_save[1][0], 16);
    memcpy(D_80138D08, tab_save[2][0], 2); memcpy(D_80138D0A, tab_save[2][1], 2); memcpy(D_80138D0C, tab_save[2][2], 2);
    memcpy(D_80138D08 + 8, tab_save[2][3], 2); memcpy(D_80138D0A + 8, tab_save[2][4], 2);
    memcpy(D_80138D0C + 8, tab_save[2][4] + 2, 2);
}
