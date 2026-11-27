/* DATA-OK: synthetic PS1-layout records, no game data.
 * st17 St17_step_actor_script_pair (332 B asm, MATCHING; m7-stgapply72 r1): steps the two halfword scripts of the block t (a1) for the record (a0).
 * Per half (index i, table word a, value v, previous p: 4/0xC/0/2, then 0xA/0x10/6/8): i0 = lh t+i; e = lh (lw t+a)[i0 + 1];
 * e != 0x3FFF: e == 0x7FFF ? sh 0 : sh i0 + 1 to t+i. Then lh t+i and lw t+a again; w = lhu (t+a)[t+i]; q = lh t+p; sh w to t+v;
 * (s16)w != q: Math_pack_divmod_scaled((s16)w, 0x33, 0x37, 5), then lw rec+0x88 and Model_rows_copy_with_delta(it, 0x110010 (second half 0x130012), the
 * result). Each half ends with lhu t+v (reread after the calls) stored to t+p (the first one between the second half's lh t+0xA and
 * lw t+0x10). The two main callees go through ft_hook_anim (wraps.c): the hook checks the arguments and the whole window at each
 * call, answers, and changes rec+0x88, t+0, t+6, t+8 and t+0xA, so each reload after a call shows. Cases cover hold (0x3FFF), wrap
 * (0x7FFF), advance, a negative index, equal and changed values. Every byte of the window compared. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void st17__St17_step_actor_script_pair(void *rec, void *t);
#define REC 0x140000u
#define WIN 0x300
#define T 0x100u      /* the block's offset in the window (record at 0) */
#define TAB1 0x180u   /* the tables, 0x40 halfwords each */
#define TAB2 0x200u
#define NCALL 4
static u8 *active, expected[WIN];
static struct { int kind; long long a, b, c, d; u8 image[WIN]; } calls[NCALL];
static unsigned count, cursor, mode, nchanged, nsame, nhold, nwrap, nadv;
static unsigned g16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void p16(u8 *p, unsigned v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 g32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void p32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u8 *at(u8 *e, u32 a) { return e + (a - PS1_KSEG0_BASE - REC); }
static long long answer(unsigned n) { return n & 1 ? -(long long)(n + 3) : (long long)(0x2345 + n * 0x111 + mode); }
/* a call's side effects (PS1-layout: record +0x88, block +0, +6, +8 and +0xA) */
static void effects(u8 *e, unsigned n) {
    u8 *link = e + 0x88; /* PS1-layout: the record's +0x88 word */
    if (mode == 0) return;
    p32(link, g32(link) ^ (0x01020304u * (n + 1)));
    if (mode == 2) {
        p16(e + T + 0, g16(e + T + 0) ^ (0x8001u + n * 0x1234u)); /* PS1-layout */
        p16(e + T + 6, g16(e + T + 6) ^ (0x4002u + n * 0x0F0Fu)); /* PS1-layout */
        p16(e + T + 8, g16(e + T + 8) ^ (0x0100u + n * 0x2101u)); /* PS1-layout */
        p16(e + T + 0xA, (n * 5 + 3) % 20); /* PS1-layout */
    }
}
static void emit(int kind, long long a, long long b, long long c, long long d) {
    FT_CHECK(count < NCALL);
    if (count >= NCALL) return;
    calls[count].kind = kind; calls[count].a = a; calls[count].b = b; calls[count].c = c; calls[count].d = d;
    memcpy(calls[count].image, expected, WIN);
    effects(expected, count++);
}
static long long hook(int kind, long long a, long long b, long long c, long long d) {
    unsigned n = cursor;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[n].kind && a == calls[n].a && b == calls[n].b && c == calls[n].c && d == calls[n].d);
    FT_CHECK(memcmp(active, calls[n].image, WIN) == 0);
    effects(active, cursor++);
    return kind == FTA_D404 ? answer(n) : 0;
}
/* one half of the asm (PS1-layout block offsets: value v, previous p, index i, table address a) */
static void half(u8 *e, unsigned v, unsigned p, unsigned i, unsigned a, long long sound) {
    u8 *t = e + T;
    s32 idx = (s16)g16(t + i), ent;
    s16 val, prev;
    long long r;
    ent = (s16)g16(at(e, g32(t + a)) + idx * 2 + 2);
    if (ent == 0x3FFF) nhold++;
    else if (ent == 0x7FFF) { nwrap++; p16(t + i, 0); }
    else { nadv++; p16(t + i, (unsigned)(idx + 1)); }
    idx = (s16)g16(t + i);
    val = (s16)g16(at(e, g32(t + a)) + idx * 2);
    prev = (s16)g16(t + p);
    p16(t + v, (u16)val);
    if (val == prev) {
        nsame++;
    } else {
        nchanged++;
        r = answer(count);
        emit(FTA_D404, (long long)(u32)(s32)val, 0x33, 0x37, 5);
        emit(FTA_D320, (long long)g32(e + 0x88), sound, (long long)(s32)r, 0); /* PS1-layout */
    }
    p16(t + p, g16(t + v));
}
static void model(u8 *e) {
    half(e, 0, 2, 4, 0xC, 0x110010);
    half(e, 6, 8, 0xA, 0x10, 0x130012);
}
void functest_st17_St17_step_actor_script_pair(void) {
    static const u16 vals[] = {0x3FFF, 0x7FFF, 0x0000, 0x8000, 0xFFFF, 0x1234, 0x3FFE, 0x7FFE, 0x4000, 0xC000, 0x0001};
    enum { NV = sizeof(vals) / sizeof(vals[0]) };
    u8 saved[WIN];
    FtAnimHook *oldhook = ft_hook_anim;
    unsigned c, k, n;
    active = ps1ram + REC;
    memcpy(saved, active, WIN);
    ft_hook_anim = hook;
    nchanged = nsame = nhold = nwrap = nadv = 0;
    for (c = 0; c < 2400; c++) {
        mode = c % 3;
        for (n = 0; n < WIN; n++) expected[n] = (u8)(n * 23 + c * 7 + (n >> 4));
        for (k = 0; k < 0x40; k++) {
            p16(expected + TAB1 + 2 * k, vals[(k * 3 + c) % NV]);
            p16(expected + TAB2 + 2 * k, vals[(k * 5 + c / 3) % NV]);
        }
        p16(expected + T + 0, vals[(c / 7) % NV]); /* PS1-layout */
        p16(expected + T + 2, c & 8 ? vals[(c / 7) % NV] : vals[(c / 13) % NV]); /* PS1-layout: equal to f00 in some cases */
        p16(expected + T + 6, vals[(c / 11) % NV]); /* PS1-layout */
        p16(expected + T + 8, c & 16 ? vals[(c / 17) % NV] : g16(expected + T + 6)); /* PS1-layout */
        p16(expected + T + 4, c % 29 == 0 ? 0xFFFFu : (c / 2) % 21); /* PS1-layout: index -1 reads the halfword before the table */
        p16(expected + T + 0xA, c % 31 == 0 ? 0xFFFFu : (c / 5) % 21); /* PS1-layout */
        p32(expected + T + 0xC, PS1_KSEG0_BASE + REC + TAB1); /* PS1-layout */
        p32(expected + T + 0x10, PS1_KSEG0_BASE + REC + TAB2); /* PS1-layout */
        memcpy(active, expected, WIN);
        count = cursor = 0;
        model(expected);
        st17__St17_step_actor_script_pair(active, active + T);
        FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
    }
    FT_CHECK(nchanged > 100 && nsame > 100 && nhold > 100 && nwrap > 100 && nadv > 100);
    ft_hook_anim = oldhook;
    memcpy(active, saved, WIN);
}
