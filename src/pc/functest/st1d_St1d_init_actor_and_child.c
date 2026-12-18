/* DATA-OK: synthetic PS1-layout records/tables. Assembly-derived initialization
 * model: F9C4, 22A8, allocation with both outcomes, Hud_row_take, then four clears.
 * Complete guarded parent/child images at each boundary check every store and
 * argument; callee changes exercise reloads and post-call writes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st1d__St1d_init_actor_and_child(StgRec *);
extern u32 D_80098844, Stage_class_40_kind_table;
#define BASE 0x140000u
#define SIZE 0xA20u
#define TABLE 0x143000u
#define DESC 0x144000u
#define R (ps1ram+BASE+16)
static u8 expected[SIZE];
static unsigned pending, change, alloc_ok;
static u8 *e(void) { return expected+16; }
static void p16(unsigned off, u16 v) { memcpy(e()+off,&v,2); }
static void p32(unsigned off, u32 v) { memcpy(e()+off,&v,4); }
static u16 g16(unsigned off) { u16 v; memcpy(&v,e()+off,2); return v; }
static void poke(unsigned off,u8 v) { e()[off]=R[off]=v; }
static void image(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static void rest(void) {
    u16 m=ps1ram[DESC+e()[2]*16+8]*64u+ps1ram[DESC+0x2000+0x48*16+8]*128u;
    p16(0x15E,0x4210); p32(0x78,0); p16(0x6E,m); p16(0xB0,m); p16(0xB2,m);
    e()[0x73]=ps1ram[DESC+e()[2]*16+10]; e()[0xC]|=2; e()[0xD]=e()[0xE]=0xFF;
    p16(0x42E,0x3C); e()[0x43A]=0xFF; e()[0x43C]=7; p16(0x44,0xC);
    p16(0x42C,0); e()[0x43B]=0; p16(0x422,0); e()[0x438]=0; p16(0x42A,0xA00); p16(0x64,0);
}
static long long call(int kind,long long a,long long b,long long c) {
    image(); FT_CHECK((void *)(intptr_t)a==R);
    if(kind==FTG_F9C4) {
        FT_CHECK(pending==0 && b==0); poke(0xAC,0x82); poke(0x15F,0x86);
        p32(0x158,0x02000200); p32(0x15C,0x200); e()[8]=1; e()[0xAC]=0; pending=1;
    } else {
        FT_CHECK(kind==FTG_22A8 && pending==1 && b==0 && c==0);
        if(change) { poke(2,e()[2]^0xFF); poke(0xC,e()[0xC]^0x80); }
        poke(0x15F,0xA2); rest(); pending=2;
    }
    return 0;
}
static long long allocate(int kind,long long a,long long b,long long c) {
    image(); FT_CHECK(kind==FTG_ST08_31418 && pending==2 && a==0 && b==0 && c==0);
    if(change) { poke(1,e()[1]^0x83); poke(0x56,e()[0x56]^0xA5); poke(0x17,e()[0x17]^0x91); }
    if(alloc_ok) {
        e()[0x439]=e()[0x601]; e()[0x600]=1; e()[0x602]=0x59;
        e()[0x603]=e()[0x604]=e()[0x605]=0; p16(0x656,g16(0x56));
        e()[0x60C]=e()[1]; e()[0x60D]=e()[0x60E]=e()[0x60F]=0;
        memcpy(e()+0x614,e()+0x14,8);
        p32(0x61C,(u32)g16(0x614)<<16); p32(0x620,(u32)g16(0x616)<<16); p32(0x624,(u32)g16(0x618)<<16);
    }
    pending=3; return alloc_ok?(long long)(intptr_t)(R+0x600):0;
}
static void hud(u8 *r,s32 a,s32 b,s32 c,s32 d) {
    image(); FT_CHECK(pending==3 && r==R && a==0 && b==0 && c==0x51 && d==0x2C580048);
    poke(0x3F8,0xD1); poke(0x400,0xD2); poke(0x408,0xD3); poke(0x410,0xD4);
    p32(0x3F8,0); p32(0x400,0); p32(0x408,0); p32(0x410,0); pending=4;
}
void functest_st1d_St1d_init_actor_and_child(void) {
    static const u8 values[]={0,1,127,128,255};
    u8 saved[SIZE],tables[0x4000]; u32 globals[]={D_80098844,Stage_class_40_kind_table},address;
    unsigned i,j,k;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(tables,ps1ram+TABLE,sizeof(tables));
    for(i=0;i<256;i++) {
        address=PS1_KSEG0_BASE+DESC+i*16; memcpy(ps1ram+TABLE+i*4,&address,4);
        address+=0x2000; memcpy(ps1ram+TABLE+0x2000+i*4,&address,4);
        for(j=0;j<16;j++) { ps1ram[DESC+i*16+j]=(u8)(i*19+j); ps1ram[DESC+0x2000+i*16+j]=(u8)(i*29+j); }
    }
    ft_gen_hook=call; ft_hook_st08_hit=allocate; ft_hook_Hud_row_take=hud;
    D_80098844=PS1_KSEG0_BASE+TABLE+0x2000; Stage_class_40_kind_table=PS1_KSEG0_BASE+TABLE;
    for(change=0;change<2;change++) for(alloc_ok=0;alloc_ok<2;alloc_ok++) for(i=0;i<5;i++) for(j=0;j<5;j++) {
        for(k=0;k<SIZE;k++) expected[k]=(u8)(k*37+i*13+j*7);
        e()[2]=values[i]; e()[0]=values[j];
        p16(0x14,0x8001); p16(0x16,0x7FFF); p16(0x18,0xFFFF);
        ps1ram[DESC+values[i]*16+8]=values[j]; ps1ram[DESC+(values[i]^0xFF)*16+8]=values[j];
        ps1ram[DESC+0x2000+0x48*16+8]=values[(j+2)%5];
        memcpy(ps1ram+BASE,expected,SIZE); p16(0x54,0); p16(0x58,0); e()[0]|=2;
        pending=0; st1d__St1d_init_actor_and_child((StgRec *)R); FT_CHECK(pending==4); image();
    }
    ft_gen_hook=NULL; ft_hook_st08_hit=NULL; ft_hook_Hud_row_take=NULL;
    D_80098844=globals[0]; Stage_class_40_kind_table=globals[1];
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,tables,sizeof(tables));
}
