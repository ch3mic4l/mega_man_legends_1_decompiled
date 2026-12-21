/* DATA-OK: invented images, records, palette slots and table values only.
 * Assembly 80119580..80119748: lbu script id, paired lhu slot/flag,
 * signed lb elapsed/duration, 16 RGB555 interpolations with MIPS truncating
 * div and unmasked sh output, or one 32-byte copy only at elapsed zero.
 * Fade duration zero is outside the defined domain (assembly BREAK 7).
 * Oracle uses base-32 digits and magnitude division, including extrapolation.
 * Full RAM and the exact incoming copy hook are restored; R4 is untouched. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stganim.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st00__Stg_anim_palette16_step(StgAnim *);
extern u16 St00_anim_palette16_slots[], St00_anim_palette16_fade_flags[];
extern u8 D_800AD168[];
#define REC 0x140010u
#define PREV 0x142010u
#define CUR 0x142110u
static unsigned calls;
static void *copy_src, *copy_dst;
static s32 copy_blocks;
static void copy_hook(void *src, void *dst, s32 blocks) {
    calls++;copy_src=src;copy_dst=dst;copy_blocks=blocks;
    if(blocks==1) memcpy(dst,src,32);
}
static int quotient(int n,int d) {
    int q=abs(n)/abs(d);
    return (n<0)!=(d<0)?-q:q;
}
static u16 pixel(u16 a,u16 b,int ticks,int duration) {
    uint32_t bits=32768u, weight=1;unsigned c;
    for(c=0;c<3;c++) {
        int from=a%32,to=b%32;
        int component=from+quotient((to-from)*ticks,duration);
        bits|=(uint32_t)component*weight;
        a/=32;b/=32;weight*=32;
    }
    return (u16)bits;
}
static void palette_cases(void) {
    static const int durations[]={-128,-31,-1,1,3,31,127};
    static const unsigned slots[]={0,3,255,65535};
    u8 *saved=malloc(PS1_RAM_SIZE),*want=malloc(PS1_RAM_SIZE);
    FtBlockCopy *saved_hook=ft_hook_Memory_copy_blocks32;
    StgAnim *anim=(StgAnim *)(ps1ram+REC);
    unsigned phase,j,i,id,slot;int ticks,duration;
    FT_CHECK(saved!=NULL && want!=NULL);
    if(!saved||!want) {free(saved);free(want);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_hook_Memory_copy_blocks32=copy_hook;
    for(phase=0;phase<3;phase++) for(j=0;j<(phase?256*7:1024);j++) {
        u16 flag=phase==0?0:phase==1?1:65535;
        ticks=(int)(j%256)-128;duration=durations[(j/256)%7];
        id=(j*73+phase*127)%256;slot=slots[(j+j/256+phase)%4];
        memset(anim,0xA5,sizeof(*anim));anim->script_id=(u8)id;
        anim->entry_ticks=phase?(s8)duration:0;anim->ticks_shown=(s8)ticks;
        anim->prev_image=PS1_KSEG0_BASE+PREV;anim->cur_image=phase?PS1_KSEG0_BASE+CUR:0;
        St00_anim_palette16_slots[id*2]=(u16)slot;St00_anim_palette16_fade_flags[id*2]=flag;
        for(i=0;i<16;i++) {
            u16 a=(u16)(j*173+i*2017+phase*12345),b=(u16)(j*997+i*313-7);
            memcpy(ps1ram+PREV+2*i,&a,2);memcpy(ps1ram+CUR+2*i,&b,2);
        }
        memset(D_800AD168+slot*2,0x5A,32);
        memcpy(want,ps1ram,PS1_RAM_SIZE);
        if(flag) for(i=0;i<16;i++) {
            u16 a,b,out;memcpy(&a,ps1ram+PREV+2*i,2);memcpy(&b,ps1ram+CUR+2*i,2);
            out=pixel(a,b,ticks,duration);
            memcpy(want+(D_800AD168-ps1ram)+slot*2+2*i,&out,2);
        }
        else if(ticks==0) memcpy(want+(D_800AD168-ps1ram)+slot*2,ps1ram+PREV,32);
        calls=0;copy_src=copy_dst=NULL;copy_blocks=0;
        st00__Stg_anim_palette16_step(anim);
        FT_CHECK(calls==(!flag && ticks==0?1u:0u));
        if(calls) {FT_CHECK(copy_src==ps1ram+PREV);FT_CHECK(copy_dst==D_800AD168+slot*2);FT_CHECK(copy_blocks==1);}
        FT_CHECK(memcmp(want,ps1ram,PS1_RAM_SIZE)==0);
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE);ft_hook_Memory_copy_blocks32=saved_hook;
    FT_CHECK(memcmp(saved,ps1ram,PS1_RAM_SIZE)==0);
    FT_CHECK(ft_hook_Memory_copy_blocks32==saved_hook);
    free(want);free(saved);
}

/* Exercise restoration with an installed incoming hook, rather than only NULL. */
static void incoming_copy(void *src,void *dst,s32 blocks) {
    (void)src;(void)dst;(void)blocks;FT_CHECK(0);
}
void functest_st00_Stg_anim_palette16_step(void) {
    FtBlockCopy *entry_hook=ft_hook_Memory_copy_blocks32;
    ft_hook_Memory_copy_blocks32=incoming_copy;palette_cases();
    FT_CHECK(ft_hook_Memory_copy_blocks32==incoming_copy);
    ft_hook_Memory_copy_blocks32=entry_hook;FT_CHECK(ft_hook_Memory_copy_blocks32==entry_hook);
}
