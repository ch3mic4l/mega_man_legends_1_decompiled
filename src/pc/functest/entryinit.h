/* DATA-OK: synthetic stage-object, player and save-flag states and callee results.
 * The shared model of the stage entry-object initialiser, three copies with identical asm: st0e Stg_init_entry_object, st13 Stg_init_entry_object,
 * st14 Stg_init_entry_object (model: asm/us/ovl/st0e/nonmatchings/text_80109094/Stg_init_entry_object.s; the copies differ only in their data
 * addresses). Built from the asm, not from the C: the matrix words and the repeated halfword clears, the heading (s8)f0F * 16 at +0x32,
 * RotMatrixYXZ(+0x30, +0x18), func_8002F9C4(rec, 0 in stage 0xE else rec + 0xC), f0B = f0D read after that call; the ruins test (lb stage
 * 0xE or 0x14, or lhu stage/area halfword 0x13); its used arm (f05 low nibble or lh D_800C1CA4), its standing arm (lh x and z against the
 * player's), with func_80042238's full-word result against 1 and the player kind read after the call, func_80048EA4(rec + 0x38,
 * table, 0, 0xFFFF) stored at +0x2C, sound 0x176 and D_800C1CA4 = 1; its miss arm; the other stages' table by (s8)f0F, lh y into +0x2C and
 * the saved offsets D_800C1CAA (f05 nibble 2) or D_800C1CA6 / D_800C1CA8 by f0B; the tail (f40, f08, f0D) and the dispatcher's two calls
 * (the state table entry f09, then func_80051B68(rec, 5, -1, 0), its second argument and its packed third and fourth checked apart).
 * Every callee sees a snapshot of the record, the player and the flags; the double of func_80042238 overwrites the placed player
 * fields (ei_disturb), so the success arm's second placement is observable. */
#ifndef FT_ENTRYINIT_H
#define FT_ENTRYINIT_H

#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

typedef struct {
    void (*fn)(StgRec *);
    u32 height_tab, table_a, table_b, states; /* ps1ram offsets of the copy's own data: func_80048EA4's table, f10's two tables, the state table */
} EiCopy;

#define EI_BASE 0x140000u
#define EI_SIZE 0x100u
#define EI_REC 16u
#define EI_PLAYER 0xB51B0u
#define EI_PSIZE 0x800u
#define EI_FLAGS 0xC1CA0u /* D_800C1CA4 at +4, D_800C1CA6 +6, D_800C1CA8 +8, D_800C1CAA +0xA */
#define EI_FSIZE 0x10u
#define EI_STAGE 0xC1B60u
#define EI_FN0 (PS1_KSEG0_BASE + 0x17618u) /* three keys of a private function table: the state table's entries 0..2 */
enum { EI_ROT = 61001, EI_HEIGHT, EI_SOUND, EI_STATE0 };

typedef struct { int kind; long long a, b, ret; u8 rec[EI_SIZE], pl[EI_PSIZE], fl[EI_FSIZE]; } EiEvent;
static u8 ei_r[EI_SIZE], ei_p[EI_PSIZE], ei_f[EI_FSIZE];
static EiEvent ei_ev[10];
static unsigned ei_count, ei_cursor;
static u8 ei_f0d_after, ei_kind_after; /* what the doubles of func_8002F9C4 and func_80042238 write back */

static void ei_w32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void ei_w16(u8 *p, unsigned o, u32 v) { u16 h = (u16)v; memcpy(p + o, &h, 2); }
static u32 ei_u16(const u8 *p, unsigned o) { u16 h; memcpy(&h, p + o, 2); return h; }
static s32 ei_s16(const u8 *p, unsigned o) { s16 h; memcpy(&h, p + o, 2); return h; }
static long long ei_host(unsigned off) { return (long long)(uintptr_t)(ps1ram + off); }

static void ei_event(int kind, long long a, long long b, long long ret) {
    EiEvent *e = &ei_ev[ei_count++];
    e->kind = kind; e->a = a; e->b = b; e->ret = ret;
    memcpy(e->rec, ei_r, EI_SIZE); memcpy(e->pl, ei_p, EI_PSIZE); memcpy(e->fl, ei_f, EI_FSIZE);
}
static long long ei_observe(int kind, long long a, long long b) {
    EiEvent *e;
    FT_CHECK(ei_cursor < ei_count);
    if (ei_cursor >= ei_count) return 0;
    e = &ei_ev[ei_cursor++];
    FT_CHECK(e->kind == kind && e->a == a && e->b == b);
    FT_CHECK(memcmp(ps1ram + EI_BASE, e->rec, EI_SIZE) == 0);
    FT_CHECK(memcmp(ps1ram + EI_PLAYER, e->pl, EI_PSIZE) == 0);
    FT_CHECK(memcmp(ps1ram + EI_FLAGS, e->fl, EI_FSIZE) == 0);
    return e->ret;
}
/* the double of func_80042238 overwrites every player field the standing arm's placement writes, so only a second placement
 * after the call puts them back (the height call's snapshot and the final state see it); an early return keeps these values */
