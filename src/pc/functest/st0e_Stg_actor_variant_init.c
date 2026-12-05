/* DATA-OK: synthetic actor descriptors, variants and patterned RAM guards.
 * Asm 2724: five ordered calls, descriptor bytes A/B/8, type-zero branch,
 * overlapping word/halfword initialization, and final pending-hit clear. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
#include <stdatomic.h>
extern u32 D_80098844;
extern u8 St0e_variant_actor_ground_probe_vector[];
void st0e__Stg_actor_variant_init(StgRec *);
#define REC 0x140000u
#define TABLE 0x142000u
#define DESC 0x144000u
static u8 expected[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
/* Linker-defined scalar symbols alias ps1ram. Fences keep fixture seeding
 * visible in the frozen image despite the compiler's distinct-symbol model. */
static void freeze(void) {
    atomic_signal_fence(memory_order_seq_cst);
    memcpy(expected, ps1ram, sizeof(expected));
    atomic_signal_fence(memory_order_seq_cst);
}
static unsigned calls, variant, life, flags, hit;
static void half(unsigned off, u16 v) { memcpy(expected + REC + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + REC + off, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    static const int kinds[] = {FTG_3354C, FTG_F9C4, FTG_6478, FTG_22A8, FTG_ST0E_28BC};
    FT_CHECK(calls < 5); FT_CHECK(kind == kinds[calls < 5 ? calls : 0]);
    if (calls == 1) { half(0x54,0); half(0x58,0); expected[REC] |= 2; }
    if (calls == 2) {
        word(0x158,0x01000100); word(0x15C,0x100); word(0x78,PS1_A(St0e_variant_actor_ground_probe_vector));
        word(0x64,0); word(0x70,0); word(0x74,0); expected[REC+0x386]=0; expected[REC+0x73]=hit;
        expected[REC+0x1DC]=0; half(0x1D8,0); expected[REC+0x1DD]=0x1E; expected[REC+0x67]=0;
        expected[REC+0xCA]=0; half(0xC8,flags);
    }
    if (calls == 3) {
        half(0x6E,life*16); half(0xB0,life*16); half(0xB2,life*16); expected[REC+8]=variant?3:1;
        half(0x44,variant?0x1E0:0x50); expected[REC+0xAC]=variant?0:1;
        if(!variant) expected[REC+9]=expected[REC+0xA]=expected[REC+0xF]=0;
        expected[REC+0x385]=0x78; expected[REC+0x384]=0; half(0x15E,0x4210); half(0x4E,0x30);
    }
    if (calls == 4) word(0x350,0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC + (calls==2?0x368:0));
    if(calls==2) FT_CHECK(b==5 && (u32)c==(u32)-0x60);
    else if(calls==3) FT_CHECK(b==(variant?0:1) && c==0);
    else FT_CHECK(b==0 && c==0);
    FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0); calls++; return 0;
}
void functest_st0e_Stg_actor_variant_init(void) {
    static const u8 values[] = {0,1,128,255};
    unsigned v,l,f,h,i; u32 ptr;
    memcpy(saved,ps1ram,sizeof(saved)); ft_st0e_init_wrap=1; ft_gen_hook=call;
    for(v=0;v<4;v++) for(l=0;l<4;l++) for(f=0;f<4;f++) for(h=0;h<4;h++) {
        memcpy(expected,saved,sizeof(expected));
        for(i=0;i<sizeof(StgRec)+32;i++) expected[REC-16+i]=(u8)(i*37+v+l+f+h);
        expected[REC]=((v+l+f+h)&1)?255:0;
        expected[REC+2]=values[f]; expected[REC+3]=values[v]; variant=values[v];
        /* Every unselected type points at a distinct sentinel descriptor. */
        ptr=PS1_A(ps1ram+DESC+32); for(i=0;i<256;i++) memcpy(expected+TABLE+i*4,&ptr,4);
        ptr=PS1_A(ps1ram+DESC);memcpy(expected+TABLE+values[f]*4,&ptr,4);
        memset(expected+DESC,0xA5,64); life=values[l]; flags=values[f]; hit=values[h];
        expected[DESC+8]=life; expected[DESC+0xA]=hit; expected[DESC+0xB]=flags;
        expected[DESC+32+8]=(u8)(life^0xFF);expected[DESC+32+0xA]=(u8)(hit^0xFF);expected[DESC+32+0xB]=(u8)(flags^0xFF);
        memcpy(ps1ram,expected,sizeof(expected)); D_80098844=PS1_A(ps1ram+TABLE);
        freeze(); calls=0;
        st0e__Stg_actor_variant_init((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==5); FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL; ft_st0e_init_wrap=0; memcpy(ps1ram,saved,sizeof(saved));
}
