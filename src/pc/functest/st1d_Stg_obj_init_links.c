/* DATA-OK: synthetic PS1-layout records and descriptor tables. The straight-line
 * assembly initializes the record, calls F9C4, 6478, three signed-ID lookups,
 * and 22A8, then stores brightness. Every call checks the entire guarded window;
 * changed table/index/link values verify reloads across calls. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st1d__Stg_obj_init_links(StgRec *);
extern u32 D_80098844;
extern u8 D_80114BEC[];
#define BASE 0x140000u
#define SIZE 0xA20u
#define TABLE 0x143000u
#define DESC 0x144000u
#define ALT 0x145000u
#define R (ps1ram + BASE + 16)
static u8 expected[SIZE];
static unsigned pending, change;
static u8 *e(void) { return expected + 16; }
static void p16(unsigned off, u16 v) { memcpy(e()+off,&v,2); }
static void p32(unsigned off, u32 v) { memcpy(e()+off,&v,4); }
static u32 g32(unsigned off) { u32 v; memcpy(&v,e()+off,4); return v; }
static void poke(unsigned off, u8 v) { e()[off] = R[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static void zero_links(void) { p16(0x35C,0); p16(0x35E,0); p16(0x364,0); p16(0x360,4); }
static void final_setup(void) {
    u16 scale = ps1ram[DESC + (D_80098844 == PS1_KSEG0_BASE+ALT ? 0x2000 : 0) + e()[2]*16 + 8]*16u;
    p32(0x78,PS1_A(D_80114BEC)); p32(0x10,0); e()[8]=1; e()[9]=0; p16(0xA,0);
    p16(0x6E,scale); p16(0xB0,scale); p16(0xB2,scale);
}
static long long call(int kind, long long a, long long b, long long c) {
    image();
    FT_CHECK((void *)(intptr_t)a == R + (kind==FTG_6478?0x34C:0));
    if(kind==FTG_F9C4) {
        FT_CHECK(pending==0 && b==0);
        poke(0x15F,0x96);
        p32(0x158,0x02000200); p32(0x15C,0x200); p16(0x328,0x26);
        p32(0x32C,0); p32(0x330,0); p32(0x33C,0); p32(0x340,0); pending=1;
    } else if(kind==FTG_6478) {
        FT_CHECK(pending==1 && b==ps1ram[DESC+e()[2]*16+15] && (u32)c==(u32)-96);
        poke(0x34C,e()[0x34C]^0x5A);
        if(change) { D_80098844=PS1_KSEG0_BASE+ALT; poke(2,e()[2]^0xFF); poke(0xD,e()[0xD]^0x80); }
        zero_links(); pending=2;
    } else {
        FT_CHECK(kind==FTG_22A8 && pending==5 && b==0 && c==0);
        poke(0x15C,0xBA); poke(0x15E,0xA3); poke(0x15F,0x7B);
        p16(0x15E,0x4210); pending=6;
    }
    return 0;
}
static u8 *lookup(s32 id) {
    unsigned off;
    image(); FT_CHECK(pending>=2 && pending<=4);
    if(pending==2) {
        FT_CHECK(id==(s8)e()[0xD]); off=0x600; p32(0x368,PS1_A(R+off));
    } else if(pending==3) {
        FT_CHECK(id==(s8)e()[0x60D]); off=0x700;
        if(change) {
            u32 addr=PS1_A(R+0x900); memcpy(R+0x368,&addr,4); p32(0x368,addr);
            poke(2,e()[2]^0x7F);
        }
        p32(0x36C,PS1_A(R+off));
    } else {
        FT_CHECK(id==(s8)e()[(g32(0x368)-PS1_A(R))+0xE]); off=0x800;
        p32(0x370,PS1_A(R+off)); final_setup();
    }
    pending++; return R+off;
}
void functest_st1d_Stg_obj_init_links(void) {
    static const u8 values[]={0,1,127,128,255};
    u8 saved[SIZE], tables[0x4000]; u32 global=D_80098844, address;
    unsigned i,j,k;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(tables,ps1ram+TABLE,sizeof(tables));
    for(i=0;i<256;i++) {
        address=PS1_KSEG0_BASE+DESC+i*16; memcpy(ps1ram+TABLE+i*4,&address,4);
        address+=0x2000; memcpy(ps1ram+ALT+i*4,&address,4);
        for(j=0;j<16;j++) { ps1ram[DESC+i*16+j]=(u8)(i*19+j); ps1ram[DESC+0x2000+i*16+j]=(u8)(i*29+j); }
    }
    ft_gen_hook=call; ft_hook_func_80036294=lookup;
    for(change=0;change<2;change++) for(i=0;i<5;i++) for(j=0;j<5;j++) {
        for(k=0;k<SIZE;k++) expected[k]=(u8)(k*37+i*13+j*7);
        e()[2]=values[i]; e()[0xD]=values[j]; e()[0x60D]=values[(j+1)%5];
        e()[0x60E]=values[(j+2)%5]; e()[0x90E]=values[(j+3)%5];
        memcpy(ps1ram+BASE,expected,SIZE); D_80098844=PS1_KSEG0_BASE+TABLE;
        p16(0x54,0); p16(0x58,0); p32(0x64,0); p32(0x44,0); p32(0x48,0); e()[0]|=2;
        pending=0; st1d__Stg_obj_init_links((StgRec *)R); FT_CHECK(pending==6); image();
    }
    ft_gen_hook=NULL; ft_hook_func_80036294=NULL; D_80098844=global;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,tables,sizeof(tables));
}
