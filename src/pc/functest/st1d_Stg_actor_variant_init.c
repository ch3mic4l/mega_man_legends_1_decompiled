/* DATA-OK: synthetic descriptor table and guarded records. Asm's five calls
 * are checked in order with full record snapshots. Both variant arms, byte
 * extension, descriptor indexing, and table/type reloads after opaque calls are covered. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1d__Stg_actor_variant_init(StgRec *);
extern u32 D_80098844;
extern u8 St1d_variant_actor_ground_probe_vector[];
#define BASE 0x140000u
#define TABLE 0x143000u
#define DESC 0x144000u
#define TABLE_ALT 0x145000u
#define DESC_ALT 0x146000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned calls, change;
static u8 life, attr, flags;
static void p16(unsigned o, u16 v) { memcpy(expected+16+o,&v,2); }
static void p32(unsigned o, u32 v) { memcpy(expected+16+o,&v,4); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static long long record_call(int kind, long long a, long long b, long long c) {
    static const int order[]={FTG_3354C,FTG_F9C4,FTG_6478,FTG_22A8,FTG_ST1D_8808};
    FT_CHECK(calls<5 && kind==order[calls]);
    FT_CHECK((void *)(uintptr_t)a==ps1ram+BASE+16+(calls==2?0x368:0));
    if(calls==1) {
        p16(0x54,0); p16(0x58,0); expected[16]|=2;
    } else if(calls==2) {
        p32(0x158,0x01000100); p32(0x15C,0x100); p32(0x78,PS1_A(St1d_variant_actor_ground_probe_vector));
        p32(0x64,0); p32(0x70,0); p32(0x74,0); expected[16+0x386]=0;
        expected[16+0x73]=attr; expected[16+0x1DC]=0; p16(0x1D8,0);
        expected[16+0x1DD]=0x1E; expected[16+0x67]=0; expected[16+0xCA]=0; p16(0xC8,flags);
    } else if(calls==3) {
        p16(0x6E,life*16u); p16(0xB0,life*16u); p16(0xB2,life*16u);
        expected[16+8]=1;
        if(expected[16+3]==0) {
            p16(0x44,0x50); expected[16+9]=expected[16+0xA]=expected[16+0xF]=0;
            expected[16+0xAC]=1;
        } else { expected[16+8]=3; p16(0x44,0x1E0); expected[16+0xAC]=0; }
        expected[16+0x385]=0x78; expected[16+0x384]=0; p16(0x15E,0x4210); p16(0x4E,0x30);
    } else if(calls==4) p32(0x350,0);
    FT_CHECK(b==(calls==2?5:calls==3?expected[16+0xAC]:0));
    FT_CHECK(c==(calls==2?(long long)(u32)-96:0)); snapshot();
    if(change && calls==2) {
        expected[16+3]^=1; life^=0xFF;
        expected[16+2]=expected[16+2]==0?255:expected[16+2]==1?0:1;
        D_80098844=PS1_KSEG0_BASE+TABLE_ALT;
        ps1ram[DESC_ALT+expected[16+2]*16+8]=life;
        memcpy(ps1ram+BASE,expected,SIZE);
    }
    calls++;
    return 0;
}
void functest_st1d_Stg_actor_variant_init(void) {
    static const u8 kinds[]={0,1,255}, types[]={0,1,255}, values[]={0,1,127,128,255};
    u8 saved[SIZE], data_saved[0x4000]; u32 global_saved=D_80098844;
    unsigned k,t,v,i,j; u32 address;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(data_saved,ps1ram+TABLE,sizeof(data_saved));
    ft_gen_hook=record_call; D_80098844=PS1_KSEG0_BASE+TABLE;
    for(k=0;k<3;k++) for(t=0;t<3;t++) for(v=0;v<5;v++) for(change=0;change<2;change++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+k+t+v+change);
        for(i=0;i<256;i++) {
            address=PS1_KSEG0_BASE+DESC+i*16; memcpy(ps1ram+TABLE+i*4,&address,4);
            address=PS1_KSEG0_BASE+DESC_ALT+i*16; memcpy(ps1ram+TABLE_ALT+i*4,&address,4);
            for(j=0;j<16;j++) { ps1ram[DESC+i*16+j]=(u8)(i+j*19); ps1ram[DESC_ALT+i*16+j]=(u8)((i^0xA5)+j*29); }
        }
        D_80098844=PS1_KSEG0_BASE+TABLE; expected[16]=values[v];
        expected[16+3]=kinds[k]; expected[16+2]=types[t];
        life=values[v]; attr=values[(v+1)%5]; flags=values[(v+2)%5];
        ps1ram[DESC+types[t]*16+8]=life; ps1ram[DESC+types[t]*16+10]=attr; ps1ram[DESC+types[t]*16+11]=flags;
        memcpy(ps1ram+BASE,expected,SIZE); calls=0;
        st1d__Stg_actor_variant_init((StgRec *)(ps1ram+BASE+16));
        FT_CHECK(calls==5); snapshot(); FT_CHECK(D_80098844==PS1_KSEG0_BASE+(change?TABLE_ALT:TABLE));
    }
    ft_gen_hook=NULL; D_80098844=global_saved;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,data_saved,sizeof(data_saved));
}
