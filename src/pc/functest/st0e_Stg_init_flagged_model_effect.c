/* DATA-OK: invented RAM and model tables. MIPS oracle: word
 * stores at 30/34, flag 62D restores sixteen eight-byte colours; kind 3
 * sets that flag. Save colours and twenty-five vertex y halfwords, then
 * map tile, copy its node word over C..F and look up the HED word.
 * Full RAM and call snapshots catch ordering and untouched-byte errors. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
#define R 0x140000u
#define MODEL 0x150000u
#define BLOCK 0x151000u
#define VTX 0x152000u
#define COLOURS 0x153000u
#define CACHE 0x110CF4u
#define VERTCACHE 0x110F42u
#define IDX 0x15C000u
static u8 saved[PS1_RAM_SIZE], want[PS1_RAM_SIZE], snap[5][PS1_RAM_SIZE];
static unsigned calls, kind, restored, tile, node, hed;
void st0e__Stg_init_flagged_model_effect(StgRec *);
static void word(u8 *p,u32 v){memcpy(p,&v,4);}
static void half(u8 *p,u16 v){memcpy(p,&v,2);}
static void check(unsigned n){FT_CHECK(memcmp(ps1ram,snap[n],PS1_RAM_SIZE)==0);}
static long long gen(int k,long long a,long long b,long long c){
    (void)c;
    if(k==FTG_F9C4){FT_CHECK(calls++==0&&(u8 *)(intptr_t)a==ps1ram+R&&(u8 *)(intptr_t)b==ps1ram+R+3);check(0);}
    else{FT_CHECK(k==FTG_DA8C&&a==0x62D&&kind==3&&calls++==2);check(2);}
    return 0;
}
static s32 flag(u32 n){FT_CHECK(n==0x62D&&calls++==1);check(1);return restored;}
static s32 cell(s16 *p){FT_CHECK((u8 *)p==ps1ram+R+0x38&&calls++==(kind==3?3:2));check(3);return tile;}
static s32 lookup(s32 k){FT_CHECK(k==0x12345678&&calls++==(kind==3?4:3));check(4);return hed;}
void functest_st0e_Stg_init_flagged_model_effect(void){
    FtGenHook *oldgen=ft_gen_hook;FtFlagQuery *oldflag=ft_hook_Sce_flag_test;
    FtCell *oldcell=ft_hook_Map_cell_tile;FtLookup *oldlookup=ft_hook_Stage_hed_find_node;
    unsigned f,k,i,j;
    memcpy(saved,ps1ram,sizeof(saved));ft_gen_hook=gen;ft_hook_Sce_flag_test=flag;
    ft_hook_Map_cell_tile=cell;ft_hook_Stage_hed_find_node=lookup;
    for(kind=0;kind<4;++kind)for(f=0;f<2;++f)for(k=0;k<16;++k){
        restored=f;tile=k;node=0x12345678u+k*0x1020304u;hed=0x89ABCDEFu+k;
        for(i=0;i<sizeof(StgRec);++i)ps1ram[R+i]=(u8)(i*13+k*7);
        ps1ram[R+3]=kind;word(ps1ram+R+0x14,PS1_A(ps1ram+MODEL));
        word(ps1ram+MODEL+0x70,PS1_A(ps1ram+BLOCK));word(ps1ram+BLOCK+0x24,PS1_A(ps1ram+VTX));
        word(ps1ram+BLOCK+0x1C,PS1_A(ps1ram+COLOURS));word(ps1ram+IDX+tile*12+8,node);
        word(ps1ram+0x110698,0x12345678);
        for(i=0;i<16;++i)for(j=0;j<12;++j)ps1ram[COLOURS+i*12+j]=(u8)(i*17+j+k);
        for(i=0;i<512;++i)ps1ram[CACHE+i]=(u8)(i*7+k*3);
        for(i=0;i<25;++i)for(j=0;j<4;++j)half(ps1ram+VTX+i*8+j*2,(u16)(i*911+j*71+k));
        memcpy(want,ps1ram,sizeof(want));word(want+R+0x30,0x400);word(want+R+0x34,0);want[R]|=6;
        memcpy(snap[0],want,sizeof(want));word(want+R+0x40,0x02808080);memcpy(snap[1],want,sizeof(want));
        if(f)for(i=0;i<16;++i)memcpy(want+COLOURS+i*12,want+CACHE+kind*128+i*8,8);
        memcpy(snap[2],want,sizeof(want));
        for(i=0;i<16;++i)memcpy(want+CACHE+kind*128+i*8,want+COLOURS+i*12,8);
        for(i=0;i<25;++i)memcpy(want+VERTCACHE+kind*50+i*2,want+VTX+i*8+2,2);
        want[R+0xA]=(u8)((kind-1)*16);memcpy(snap[3],want,sizeof(want));
        word(want+R+0x44,tile);word(want+R+0xC,node);memcpy(snap[4],want,sizeof(want));
        word(want+R+0x2C,hed);want[R+8]=1;want[R+9]=want[R+0xB]=0;
        calls=0;st0e__Stg_init_flagged_model_effect((StgRec *)(ps1ram+R));
        FT_CHECK(calls==(kind==3?5:4));FT_CHECK(memcmp(ps1ram,want,sizeof(want))==0);
    }
    ft_gen_hook=oldgen;ft_hook_Sce_flag_test=oldflag;ft_hook_Map_cell_tile=oldcell;ft_hook_Stage_hed_find_node=oldlookup;
    memcpy(ps1ram,saved,sizeof(saved));
    FT_CHECK(memcmp(ps1ram,saved,sizeof(saved))==0&&ft_gen_hook==oldgen&&ft_hook_Sce_flag_test==oldflag&&ft_hook_Map_cell_tile==oldcell&&ft_hook_Stage_hed_find_node==oldlookup);
}
