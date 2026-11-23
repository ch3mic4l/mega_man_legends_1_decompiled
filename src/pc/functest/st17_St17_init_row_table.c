/* DATA-OK: synthetic state. Asm BD0..CE8: init, three eight-byte rows,
 * the two x adjustments, allocator, then a reloaded byte increment. */
#include "st17_ftcov1o.h"
#include "ovl/stgrec.h"
void st17__St17_init_row_table(StgRec *, u8 *);
#define BLOCK 0x1D1000u
static u8 expected_block[0x70];
static long long hook(int k,long long a,long long b,long long c) {
    if(k==FTG_ST17_ROW) FT_CHECK(memcmp(ps1ram+BLOCK,expected_block,sizeof expected_block)==0);
    return o_hook(k,a,b,c);
}
void functest_st17_St17_init_row_table(void) {
    for(int mode=0;mode<4;mode++) {
        o_begin(mode==3?0xFF:0,mode&1);
        o_sh(o_expected,0x14,mode&2?0x8001:0x7FFF);
        o_sh(o_expected,0x16,mode&2?0x8000:0x7FFF);
        memset(ps1ram+BLOCK-16,0xA6,sizeof expected_block+32);
        memset(ps1ram+BLOCK,0x67,sizeof expected_block);
        memset(expected_block,0x67,sizeof expected_block);
        o_start(); ft_gen_hook=hook; ft_hook_st06_Stg_step_actor_motion_snapshot=hook;
        o_expected[0]|=0x42; o_call(FTG_F9EC,0,0); o_scale(0x200);
        o_sh(expected_block,4,1);
        for(unsigned i=0;i<3;i++) {
            unsigned off=i*8;
            o_sh(expected_block,off+0xC,o_h(o_expected,0x14));
            o_sh(expected_block,off+0xE,o_h(o_expected,0x16));
            o_sh(expected_block,off+0x10,0x200); o_sh(expected_block,off+0x24,0);
            o_sh(expected_block,off+0x26,o_h(o_expected,0x16)-200);
            o_sh(expected_block,off+0x28,((int)i-1)*400-200);
            o_sw(expected_block,off+0x3C,0); o_sw(expected_block,off+0x40,0);
        }
        o_sh(expected_block,0xC,o_h(expected_block,0xC)-0x100);
        o_sh(expected_block,0x14,o_h(expected_block,0x14)+0x100);
        o_call(FTG_ST17_ROW,0,o_ptr(ps1ram+BLOCK+0xC)); o_expected[8]++;
        st17__St17_init_row_table((StgRec *)o_rec(),ps1ram+BLOCK);
        o_finish(); FT_CHECK(memcmp(ps1ram+BLOCK,expected_block,sizeof expected_block)==0);
        for(unsigned i=0;i<16;i++) {
            FT_CHECK(ps1ram[BLOCK-16+i]==0xA6);
            FT_CHECK(ps1ram[BLOCK+sizeof expected_block+i]==0xA6);
        }
    }
}
