/* DATA-OK: synthetic stage records, offsets and constants. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
s32 st13__func_8010C64C(StgRec *);
s32 st14__func_80108D50(StgRec *);
s32 st1a__func_8010D694(StgRec *);
s32 st1d__func_80113CF8(StgRec *);
#define REC 0x1a0000u
#define CHILD 0x1b0000u
static u8 pre_rec[sizeof(StgRec)],pre_child[sizeof(StgRec)],want_rec[sizeof(StgRec)],want_child[sizeof(StgRec)];
static unsigned available,step,seed;
static void put16(u8 *p,unsigned n,u16 v){memcpy(p+n,&v,2);}
static u16 get16(const u8 *p,unsigned n){u16 v;memcpy(&v,p+n,2);return v;}
static void put32(u8 *p,unsigned n,u32 v){memcpy(p+n,&v,4);}
static u8 *allocate(void){FT_CHECK(step==0);step=1;return available?ps1ram+CHILD:NULL;}
/* The move call comes after the three child bytes and before any record read: the hook checks the
 * state so far, then rewrites the fields the function reads afterwards. */
static void move(u8 *rec,s32 a,s32 b,s32 c){
    unsigned i;
    FT_CHECK(step==1&&rec==ps1ram+REC&&a==0x6e&&b==0&&c==0);step=2;
    FT_CHECK(memcmp(ps1ram+REC,pre_rec,sizeof pre_rec)==0);
    FT_CHECK(memcmp(ps1ram+CHILD,pre_child,sizeof pre_child)==0);
    for(i=0;i<8;i++)rec[0x14+i]=(u8)(seed*7u+i*29u);
    for(i=0;i<24;i++)rec[0x2c+i]=(u8)(seed*13u+i*41u); /* PS1-layout: pos2 and fix2 */
    put16(rec,0x56,(u16)(seed*0x1235u));
}
static void sound(s16 id,void *pos){
    FT_CHECK(step==2&&id==0xb2&&pos==ps1ram+REC+0x14);step=3;
    FT_CHECK(memcmp(ps1ram+REC,want_rec,sizeof want_rec)==0);
    FT_CHECK(memcmp(ps1ram+CHILD,want_child,sizeof want_child)==0);
}
/* Instruction-derived model: take a record; when there is one, child bytes 0/2/3 = 3/6/0, the move
 * call, pos.y -= 0x3C (halfword), the 8-byte pos copied to the child with its three halfwords
 * shifted into the fix words, child words +0x9C/+0xA0 = 0x20/0x10 and halfword +0x64 = f56, then
 * the record's pos (8 bytes) and fix (16 bytes) restored from +0x2C and +0x34 before the sound.
 * Returns whether a record was taken. */
static void run_case(s32 (*fn)(StgRec *)){
    u8 *saved=malloc(PS1_RAM_SIZE),*initial=malloc(PS1_RAM_SIZE);
    FtAlloc *old_alloc=ft_hook_func_80031518;FtMove *old_move=ft_hook_func_8002FEA4;FtSound *old_sound=ft_hook_func_8001A050;
    u8 *r=ps1ram+REC,*e=ps1ram+CHILD;unsigned i;s32 ret;
    FT_CHECK(saved!=NULL&&initial!=NULL);if(!saved||!initial){free(saved);free(initial);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_func_80031518=allocate;ft_hook_func_8002FEA4=move;ft_hook_func_8001A050=sound;
    for(available=0;available<2;available++)for(seed=0;seed<64;seed++){
        memset(r,0xa5,sizeof want_rec);memset(e,0x69,sizeof want_child);
        memcpy(pre_rec,r,sizeof pre_rec);memcpy(pre_child,e,sizeof pre_child);
        if(available){pre_child[0]=3;pre_child[2]=6;pre_child[3]=0;}
        memcpy(want_rec,pre_rec,sizeof want_rec);memcpy(want_child,pre_child,sizeof want_child);
        if(available){
            for(i=0;i<8;i++)want_rec[0x14+i]=(u8)(seed*7u+i*29u);
            for(i=0;i<24;i++)want_rec[0x2c+i]=(u8)(seed*13u+i*41u); /* PS1-layout */
            put16(want_rec,0x56,(u16)(seed*0x1235u));
            put16(want_rec,0x16,(u16)(get16(want_rec,0x16)-0x3c));
            memcpy(want_child+0x14,want_rec+0x14,8); /* PS1-layout */
            for(i=0;i<3;i++)put32(want_child,0x1c+4*i,(u32)get16(want_child,0x14+2*i)<<16);
            put32(want_child,0x9c,0x20);put32(want_child,0xa0,0x10);put16(want_child,0x64,get16(want_rec,0x56));
            memcpy(want_rec+0x14,want_rec+0x2c,8);memcpy(want_rec+0x1c,want_rec+0x34,16); /* PS1-layout */
        }
        memcpy(initial,ps1ram,PS1_RAM_SIZE);step=0;
        ret=fn((StgRec *)r);
        FT_CHECK(ret==(s32)available&&step==(available?3u:1u));
        FT_CHECK(memcmp(r,want_rec,sizeof want_rec)==0);FT_CHECK(memcmp(e,want_child,sizeof want_child)==0);
        memcpy(r,initial+REC,sizeof want_rec);memcpy(e,initial+CHILD,sizeof want_child);
        FT_CHECK(memcmp(ps1ram,initial,PS1_RAM_SIZE)==0); /* nothing else written */
    }
    ft_hook_func_80031518=old_alloc;ft_hook_func_8002FEA4=old_move;ft_hook_func_8001A050=old_sound;
    memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);free(initial);
}
void functest_st13_func_8010C64C(void){
    run_case(st13__func_8010C64C);
    run_case(st14__func_80108D50);
    run_case(st1a__func_8010D694);
    run_case(st1d__func_80113CF8);
}
