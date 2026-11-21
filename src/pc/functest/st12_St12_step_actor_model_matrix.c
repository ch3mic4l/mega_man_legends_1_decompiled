/* DATA-OK: synthetic records and table entries; expectations follow the original instructions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include <string.h>

void st12__St12_step_actor_model_matrix(ObjHdr *rec);
#define REC 0x140000u
#define TABLE 0x108b94u
#define ANGLE 0x108ba0u
#define CB0 ((1u << 31) + 0x11000u)
#define CB1 ((1u << 31) + 0x11100u)
#define SIZE 0x100u
static unsigned events[4], n, observed_kind;
static u16 expected_x, expected_y;
static u8 snap[SIZE];
static long long gen(int kind, long long a, long long b, long long c) {
    (void)c;
    FT_CHECK(kind == FTG_F9C4 && a == (long long)(ps1ram + REC));
    observed_kind = *(u8 *)b;
    events[n++] = 1;
    ps1ram[REC + 8] = 0x80;
    return 0;
}
static void rot(SVECTOR *v, MATRIX *m) {
    u8 identity[sizeof(MATRIX)] = {0};
    identity[1] = identity[9] = identity[17] = 0x10;
    FT_CHECK((u16)v->vx == expected_x && (u16)v->vy == expected_y && v->vz == 0);
    FT_CHECK(memcmp(m, identity, sizeof(identity)) == 0);
    FT_CHECK(memcmp(ps1ram + REC + 0x18, identity, sizeof(identity)) == 0);
    events[n++] = 2;
    m->m[0][0] = 0x3456;
}
static MATRIX *mul(MATRIX *a, MATRIX *b) {
    FT_CHECK((u8 *)a == ps1ram + REC + 0x18 && b->m[0][0] == 0x3456);
    events[n++] = 3;
    a->m[1][1] = 0x1234;
    ps1ram[REC + 9] = 1;
    return a;
}
static void handler0(StgRec *r) { (void)r; events[n++] = 5; }
static void handler1(StgRec *r) {
    FT_CHECK((u8 *)r == ps1ram + REC);
    memcpy(snap, r, SIZE); events[n++] = 4;
}
_Static_assert(FT_SAME_TYPE(handler0, *(StgFn *)0), "handler0 type");
_Static_assert(FT_SAME_TYPE(handler1, *(StgFn *)0), "handler1 type");
static const Ps1FnEntry entries[] = {{CB0, (void (*)(void))handler0}, {CB1, (void (*)(void))handler1}};
static const char *const names[] = {"st12_test0", "st12_test1"};
static const Ps1FnTable table = {entries, names, 2, NULL, 0};
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st12_St12_step_actor_model_matrix(void) {
    u8 saved[SIZE], saved_table[24], expected[SIZE];
    unsigned state, kind, j;
    memcpy(saved, ps1ram + REC, SIZE); memcpy(saved_table, ps1ram + TABLE, sizeof(saved_table));
    pc_r4_install(&table); ft_gen_hook = gen; ft_hook_RotMatrixYXZ = rot; ft_hook_MulMatrix = mul;
    for (state = 0; state < 4; state++) for (kind = 0; kind < 3; kind++) {
        for (j = 0; j < SIZE; j++) expected[j] = (u8)(j * 37u + state * 11u + kind);
        expected[3] = kind; expected[8] = state; expected[9] = 0;
        w16(expected + 0xc, 0x8217u + kind);
        memcpy(ps1ram + REC, expected, SIZE);
        w32(ps1ram + TABLE, CB0); w32(ps1ram + TABLE + 4, CB1);
        w32(ps1ram + ANGLE + kind * 4, 0xdead0234u + kind);
        expected_x = 0x8217u + kind; expected_y = 0x234u + kind;
        if (state == 0) { expected[8] = 0x81; w32(expected + 0x40, 0x808080); }
        if (state == 1) {
            memset(expected + 0x18, 0, sizeof(MATRIX));
            w16(expected + 0x18, 0x1000); w16(expected + 0x20, 0x1234); w16(expected + 0x28, 0x1000);
            expected[9] = 1;
        }
        n = 0; observed_kind = 999;
        st12__St12_step_actor_model_matrix((ObjHdr *)(ps1ram + REC));
        FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
        if (state == 0) FT_CHECK(n == 1 && events[0] == 1 && observed_kind == kind);
        else if (state == 1) {
            FT_CHECK(n == 3 && events[0] == 2 && events[1] == 3 && events[2] == 4);
            FT_CHECK(memcmp(snap, expected, SIZE) == 0);
        } else FT_CHECK(n == 0);
    }
    ft_gen_hook = NULL; ft_hook_RotMatrixYXZ = NULL; ft_hook_MulMatrix = NULL; pc_r4_install(NULL);
    memcpy(ps1ram + REC, saved, SIZE); memcpy(ps1ram + TABLE, saved_table, sizeof(saved_table));
}
