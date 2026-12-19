/* DATA-OK: synthetic records, expected calls derived from the asm. m7-stgunblock6 r1: the three copies of
 * Stg_actor_queue_near_record (were st09 func_8010DAFC, st14 func_8010BC50, st1a func_8010DD24; 136 B each,
 * MATCHING, the same asm), tested for the repair of the word store at +0x368: st14's devicelint D16 cast-wide store
 * `*(u32 *)&r->f368 = 0` and the st09 / st1a STG_SET_HALF_PAIR(r->f368, r->f36A, 0, 0), which on PC left byte
 * 0x36B unwritten (f36A is a u8), all three now STG_SET_HALF_BYTE_BYTE(f368, f36A, f36B, 0, 0, 0). The asm of each,
 * with the record's asm offsets (PS1-layout):
 *   sw zero, 0x368(a0); lwl/lwr 0x14..0x1B -> swl/swr 0x360..0x367 (the 8 B position copied); lhu 0x362; -0x50;
 *   sh 0x362; then jal Nearobj_append_single(a0 + 0x360, 0x50, 0, 0x8000, lbu 0x01, a0 + 0x368, lw 0x378 | 0x04080000,
 *   0x800000, 0) (the last five on the stack), its return value unused.
 * Nearobj_append_single is a recording double (the main hook ft_hook_Nearobj_append_single); it logs its nine arguments and the
 * record as it finds it at the call, so the stores are proven to land before the call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st09__Stg_actor_queue_near_record(StgRec *rec);
void st14__Stg_actor_queue_near_record(StgRec *rec);
void st1a__Stg_actor_queue_near_record(StgRec *rec);
_Static_assert(FT_SAME_TYPE(st09__Stg_actor_queue_near_record, StgFn), "stage handler signature");
_Static_assert(FT_SAME_TYPE(st14__Stg_actor_queue_near_record, StgFn), "stage handler signature");
_Static_assert(FT_SAME_TYPE(st1a__Stg_actor_queue_near_record, StgFn), "stage handler signature");

#define T_REC 0x150000u
#define T_WIN 0x400u

static int calls;
static u8 *arg_a, *arg_f;
static s32 arg_b, arg_c, arg_d, arg_e, arg_g, arg_h, arg_i;
static u8 at_call[T_WIN];

static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r32(const u8 *p) { u32 x; memcpy(&x, p, 4); return x; }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static s32 record_call(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    calls++;
    arg_a = a; arg_b = b; arg_c = c; arg_d = d; arg_e = e; arg_f = f; arg_g = g; arg_h = h; arg_i = i;
    memcpy(at_call, ps1ram + T_REC, T_WIN);
    return 0x5A5A; /* unused by the callers */
}

void functest_st14_Stg_actor_queue_near_record(void) {
    static const u8 f01s[] = {0x00, 0x01, 0x7F, 0x80, 0xFF};
    static const u16 ys[] = {0x0000, 0x004F, 0x0050, 0x0051, 0x7FFF, 0x8000, 0xFFB0, 0xFFFF};
    static const u32 w378s[] = {0x00000000u, 0x04080000u, 0xFFFFFFFFu, 0x12345678u, (1u << 31) | 1u}; /* a flag word: the top and bottom bits */
    static StgFn *const fns[] = {st09__Stg_actor_queue_near_record, st14__Stg_actor_queue_near_record, st1a__Stg_actor_queue_near_record};
    u8 saved[T_WIN], expected[T_WIN];
    u8 *record = ps1ram + T_REC;
    unsigned f, a, b, c, i, cases = 0;

    memcpy(saved, record, T_WIN);
    ft_hook_Nearobj_append_single = record_call;
    for (f = 0; f < 3; f++) for (a = 0; a < sizeof f01s; a++) for (b = 0; b < sizeof ys / sizeof ys[0]; b++)
    for (c = 0; c < sizeof w378s / sizeof w378s[0]; c++) {
        for (i = 0; i < T_WIN; i++) record[i] = (u8)(0x91 + i * 13 + a * 3 + b * 5 + c * 7);
        record[0x01] = f01s[a]; /* PS1-layout */
        w16(record + 0x16 /* PS1-layout: pos.y */, ys[b]);
        w32(record + 0x378 /* PS1-layout */, w378s[c]);
        memcpy(expected, record, T_WIN);
        /* the asm model */
        w32(expected + 0x368 /* PS1-layout */, 0);
        memcpy(expected + 0x360 /* PS1-layout */, expected + 0x14 /* PS1-layout */, 8);
        w16(expected + 0x362 /* PS1-layout */, r16(expected + 0x362 /* PS1-layout */) - 0x50u);
        calls = 0;
        fns[f]((StgRec *)record);
        FT_CHECK(calls == 1);
        FT_CHECK(arg_a == record + 0x360 /* PS1-layout */);
        FT_CHECK(arg_b == 0x50 && arg_c == 0 && arg_d == 0x8000);
        FT_CHECK(arg_e == (s32)f01s[a]);
        FT_CHECK(arg_f == record + 0x368 /* PS1-layout */);
        FT_CHECK((u32)arg_g == (w378s[c] | 0x04080000u));
        FT_CHECK(arg_h == 0x800000 && arg_i == 0);
        FT_CHECK(memcmp(at_call, expected, T_WIN) == 0);
        FT_CHECK(memcmp(record, expected, T_WIN) == 0);
        FT_CHECK(r32(record + 0x368 /* PS1-layout */) == 0);
        cases++;
    }
    FT_CHECK(cases == 3 * sizeof f01s * (sizeof ys / sizeof ys[0]) * (sizeof w378s / sizeof w378s[0]));
    ft_hook_Nearobj_append_single = NULL;
    memcpy(record, saved, T_WIN);
}
