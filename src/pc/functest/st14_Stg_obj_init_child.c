/* DATA-OK: synthetic object and child images. Asm's stage-E pointer choice,
 * allocator failure/success, second stage read, child constants and stores
 * are checked with full images at all three calls and on return. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "ovl/st0e_decls.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_obj_init_child(u8 *);
#define BASE 0x140000u
#define CHILD 0x142000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE], child[0x70];
static unsigned calls, success, change;
static u8 stage;
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+16+o /* PS1-layout: image after its leading guard. */, &v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+16+o /* PS1-layout: image after its leading guard. */, &v,4); }
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
    FT_CHECK(memcmp(ps1ram+CHILD,child,sizeof(child))==0);
}
static u8 *allocate(void) {
    FT_CHECK(calls++==1);
    p32(expected,0x40,0x2E808080); expected[16+8]=1; expected[16+9]=expected[16+0xA]=0;
    p32(expected,0x2C,0x1000); snapshot();
    if(change) { stage=stage==0xE?0x14:0xE; Game_stage[0]=stage; }
    return success?ps1ram+CHILD+16:NULL;
}
static long long record_call(int kind,long long a,long long b,long long c) {
    FT_CHECK((void *)(uintptr_t)a==ps1ram+BASE+16 && c==0);
    if(calls==0) {
        FT_CHECK(kind==FTG_F9C4 && (void *)(uintptr_t)b==ps1ram+BASE+16+(stage==0xE?3:0xC));
        snapshot(); calls++;
    } else {
        FT_CHECK(kind==FTG_ST14_3B10 && b==0 && calls++==2);
        if(success) {
            child[16]=1; child[16+2]=0x16; child[16+3]=0;
            memset(child+16+8,0,3); memset(child+16+0xC,0,4);
            p16(child,0x38,stage==0xE?0x4FE:(u16)-0x100);
            p16(child,0x3A,stage==0xE?(u16)-0x256:(u16)-0xDC);
            p16(child,0x3C,stage==0xE?0xB00:0x300);
            p32(expected,0x48,PS1_KSEG0_BASE+CHILD+16);
        }
        snapshot();
    }
    return 0;
}
void functest_st14_Stg_obj_init_child(void) {
    static const u8 stages[]={0,0xD,0xE,0xF,0x14,0x80,0xFF};
    u8 saved[SIZE], child_saved[sizeof(child)], stage_saved=(u8)Game_stage[0];
    unsigned s,f,i,j;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(child_saved,ps1ram+CHILD,sizeof(child));
    ft_gen_hook=record_call; ft_hook_func_80031734=allocate;
    for(s=0;s<7;s++) for(f=0;f<256;f++) for(success=0;success<2;success++) for(change=0;change<2;change++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(37*i+s+f+success+change);
        for(i=0;i<sizeof(child);i++) child[i]=(u8)(53*i+s+f+success+change);
        stage=stages[s]; Game_stage[0]=stage; expected[16]=(u8)f;
        memcpy(ps1ram+BASE,expected,SIZE); memcpy(ps1ram+CHILD,child,sizeof(child));
        for(j=0;j<8;j++) p32(expected,0x18+4*j,j==0||j==2||j==4?0x1000:0);
        expected[16]|=6; calls=0;
        st14__Stg_obj_init_child(ps1ram+BASE+16);
        FT_CHECK(calls==3 && (u8)Game_stage[0]==stage); snapshot();
    }
    ft_gen_hook=NULL; ft_hook_func_80031734=NULL; Game_stage[0]=stage_saved;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+CHILD,child_saved,sizeof(child));
}
