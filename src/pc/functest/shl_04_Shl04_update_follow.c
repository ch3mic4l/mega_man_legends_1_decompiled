/* DATA-OK: synthetic near-object fields and the assembly's branch/call trace. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void shl_04__Shl04_update_follow(StgRec *rec);
#define REC 0x140000u
#define OBJ 0x150000u
#define LIMIT 0x89AB6u
#define RSIZE 0x400u
#define OSIZE 0x51Cu
static int events[12], n, hit;
static u8 before_rot;
static u8 *near_get(s32 id) {
    FT_CHECK(id == -5); events[n++] = 1;
    return ps1ram + OBJ;
}
static long long gen(int k, long long a, long long b, long long c) {
    if (k == FTG_37694) {
        FT_CHECK(a == (long long)(intptr_t)(ps1ram + REC) && b == 0x80 && c == 0);
        events[n++] = 2; return hit;
    }
    /* The assembly calls the empty hit step before sound 0x125. */
    if (k == FTG_SHL04_8ADC) {
        FT_CHECK(a == (long long)(intptr_t)(ps1ram + REC) && b == 1 && c == 0);
        events[n++] = 3;
    } else if (k == FTG_A008) {
        FT_CHECK(b == 0 && c == 0); events[n++] = (int)a;
    } else if (k == FTG_SHL04_8AE4) {
        SVECTOR *v = (SVECTOR *)(intptr_t)b;
        FT_CHECK(a == (long long)(intptr_t)(ps1ram + OBJ));
        FT_CHECK(v->vx == 0 && v->vy == ((before_rot & 7) << 9) && v->vz == 0);
        events[n++] = 4;
    } else if (k == FTG_SHL04_89F8) {
        FT_CHECK(a == (long long)(intptr_t)(ps1ram + REC));
        FT_CHECK(ps1ram[REC + 0xB] == (u8)(before_rot - 1)); events[n++] = 5;
    } else FT_CHECK(0);
    return 0;
}
static void pool(int kind, long long a) {
    FT_CHECK(kind == FTP_1930 && a == (long long)(intptr_t)(ps1ram + REC)); events[n++] = 6;
}
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
void functest_shl_04_Shl04_update_follow(void) {
    u8 saved_r[RSIZE], saved_o[OSIZE], exp_r[RSIZE], exp_o[OSIZE], saved_limit;
    unsigned mode, h, i, count; int wanted[12];
    memcpy(saved_r, ps1ram + REC, RSIZE); memcpy(saved_o, ps1ram + OBJ, OSIZE);
    saved_limit = ps1ram[LIMIT]; ps1ram[LIMIT] = 10;
    ft_hook_Pool_record_of_id = near_get; ft_gen_hook = gen; ft_hook_pool = pool;
    for (mode = 0; mode < 7; mode++) for (h = 0; h < 2; h++) {
        for (i = 0; i < RSIZE; i++) exp_r[i] = (u8)(i * 17u + mode);
        for (i = 0; i < OSIZE; i++) exp_o[i] = (u8)(i * 13u + h);
        exp_r[0xC] = (u8)-5; exp_r[0xB] = 0xA8 + mode; before_rot = exp_r[0xB];
        exp_o[0x170] = mode == 0 ? 3 : 4; exp_o[0x100] = mode == 2 ? 11 : 10;
        exp_o[0x174] = mode == 3 ? 0 : 1;
        w16(exp_o + 0x51A, mode == 1 ? 0 : mode == 5 ? 0x7FFF : mode == 6 ? 0x8000 : 2);
        w16(exp_o + 0x3C0, 0x8000); w16(exp_o + 0x3C2, 300); w16(exp_o + 0x3C4, 0x7FFF);
        w16(exp_o + 0x3C8, 0x7FFF); w16(exp_o + 0x3CA, (u16)-400); w16(exp_o + 0x3CC, 0x8000);
        memcpy(ps1ram + REC, exp_r, RSIZE); memcpy(ps1ram + OBJ, exp_o, OSIZE);
        w16(exp_r + 0x14, (u16)(32767 + (32767 - (-32768)) * 4));
        w16(exp_r + 0x16, (u16)(-400 + (-400 - 300) * 4));
        w16(exp_r + 0x18, (u16)(-32768 + (-32768 - 32767) * 4));
        if (mode != 0 && mode != 1 && mode != 5) w16(exp_o + 0x51A, mode == 6 ? 0x7FFF : 1);
        count = 0; wanted[count++] = 1; wanted[count++] = 2; hit = h; n = 0;
        if (h) { wanted[count++] = 3; wanted[count++] = 0x125; }
        if (mode <= 3) { if (mode != 0) wanted[count++] = 0x124; wanted[count++] = 6; }
        else { wanted[count++] = 4; wanted[count++] = 5; exp_r[0xB]--; }
        shl_04__Shl04_update_follow((StgRec *)(ps1ram + REC));
        FT_CHECK(n == (int)count && memcmp(events, wanted, count * sizeof(int)) == 0);
        FT_CHECK(memcmp(ps1ram + REC, exp_r, RSIZE) == 0);
        FT_CHECK(memcmp(ps1ram + OBJ, exp_o, OSIZE) == 0);
    }
    ft_hook_Pool_record_of_id = NULL; ft_gen_hook = NULL; ft_hook_pool = NULL;
    memcpy(ps1ram + REC, saved_r, RSIZE); memcpy(ps1ram + OBJ, saved_o, OSIZE); ps1ram[LIMIT] = saved_limit;
}
