/* DATA-OK: invented scripts and RAM. Original MIPS reads the halfword AFTER
 * each current entry: 3FFF holds, 7FFF restarts, otherwise advance. It saves
 * both current values before reading their replacements, then stores their
 * low bytes at +168/+169. Oracle uses asm offsets, not cursor C fields. */
#include "functest.h"
#include "runtime.h"
#include <string.h>
#define CUR 0x137E00u
#define REC 0x140000u
#define TAB 0x150000u
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
void st05__func_801037CC(u8 *);
static unsigned half(u8 *p){u16 x;memcpy(&x,p,2);return x;}
static void put(u8 *p,unsigned v){u16 x=v;memcpy(p,&x,2);}
static void word(u8 *p,unsigned v){memcpy(p,&v,4);}
void functest_st05_func_801037CC(void){
    static const u16 markers[]={0,1,0x3FFF,0x7FFF,0x8000,0xFFFF};
    unsigned a,b,k,i,index,index2;
    memcpy(saved,ps1ram,sizeof(saved));
    for(a=0;a<6;++a)for(b=0;b<6;++b)for(k=0;k<16;++k){
        for(i=0;i<0x200;++i){ps1ram[REC+i]=(u8)(i*17+k);ps1ram[TAB+i]=(u8)(i*11+k*23);}
        for(i=0;i<0x14;++i)ps1ram[CUR+i]=(u8)(i*7+k*31);
        index=k&3;index2=(k>>2)&3;
        put(ps1ram+CUR+4,index);put(ps1ram+CUR+0xA,index2);
        word(ps1ram+CUR+0xC,0x80150000u);word(ps1ram+CUR+0x10,0x80150100u);
        put(ps1ram+TAB+2*(index+1),markers[a]);put(ps1ram+TAB+0x100+2*(index2+1),markers[b]);
        memcpy(expected,ps1ram,sizeof(expected));
        put(expected+CUR+2,half(expected+CUR));
        if(markers[a]!=0x3FFF)index=markers[a]==0x7FFF?0:index+1;
        put(expected+CUR+4,index);put(expected+CUR,half(expected+TAB+2*index));
        put(expected+CUR+8,half(expected+CUR+6));
        if(markers[b]!=0x3FFF)index2=markers[b]==0x7FFF?0:index2+1;
        put(expected+CUR+0xA,index2);put(expected+CUR+6,half(expected+TAB+0x100+2*index2));
        expected[REC+0x168]=expected[CUR];expected[REC+0x169]=expected[CUR+6];
        st05__func_801037CC(ps1ram+REC);
        FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0);
    }
    memcpy(ps1ram,saved,sizeof(saved));FT_CHECK(memcmp(ps1ram,saved,sizeof(saved))==0);
}
