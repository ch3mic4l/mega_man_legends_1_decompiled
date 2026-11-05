/* DATA-OK: synthetic actor/player images. Asm jump-table cases 0..5 and
 * default, binding comparison, low-byte probe, state decrement wrap, and
 * case-3 fallthrough are checked. Stub snapshots fix the call/store order. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st14__func_801087E0(StgRec *);
extern u32 D_8008CE74;
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE], player[sizeof(PL_WORK)];
static unsigned calls, mode, change;
static s32 answer;
static u32 text_word;
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
    FT_CHECK(memcmp(D_800B51B0,player,sizeof(player))==0);
}
static long long record_call(int kind, long long a, long long b, long long c) {
    int wanted=mode==0?(calls?FTG_22A8:FTG_ST14_80F4):mode==1?FTG_ST14_8B70:(calls?FTG_22A8:FTG_5382C);
    FT_CHECK(kind==wanted);
    if(kind==FTG_5382C) FT_CHECK(a==4 && b==(long long)text_word && c==-1);
    else FT_CHECK((void *)(uintptr_t)a==ps1ram+BASE+16 && b==(mode==3?1:0) && c==0);
    snapshot(); calls++;
    if(change && mode==0 && kind==FTG_22A8) {
        expected[16+9]=255; memcpy(ps1ram+BASE,expected,SIZE);
    }
    return answer;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(mode==3 && calls++==2 && id==0x103 && pos==ps1ram+BASE+16+0x14); snapshot();
}
void functest_st14_func_801087E0(void) {
    static const u8 states[]={0,1,2,127,128,129,254,255};
    static const s32 answers[]={0,1,2,4,8,16,32,64,128,0x100,-1,0xFF00,0x10080};
    static const u32 texts[]={0,0x7FFFFFFF,(1u<<31),0xFFFFFFFF,0x12345678};
    u8 saved[SIZE], player_saved[sizeof(player)]; u32 text_saved=D_8008CE74;
    unsigned s,b,r,i,n; u32 binding,zero=0,word=0x048C0002;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(player_saved,D_800B51B0,sizeof(player));
    ft_gen_hook=record_call; ft_hook_func_8001A050=sound;
    for(mode=0;mode<256;mode++) for(s=0;s<sizeof(states)/sizeof(states[0]);s++) for(b=0;b<3;b++)
    for(r=0;r<sizeof(answers)/sizeof(answers[0]);r++) for(change=0;change<2;change++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+mode+s+b+r);
        for(i=0;i<sizeof(player);i++) player[i]=(u8)(i*53+mode+s+b+r);
        binding=b==1?PS1_KSEG0_BASE+BASE+16:b==2?PS1_KSEG0_BASE+BASE+32:0;
        memcpy(player+0x184,&binding,4); expected[16+9]=(u8)mode; expected[16+0xA]=states[s];
        memcpy(ps1ram+BASE,expected,SIZE); memcpy(D_800B51B0,player,sizeof(player));
        text_word=texts[r%(sizeof(texts)/sizeof(texts[0]))]; D_8008CE74=text_word;
        calls=0; answer=answers[r]; st14__func_801087E0((StgRec *)(ps1ram+BASE+16));
        n=0;
        if(mode==0) { n=2; expected[16+9]++; }
        else if(mode==1 && b==1) {
            n=1; if(answer&255) expected[16+9]++; else memcpy(player+0x184,&zero,4);
        } else if(mode==2) expected[16+9]++;
        else if(mode==3 || mode==4) {
            n=mode==3?3:0; expected[16+9]+=(mode==3?2:1);
            memcpy(player+0x184,&zero,4); expected[16+0xA]=1;
        } else if(mode==5) {
            expected[16+0xA]--;
            if(expected[16+0xA]==0) {
                expected[16+8]=1; expected[16+9]=0; expected[16+0xA]=0x2D;
                memcpy(expected+16+0x30C,&word,4);
            }
        }
        FT_CHECK(calls==n); snapshot(); FT_CHECK(D_8008CE74==text_word);
    }
    ft_gen_hook=NULL; ft_hook_func_8001A050=NULL; D_8008CE74=text_saved;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(D_800B51B0,player_saved,sizeof(player));
}