static void ei_disturb(u8 *p) {
    static const unsigned o16[] = {0x14, 0x16, 0x18, 0x56, 0x438, 0x43A, 0x43C, 0x442};
    static const unsigned o32[] = {0x428, 0x42C, 0x430};
    unsigned i;
    for (i = 0; i < sizeof o16 / sizeof o16[0]; i++) ei_w16(p, o16[i], ~ei_u16(p, o16[i]));
    for (i = 0; i < sizeof o32 / sizeof o32[0]; i++) { u32 w; memcpy(&w, p + o32[i], 4); ei_w32(p, o32[i], ~w ^ 0x5A5A); }
}
static long long ei_generic(int k, long long a, long long b, long long c) {
    long long r;
    if (k == FTG_F9C4) { FT_CHECK(c == 0); r = ei_observe(k, a, b); ps1ram[EI_BASE + EI_REC + 0xD] = ei_f0d_after; return r; }
    if (k == FTG_42238) {
        FT_CHECK(b == 0 && c == 0); r = ei_observe(k, a, 0);
        ps1ram[EI_PLAYER + 8] = ei_kind_after; ei_disturb(ps1ram + EI_PLAYER); return r;
    }
    FT_CHECK(k == FTG_51B68);
    FT_CHECK((unsigned long long)c == 0xFFFFFFFFull); /* the wrapper packs the third argument (-1) low and the fourth (0) high */
    return ei_observe(k, a, b); /* the second argument on its own: 5 */
}
static void ei_rot(SVECTOR *r, MATRIX *m) { ei_observe(EI_ROT, (long long)(uintptr_t)r, (long long)(uintptr_t)m); }
static s32 ei_height(u8 *pos, s32 *vec, s32 a2, u32 a3) {
    FT_CHECK(a2 == 0 && a3 == 0xFFFF);
    return (s32)ei_observe(EI_HEIGHT, (long long)(uintptr_t)pos, (long long)(uintptr_t)vec);
}
static void ei_sound(s16 id, void *pos) { ei_observe(EI_SOUND, id, (long long)(uintptr_t)pos); }
static void ei_state0(StgRec *r) { ei_observe(EI_STATE0, (long long)(uintptr_t)r, 0); }
static void ei_state1(StgRec *r) { ei_observe(EI_STATE0 + 1, (long long)(uintptr_t)r, 0); }
static void ei_state2(StgRec *r) { ei_observe(EI_STATE0 + 2, (long long)(uintptr_t)r, 0); }

