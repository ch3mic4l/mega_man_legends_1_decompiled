/* DATA-OK: scripted region selection cases, derived from the original assembly. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "r4.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include "ovl/st0e_decls.h"
#include <stdint.h>
#include <string.h>
void st0e__St0e_select_prompt_zone(StgRec *);
extern u32 St0e_prompt_zone_conditions[], St0e_prompt_zone_flags[];
#define REC 0x1e0000u
#define HANDLER 0x1d854u
static int hit, nbox, gate, flagged, index_after, index_flag, nh, nf;
static StgRec *active;
static long long box_hook(int k, long long a, long long b, long long c) {
    (void)c;
    FT_CHECK(k == FTG_ST0E_ECB0);
    FT_CHECK((void *)(intptr_t)a == active);
    FT_CHECK((void *)(intptr_t)b == St0e_prompt_zone_boxes + nbox * 4);
    return nbox++ == hit;
}
static s32 handler(StgRec *r) {
    FT_CHECK(r == active);
    nh++;
    r->f0C = index_after;
    return gate;
}
static s32 flag_hook(u32 n) {
    nf++;
    FT_CHECK(n == *PS1_P(u32, PS1_A(St0e_prompt_zone_flags) + (u32)(index_after * 4)));
    active->f0C = index_flag;
    return flagged;
}
static const Ps1FnEntry entries[] = {{PS1_KSEG0_BASE + HANDLER, (void (*)(void))handler}};
static const char *const names[] = {"st0e_condition"};
static const Ps1FnTable table = {entries, names, 1, NULL, 0};
void functest_st0e_St0e_select_prompt_zone(void) {
    u8 saved[sizeof(StgRec)]; u32 save_table[6];
    s8 stage = D_800C1B62[0]; u16 mask = D_800C1C84;
    PL_WORK *player = (PL_WORK *)Player_work;
    s16 x = player->pos.x, z = player->pos.z;
    FtGenHook *old = ft_gen_hook; FtFlagQuery *oldflag = ft_hook_Sce_flag_test;
    StgRec *r = (StgRec *)(ps1ram + REC); StgRec want;
    int h, g, f, block, bad, n, shift;
    memcpy(saved, r, sizeof saved); memcpy(save_table, St0e_prompt_zone_conditions, sizeof save_table);
    for (n = 0; n < 6; n++) St0e_prompt_zone_conditions[n] = PS1_KSEG0_BASE + HANDLER;
    ft_gen_hook = box_hook; ft_hook_Sce_flag_test = flag_hook; pc_r4_install(&table); active = r;
    /* SRAV uses the low five bits of every signed-byte callback result. */
    for (shift = -128; shift < 128; shift++)
    for (h = -1; h < 6; h++) for (g = 0; g < 2; g++) for (f = 0; f < 2; f++) for (block = 0; block < 2; block++) for (bad = 0; bad < 3; bad++) {
        memset(r, 0x57, sizeof *r); want = *r;
        D_800C1B62[0] = bad == 1 ? 2 : 3;
        D_800C1C84 = bad == 2 ? 0x3f : (block && h >= 0 ? 1u << h : 0);
        player->pos.x = -1025; player->pos.z = 16383;
        hit = h; gate = g; flagged = f; index_after = g && f ? -1 : (h + 2) % 6; index_flag = shift;
        nh = nf = nbox = 0;
        if (bad) want.f08 = 2;
        else {
            want.f0C = h; want.pos.x = -3; want.pos.z = 31;
            if (h >= 0 && !block) {
                want.f0C = index_after;
                if (g) {
                    want.f0C = index_flag;
                    if (!f) { want.f09 = (u8)index_flag % 32 < 2 ? 1 : 2; want.state = 0; }
                }
            }
        }
        st0e__St0e_select_prompt_zone(r);
        FT_CHECK(memcmp(r, &want, sizeof want) == 0);
        FT_CHECK(nbox == (bad ? 0 : h < 0 ? 6 : h + 1));
        FT_CHECK(nh == (!bad && h >= 0 && !block));
        FT_CHECK(nf == (!bad && h >= 0 && !block && g));
    }
    pc_r4_install(NULL); ft_gen_hook = old; ft_hook_Sce_flag_test = oldflag;
    memcpy(r, saved, sizeof saved); memcpy(St0e_prompt_zone_conditions, save_table, sizeof save_table);
    D_800C1B62[0] = stage; D_800C1C84 = mask; player->pos.x = x; player->pos.z = z;
}
