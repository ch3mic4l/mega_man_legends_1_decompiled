/* DATA-OK: synthetic records, dispatch rows and addresses, no game data.
 * Asm model: full position/fixed/rotation copies, +AD latch, three-argument
 * dispatch and 19114, animation restart/step on reloaded +AC/+AD, then
 * the reloaded sub-record +12 gate. Every valid dispatch slot, both gates,
 * signed halfword edges and callback writes; complete PS1-layout images. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st1a__MainGate_step_kind_13_sub_1_actor(ObjHdr *);
extern u32 St1a_scene_synced_actor_states[];
#define REC 0x140000u
#define SIZE (sizeof(StgRec) + 32)
#define HBASE (PS1_KSEG0_BASE + 0x12000u)
#define HANDLER 71100
#define UPDATE FTG_SOLSW109_ST1A_9114
static u8 expected[SIZE];
static unsigned count, seen, mutation, equal, slot;
static u8 animation, step_gate, tail_gate;
static u16 parameter;
typedef struct { int kind; long long b, c; u8 bytes[SIZE]; } Event;
static Event events[4];
static void effect(u8 *p, int kind) {
    if (!mutation) return;
    p[16 + 8] ^= 0x80; p[16 + 0x54] ^= 0x5A;
    if (kind >= HANDLER && kind < HANDLER + 3) {
        p[16 + 0xAC] ^= 0x80; p[16 + 0xAD] ^= 0x7F;
        p[16 + 0x4F2] = (u8)(step_gate ^ 0x80);
    } else if (kind == UPDATE) {
        p[16 + 0xAC] = animation; p[16 + 0xAD] = equal ? animation : (u8)(animation ^ 0x80);
        memcpy(p + 16 + 0x4E2, &parameter, 2); /* PS1-layout */ p[16 + 0x4F2] = step_gate;
    } else {
        p[16 + 0x4F2] = tail_gate; p[16 + 0xAC] ^= 0x71; p[16 + 0xAD] ^= 0x37;
        p[16 + 0x4E2] ^= 0x80;
    }
}
static void emit(int kind, long long b, long long c) {
    FT_CHECK(count < 4); if (count >= 4) return;
    events[count].kind = kind; events[count].b = b; events[count].c = c;
    memcpy(events[count].bytes, expected, SIZE); effect(expected, kind); count++;
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(seen < count); if (seen >= count) return 0;
    FT_CHECK(kind == events[seen].kind && a == (intptr_t)(ps1ram + REC));
    FT_CHECK(b == events[seen].b && c == events[seen].c);
    FT_CHECK(memcmp(ps1ram + REC - 16, events[seen].bytes, SIZE) == 0);
    effect(ps1ram + REC - 16, kind); seen++; return 0;
}
static void h0(StgRec *r, void *scene, void *sub) { hook(HANDLER, (intptr_t)r, (intptr_t)scene, (intptr_t)sub); }
static void h1(StgRec *r, void *scene, void *sub) { hook(HANDLER + 1, (intptr_t)r, (intptr_t)scene, (intptr_t)sub); }
static void h2(StgRec *r, void *scene, void *sub) { hook(HANDLER + 2, (intptr_t)r, (intptr_t)scene, (intptr_t)sub); }
static const Ps1FnEntry entries[] = {{HBASE, (void (*)(void))h0}, {HBASE + 4, (void (*)(void))h1}, {HBASE + 8, (void (*)(void))h2}};
static const char *const names[] = {"solsw109_h0", "solsw109_h1", "solsw109_h2"};
static const Ps1FnTable table = {entries, names, 3, NULL, 0};
static void model(void) {
    u16 value;
    memcpy(expected + 16 + 0x2C, expected + 16 + 0x14, 8);
    memcpy(expected + 16 + 0x34, expected + 16 + 0x1C, 16);
    memcpy(expected + 16 + 0x5C, expected + 16 + 0x54, 8);
    expected[16 + 0xAD] = expected[16 + 0xAC];
    emit(HANDLER + (int)slot, (intptr_t)(ps1ram + 0xC4C48), (intptr_t)(ps1ram + REC + 0x4E0));
    emit(UPDATE, (intptr_t)(ps1ram + REC + 0x4E0), 0);
    memcpy(&value, expected + 16 + 0x4E2, 2);
    if (expected[16 + 0xAC] != expected[16 + 0xAD]) emit(FTG_22A8, expected[16 + 0xAC], (s16)value);
    else emit(FTG_2488, 0, 0);
    if (expected[16 + 0x4F2]) emit(FTG_C8CC, 0x80, 0x200);
}
void functest_st1a_MainGate_step_kind_13_sub_1_actor(void) {
    static const u8 values[] = {0, 1, 127, 128, 255};
    static const u16 halves[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    u8 saved[SIZE]; u32 saved_table[3], test_table[3]; FtGenHook *old = ft_gen_hook;
    unsigned a, p, g, t, i;
    int old_wrap = ft_solsw109_wrap;
    memcpy(saved, ps1ram + REC - 16, SIZE); memcpy(saved_table, St1a_scene_synced_actor_states, sizeof(saved_table));
    for (i = 0; i < 3; i++) test_table[i] = HBASE + i * 4;
    memcpy(St1a_scene_synced_actor_states, test_table, sizeof(test_table)); pc_r4_install(&table); ft_gen_hook = hook; ft_solsw109_wrap = 1;
    for (mutation = 0; mutation < 2; mutation++) for (slot = 0; slot < 3; slot++) for (equal = 0; equal < 2; equal++)
    for (a = 0; a < sizeof(values); a++) for (p = 0; p < sizeof(halves) / sizeof(halves[0]); p++)
    for (g = 0; g < sizeof(values); g++) for (t = 0; t < sizeof(values); t++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + slot * 71 + a * 13 + p * 7 + (i >> 4) * 11);
        expected[16 + 8] = (u8)slot; expected[16 + 0xAC] = animation = values[a];
        expected[16 + 0x4F2] = step_gate = values[g]; tail_gate = values[t]; parameter = halves[p];
        memcpy(expected + 16 + 0x4E2, &parameter, 2); memcpy(ps1ram + REC - 16, expected, SIZE);
        count = seen = 0; model(); st1a__MainGate_step_kind_13_sub_1_actor((ObjHdr *)(ps1ram + REC));
        FT_CHECK(seen == count && memcmp(ps1ram + REC - 16, expected, SIZE) == 0);
        FT_CHECK(memcmp(St1a_scene_synced_actor_states, test_table, sizeof(test_table)) == 0);
    }
    ft_solsw109_wrap = old_wrap; ft_gen_hook = old; pc_r4_install(NULL); memcpy(St1a_scene_synced_actor_states, saved_table, sizeof(saved_table));
    memcpy(ps1ram + REC - 16, saved, SIZE);
}
