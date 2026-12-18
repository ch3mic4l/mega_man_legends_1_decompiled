/* DATA-OK: invented RAM. Literal Stage_choice_init 8003B278..8003B2D0
 * and Map_visit_init 8005DBB4..8005DC0C: 896/640 descending SWs, or
 * a 112/80-block copy for every nonzero signed restore input. Full
 * call-time/final images and exact entry/hook restore. Far controls synthetic. */
#include "fullmem.h"
#include "wraps.h"
void Stage_choice_init(s32);void Map_visit_init(s32);
static FmImg saved,want,got,control;
static unsigned which,seen;
static void copyhook(void *src,void *dst,s32 blocks){
    unsigned s=which?0xB7030:0xB6230,d=which?0xBC9B8:0xBD3B8,n=which?80:112;
    FT_CHECK(seen++==0 && (u8*)src==ps1ram+s && (u8*)dst==ps1ram+d && blocks==(s32)n);
    fm_save(&got);FT_CHECK(fm_equal(&want,&got));
    memcpy(ps1ram+d,ps1ram+s,n*32);memcpy(want.ram+d,want.ram+s,n*32);
    ps1ram[d]^=0x73;want.ram[d]^=0x73;ps1ram[d+n*32-1]^=0x31;want.ram[d+n*32-1]^=0x31;
}
static void run(unsigned w){
    static const s32 values[]={0,1,-1,0x7FFFFFFF,(-2147483647-1)};
    unsigned a,b,i,controls=0,cases=0;FtBlockCopy *old=ft_hook_Memory_copy_blocks32;
    fm_save(&saved);which=w;ft_hook_Memory_copy_blocks32=copyhook;
    for(a=0;a<5;a++)for(b=0;b<4;b++){
        fm_pattern();ps1ram[0x170000]=(u8)b;fm_save(&want);seen=0;
        if(values[a]==0)for(i=0;i<(which?640u:896u);i++){
            unsigned at=(which?0xBD3B4:0xBE1B4)-i*4; /* PS1-layout: literal inclusive descending SW range. */
            memset(want.ram+at,255,4);
        }
        if(which)Map_visit_init(values[a]);else Stage_choice_init(values[a]);
        FT_CHECK(seen==(values[a]!=0));fm_save(&got);FT_CHECK(fm_cmp("bitmap init","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==20);fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_hook_Memory_copy_blocks32=old;FT_CHECK(ft_hook_Memory_copy_blocks32==old);fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_Stage_choice_init(void){run(0);}
void functest_Map_visit_init(void){run(1);}