/* the stage y of the used and the miss arm (lb stage: 0xE -> -0x181; 0x14, 0x13 -> -1; else unchanged), then f0E = 8 */
static void ei_stage_y(u8 *r, s8 st) {
    r[9] = 0; r[0xA] = 0;
    if (st == 0xE) ei_w16(r, 0x3A, (u32)-0x181);
    else if (st == 0x14 || st == 0x13) ei_w16(r, 0x3A, 0xFFFFFFFFu);
    r[0xE] = 8;
}
/* the player's position and heading copy of the standing arm (lh/lhu as the asm reads them) */
static void ei_place(u8 *r, u8 *p) {
    u32 ang;
    ei_w16(p, 0x14, ei_u16(r, 0x38)); ei_w16(p, 0x438, ei_u16(r, 0x38));
    ei_w16(p, 0x16, ei_u16(r, 0x3A)); ei_w16(p, 0x43A, ei_u16(r, 0x3A));
    ei_w32(p, 0x428, (u32)ei_s16(p, 0x438) << 16);
    ei_w16(p, 0x18, ei_u16(r, 0x3C)); ei_w16(p, 0x43C, ei_u16(r, 0x3C));
    ei_w32(p, 0x42C, (u32)ei_s16(p, 0x43A) << 16); ei_w32(p, 0x430, (u32)ei_s16(p, 0x43C) << 16);
    ang = (ei_u16(r, 0x32) + 0x800) & 0xFFF;
    ei_w16(p, 0x56, ang); ei_w16(p, 0x442, ang);
}
static void ei_model(const EiCopy *c, u16 stage, long long ret42238, s32 height) {
    u8 *r = ei_r + EI_REC, *p = ei_p, *f = ei_f;
    long long rec = ei_host(EI_BASE + EI_REC);
    s8 st = (s8)(stage & 0xFF);
    s32 v;
    ei_w32(r, 0x18, 0x1000); ei_w32(r, 0x20, 0x1000); ei_w32(r, 0x28, 0x1000);
    ei_w32(r, 0x1C, 0); ei_w32(r, 0x24, 0); ei_w32(r, 0x2C, 0); ei_w32(r, 0x30, 0); ei_w32(r, 0x34, 0);
    r[0] |= 6;
    ei_w16(r, 0x32, (u32)((s32)(s8)r[0xF] * 16));
    ei_event(EI_ROT, rec + 0x30, rec + 0x18, 0);
    ei_event(FTG_F9C4, rec, st == 0xE ? 0 : rec + 0xC, 0);
    r[0xD] = ei_f0d_after;
    r[0xB] = r[0xD];
    if (st == 0xE || st == 0x14 || stage == 0x13) {
        ei_w32(r, 0x10, PS1_KSEG0_BASE + c->table_a);
        if ((r[5] & 0xF) != 0 || ei_s16(f, 4) != 0) {
            ei_stage_y(r, st);
        } else if (ei_s16(r, 0x38) == ei_s16(p, 0x14) && ei_s16(r, 0x3C) == ei_s16(p, 0x18)) {
            ei_place(r, p);
            ei_event(FTG_42238, ei_host(EI_PLAYER), 0, ret42238);
            p[8] = ei_kind_after; ei_disturb(p);
            if ((s32)ret42238 != 1 || p[8] == 3) return; /* no tail, no dispatcher */
            p[8] = 3; p[9] = 1; p[0xBD] |= 0x10;
            ei_place(r, p);
            ei_w16(p, 0x440, 0); ei_w16(p, 0x444, 0); p[0x448] = 0;
            r[0xE] = 8; r[9] = 2;
            ei_event(EI_HEIGHT, rec + 0x38, ei_host(c->height_tab), height);
            ei_w32(r, 0x2C, (u32)height);
            ei_event(EI_SOUND, 0x176, rec + 0x38, 0);
            ei_w16(f, 4, 1);
        } else {
            ei_stage_y(r, st);
            ei_w16(f, 4, 1);
        }
    } else {
        ei_w32(r, 0x10, PS1_KSEG0_BASE + ((s8)r[0xF] == 0 ? c->table_a : c->table_b));
        r[9] = 0; r[0xA] = 0;
        if ((r[5] & 0xF) == 2) {
            v = ei_s16(f, 0xA);
            ei_w32(r, 0x2C, (u32)ei_s16(r, 0x3A));
            if (v != 0) { ei_w16(r, 0x3A, (u32)v); r[5] = 0x11; }
        } else {
            ei_w32(r, 0x2C, (u32)ei_s16(r, 0x3A));
            v = r[0xB] == 0 ? ei_s16(f, 6) : ei_s16(f, 8);
            if (v != 0) { ei_w16(r, 0x3A, (u32)v); r[5] = (u8)((r[5] & 0xF0) | 2); }
        }
    }
    ei_w32(r, 0x40, 0x2C808080u); r[8] = 1; r[0xD] = 0x78;
    ei_event(EI_STATE0 + r[9], rec, 0, 0);
    ei_event(FTG_51B68, rec, 5, 0);
}

