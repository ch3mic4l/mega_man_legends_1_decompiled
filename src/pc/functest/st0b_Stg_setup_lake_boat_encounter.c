/* DATA-OK: synthetic stage records and assembly-derived setup values. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <string.h>
#include <stdint.h>

void st0b__Stg_setup_lake_boat_encounter(StgRec *);
static u8 saved_ram[PS1_RAM_SIZE];
static u32 flags;
static int setflag, start, sound16, sound256, spawn1, spawn2;
static s32 flag_hook(u32 n) { return (flags >> (n - 0x1B)) & 1; }
static long long hook(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    if (kind == FTG_DA8C) { FT_CHECK(a == 0x1C); setflag++; }
    if (kind == FTG_17C30) { FT_CHECK(a == 2); start++; }
    if (kind == FTG_A008) { if (a == 0x10) sound16++; if (a == 0x100) sound256++; }
    if (kind == FTG_ST0B_7938) { FT_CHECK((u8 *)(intptr_t)a == ps1ram + 0x150000); spawn1++; }
    if (kind == FTG_ST0B_7A74) spawn2++;
    return 0;
}
static void wr16(u32 off, u16 v) { memcpy(ps1ram + off, &v, 2); }
static void wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static u16 rd16(u32 off) { u16 v; memcpy(&v, ps1ram + off, 2); return v; }
static u32 rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
void functest_st0b_Stg_setup_lake_boat_encounter(void) {
    const u32 r = 0x150000, tab = 0x151000, obj = 0x152000, pl = 0x0B51B0;
    u32 f; int gate;
    memcpy(saved_ram, ps1ram, PS1_RAM_SIZE);
    ft_hook_Sce_flag_test = flag_hook; ft_gen_hook = hook;
    for (f = 0; f < 8; f++) for (gate = 0; gate < 3; gate++) {
        unsigned kind = !(f & 1) ? 0 : !(f & 2) ? 1 : 2;
        memset(ps1ram + r, 0xA5, 0x200); memset(ps1ram + pl, 0x5A, 0x5F4);
        ps1ram[r + 6] = 0x85;
        ps1ram[0x0C1B62] = gate == 1 ? 4 : 5; ps1ram[0x0C4C48] = gate == 2;
        wr32(0x098928, PS1_A(ps1ram + tab)); wr32(tab + 0x48, PS1_A(ps1ram + obj));
        ps1ram[obj + 8] = 0x13; ps1ram[obj + 0xA] = 0x77;
        wr16(0x0C1B6C, 0x1234); wr16(0x0C1B6E, 0x5678); wr16(0x0C1C84, 0x9876);
        wr32(0x120364, 0x12345678); flags = f; setflag = start = sound16 = sound256 = spawn1 = spawn2 = 0;
        st0b__Stg_setup_lake_boat_encounter((StgRec *)(ps1ram + r));
        if ((f & 4) || gate == 1) {
            FT_CHECK(ps1ram[r + 8] == 2); FT_CHECK(spawn1 == 0 && sound256 == 0);
        } else if (gate == 2) {
            FT_CHECK(ps1ram[r + 8] == 0xA5); FT_CHECK(spawn1 == 0 && sound256 == 0);
        } else {
            FT_CHECK(ps1ram[r + 3] == kind && ps1ram[r + 8] == 1 && ps1ram[r + 9] == kind * 2);
            FT_CHECK(ps1ram[r + 0xA] == 0 && ps1ram[r + 0xB] == 0 && ps1ram[r + 0xC] == 0);
            FT_CHECK(ps1ram[r + 6] == 0xA5 && rd32(r + 0x1C) == 0);
            FT_CHECK(rd16(0x0C1B6E) == 0x130 && rd16(0x0C1C84) == 0);
            FT_CHECK(rd16(0x0C1B6C) == (kind == 1 ? 0x1234 : 0x130));
            FT_CHECK(setflag == (kind == 1) && start == (kind == 1));
            FT_CHECK(sound16 == (kind != 0) && sound256 == 1 && spawn1 == 1 && spawn2 == (kind != 0));
            FT_CHECK(ps1ram[pl] == 0x5B && ps1ram[pl + 0x449] == 0xFF);
            FT_CHECK(rd16(pl + 0x14) == (kind ? 0xA00 : 0x3200));
            FT_CHECK(rd16(pl + 0x16) == (u16)-0x262 && rd16(pl + 0x18) == (kind ? (u16)-0x2000 : 0x400));
            FT_CHECK(rd16(pl + 0x56) == (kind ? 0x600 : 0x400));
            FT_CHECK(rd16(pl + 0x54) == 0 && rd16(pl + 0x58) == 0);
            FT_CHECK(rd32(pl + 0x1C) == ((u32)rd16(pl + 0x14) << 16));
            FT_CHECK(rd32(pl + 0x20) == ((u32)rd16(pl + 0x16) << 16));
            FT_CHECK(rd32(pl + 0x24) == ((u32)rd16(pl + 0x18) << 16));
            FT_CHECK(memcmp(ps1ram + pl + 0x14, ps1ram + pl + 0x2C, 8) == 0);
            FT_CHECK(memcmp(ps1ram + pl + 0x1C, ps1ram + pl + 0x34, 16) == 0);
            FT_CHECK(memcmp(ps1ram + pl + 0x54, ps1ram + pl + 0x5C, 8) == 0);
            FT_CHECK(ps1ram[pl + 0x76] == 1 && ps1ram[pl + 0x74] == 0 && rd32(pl + 0xC0) == 0x12345678);
            FT_CHECK(ps1ram[0x0A395E] == 1 && ps1ram[0x0C1B93] == 1);
            FT_CHECK(ps1ram[0x0BBE2C] == 3 && ps1ram[0x0BBE38] == 0x77 && ps1ram[0x0BBE39] == 1);
        }
    }
    ft_hook_Sce_flag_test = NULL; ft_gen_hook = NULL; memcpy(ps1ram, saved_ram, PS1_RAM_SIZE);
}