static void ei_run(const EiCopy *c) {
    static const Ps1FnEntry fe[] = {{EI_FN0, (void (*)(void))ei_state0}, {EI_FN0 + 4, (void (*)(void))ei_state1}, {EI_FN0 + 8, (void (*)(void))ei_state2}};
    static const char *const fn[] = {"ei_state0", "ei_state1", "ei_state2"};
    static const Ps1FnTable ft = {fe, fn, 3, NULL, 0};
    /* stage byte / area byte: the ruins (0xE, 0x14, 0x13 with area 0), 0x13 with area 1, a negative byte, another stage, 0xE with area 1 */
    static const u16 stages[] = {0x000E, 0x0014, 0x0013, 0x0113, 0x00FF, 0x0005, 0x010E, 0x0114};
    static const u8 f05s[] = {0x00, 0x02, 0x01, 0xF2, 0x30, 0x20};
    static const s16 ca4s[] = {0, 0x100};
    static const long long rets[] = {1, 0, 0x101};
    static const u8 kinds[] = {3, 0};
    static const u8 f0fs[] = {0, 0x05, 0x80};
    static const u8 f0ds[] = {0, 7};
    /* D_800C1CAA, CA6, CA8. Each selected source reaches both signed endpoints. */
    static const s16 caas[][3] = {
        {0, 0, 0}, {-5, (s16)0x8001, 0}, {0x123, 0, 7}, {0, 3, -2},
        {0, -32768, 32767}, {0, 32767, -32768}
    };
    u8 save_rec[EI_SIZE], save_pl[EI_PSIZE], save_fl[EI_FSIZE], save_st[2], save_states[12];
    u8 in_r[EI_SIZE], in_p[EI_PSIZE], in_f[EI_FSIZE];
    unsigned s, m, a, pos, rt, k, h, d, g, i;
    memcpy(save_rec, ps1ram + EI_BASE, EI_SIZE); memcpy(save_pl, ps1ram + EI_PLAYER, EI_PSIZE);
    memcpy(save_fl, ps1ram + EI_FLAGS, EI_FSIZE); memcpy(save_st, ps1ram + EI_STAGE, 2); memcpy(save_states, ps1ram + c->states, 12);
    for (i = 0; i < 3; i++) ei_w32(ps1ram + c->states, 4 * i, EI_FN0 + 4 * i);
    pc_r4_install(&ft);
    ft_gen_hook = ei_generic; ft_hook_RotMatrixYXZ = ei_rot; ft_hook_func_80048EA4 = ei_height; ft_hook_func_8001A050 = ei_sound;
    for (s = 0; s < 8; s++) for (m = 0; m < 6; m++) for (a = 0; a < 2; a++) for (pos = 0; pos < 3; pos++) for (rt = 0; rt < 3; rt++)
    for (k = 0; k < 2; k++) for (h = 0; h < 3; h++) for (d = 0; d < 2; d++) for (g = 0; g < sizeof(caas) / sizeof(caas[0]); g++) {
        for (i = 0; i < EI_SIZE; i++) ei_r[i] = (u8)(i * 29 + s + 3 * g);
        for (i = 0; i < EI_PSIZE; i++) ei_p[i] = (u8)(i * 13 + m + h);
        for (i = 0; i < EI_FSIZE; i++) ei_f[i] = (u8)(i * 7 + 0x40);
        ei_r[EI_REC + 5] = f05s[m]; ei_r[EI_REC + 0xF] = f0fs[h];
        ei_w16(ei_r, EI_REC + 0x38, 0x8123); ei_w16(ei_r, EI_REC + 0x3A, 0xF00D); ei_w16(ei_r, EI_REC + 0x3C, 0x0456);
        ei_w16(ei_p, 0x14, 0x8123 + (pos == 1)); ei_w16(ei_p, 0x18, 0x0456 + (pos == 2));
        ei_p[8] = (u8)(k + 1); /* the kind before the call: never 3, so only the reload after it can stop the arm */
        ei_w16(ei_f, 4, (u32)ca4s[a]); ei_w16(ei_f, 0xA, (u32)caas[g][0]); ei_w16(ei_f, 6, (u32)caas[g][1]); ei_w16(ei_f, 8, (u32)caas[g][2]);
        ei_f0d_after = f0ds[d]; ei_kind_after = kinds[k];
        memcpy(in_r, ei_r, EI_SIZE); memcpy(in_p, ei_p, EI_PSIZE); memcpy(in_f, ei_f, EI_FSIZE);
        ei_count = ei_cursor = 0;
        ei_model(c, stages[s], rets[rt], (s32)(0x7FFF1234 - (s32)(s * 0x10001)));
        memcpy(ps1ram + EI_BASE, in_r, EI_SIZE); memcpy(ps1ram + EI_PLAYER, in_p, EI_PSIZE); memcpy(ps1ram + EI_FLAGS, in_f, EI_FSIZE);
        memcpy(ps1ram + EI_STAGE, &stages[s], 2);
        c->fn((StgRec *)(ps1ram + EI_BASE + EI_REC));
        FT_CHECK(ei_cursor == ei_count);
        FT_CHECK(memcmp(ps1ram + EI_BASE, ei_r, EI_SIZE) == 0);
        FT_CHECK(memcmp(ps1ram + EI_PLAYER, ei_p, EI_PSIZE) == 0);
        FT_CHECK(memcmp(ps1ram + EI_FLAGS, ei_f, EI_FSIZE) == 0);
    }
    ft_gen_hook = NULL; ft_hook_RotMatrixYXZ = NULL; ft_hook_func_80048EA4 = NULL; ft_hook_func_8001A050 = NULL;
    pc_r4_install(NULL);
    memcpy(ps1ram + EI_BASE, save_rec, EI_SIZE); memcpy(ps1ram + EI_PLAYER, save_pl, EI_PSIZE);
    memcpy(ps1ram + EI_FLAGS, save_fl, EI_FSIZE); memcpy(ps1ram + EI_STAGE, save_st, 2); memcpy(ps1ram + c->states, save_states, 12);
    FT_CHECK(memcmp(ps1ram + EI_BASE, save_rec, sizeof(save_rec)) == 0);
    FT_CHECK(memcmp(ps1ram + EI_PLAYER, save_pl, sizeof(save_pl)) == 0);
    FT_CHECK(memcmp(ps1ram + EI_FLAGS, save_fl, sizeof(save_fl)) == 0);
    FT_CHECK(memcmp(ps1ram + EI_STAGE, save_st, sizeof(save_st)) == 0);
    FT_CHECK(memcmp(ps1ram + c->states, save_states, sizeof(save_states)) == 0);
}

#endif
