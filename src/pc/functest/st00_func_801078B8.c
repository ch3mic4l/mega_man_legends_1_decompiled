/* DATA-OK: synthetic PS1-layout records and tables. Assembly-derived allocation
 * and initialization model, including both allocation failures and variant arms.
 * Full guarded parent/child images at every call check every store, arguments,
 * cleanup order and reloads after table/probe/animation callees. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st00__func_801078B8(StgRec *);
extern u32 D_8009884C;
extern u8 D_8011C0A4[];
#define BASE 0x140000u
#define SIZE 0xA20u
#define TABLE 0x143000u
#define DESC 0x144000u
#define R (ps1ram+BASE+16)
static u8 expected[SIZE];
static unsigned pending, change, failures, allocated, hud_needed;
static s32 height;
static u8 *e(void) { return expected+16; }
static void p16(unsigned off,u16 v) { memcpy(e()+off,&v,2); }
static void p32(unsigned off,u32 v) { memcpy(e()+off,&v,4); }
static void poke(unsigned off,u8 v) { e()[off]=R[off]=v; }
static void image(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static void init(void) { p16(0x54,0); p16(0x58,0); p32(0x64,0); e()[0]|=2; pending=4; }
static void after_alloc(unsigned slot) {
    unsigned child=0x600+slot*0x200;
    int failed=failures&(1u<<slot);
    p32(0x514+slot*4,failed?0:PS1_A(R+child));
    if(failed) { pending=slot?2:0; return; }
    e()[child]=0x25; e()[child+2]=0xA; e()[child+3]=(u8)slot;
    e()[child+0xC]=e()[1]; e()[child+0xD]=slot?4:2;
    e()[child+0xE]=slot?(e()[3]!=0):0x40;
    if(!slot) { e()[child+0xF]=1; pending=1; } else init();
}
static u8 *allocate(void) {
    unsigned slot=allocated++;
    image(); FT_CHECK(slot<2 && pending==(slot?1:0xFF));
    if(change) poke(1,e()[1]^0xA3);
    after_alloc(slot);
    return failures&(1u<<slot)?NULL:R+0x600+slot*0x200;
}
static void pool(int kind,long long a) {
    image();
    if(kind==FTP_187C) {
        FT_CHECK((void *)(intptr_t)a==R && (pending==0 || pending==2));
        if(pending==0) pending=1; else pending=3;
    } else {
        FT_CHECK(kind==FTP_18D8 && pending==3 && (void *)(intptr_t)a==(failures&1?NULL:R+0x600)); init();
    }
}
static long long call(int kind,long long a,long long b,long long c) {
    image(); FT_CHECK((void *)(intptr_t)a==R+(kind==FTG_6478?0x504:0));
    if(kind==FTG_F9C4) {
        FT_CHECK(pending==4 && b==0); poke(0x15F,0x98);
        p32(0x158,0x02000200); p32(0x15C,0x200); p16(0x4E0,0x1E);
        p32(0x4E4,0); p32(0x4E8,0); p32(0x4F4,0); p32(0x4F8,0); pending=5;
    } else if(kind==FTG_6478) {
        FT_CHECK(pending==5 && b==ps1ram[DESC+e()[2]*0x1000+e()[3]*16+15] && (u32)c==(u32)-96);
        poke(0x504,e()[0x504]^0xB7);
        if(change) { poke(2,e()[2]^1); poke(3,e()[3]==0?0xFF:0); }
        p32(0x78,PS1_A(D_8011C0A4)); p32(0x10,0);
        p16(0x6E,ps1ram[DESC+e()[2]*0x1000+e()[3]*16+8]*32u);
        p16(0xB0,ps1ram[DESC+e()[2]*0x1000+e()[3]*16+8]*32u);
        p16(0xB2,ps1ram[DESC+e()[2]*0x1000+e()[3]*16+8]*32u); pending=6;
    } else if(kind==FTG_8E6C) {
        FT_CHECK(pending==6);
        if(change) poke(3,e()[3]==0?0xFF:0);
        p16(0x16,(u16)height); p32(0x20,(u32)height<<16);
        hud_needed=e()[3]!=0;
        if(hud_needed) { e()[0x107]=0xFF; e()[8]=1; e()[9]=0; }
        else { e()[8]=4; e()[9]=0xE; }
        p16(0xA,0); pending=7; return height;
    } else {
        FT_CHECK(kind==FTG_22A8 && pending==7 && b==!hud_needed && c==0);
        if(change) poke(3,e()[3]^0xFF);
        poke(0x15F,0xAB);
        if(hud_needed) pending=8; else { p16(0x15E,0x4210); pending=9; }
    }
    return 0;
}
static void hud(u8 *r,s32 a,s32 b,s32 c,s32 d) {
    image(); FT_CHECK(pending==8 && r==R && a==0 && b==0 && c==0x51 && d==0x203050);
    poke(0x15E,0x92); p16(0x15E,0x4210); pending=9;
}
void functest_st00_func_801078B8(void) {
    static const u8 values[]={0,1,0x80,0xFF};
    static const s32 heights[]={0,-1,0x7FFF,-0x8000,0x12345678};
    u8 saved[SIZE],tables[0x3000]; u32 global=D_8009884C,address;
    unsigned i,j,k,t;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(tables,ps1ram+TABLE,sizeof(tables));
    for(i=0;i<2;i++) {
        address=PS1_KSEG0_BASE+DESC+i*0x1000; memcpy(ps1ram+TABLE+i*4,&address,4);
        for(j=0;j<0x1000;j++) ps1ram[DESC+i*0x1000+j]=(u8)(j*19+i*41);
    }
    D_8009884C=PS1_KSEG0_BASE+TABLE;
    ft_gen_hook=call; ft_hook_func_80031518=allocate; ft_hook_pool=pool; ft_hook_Hud_row_take=hud;
    for(change=0;change<2;change++) for(failures=0;failures<4;failures++) for(i=0;i<4;i++) for(t=0;t<5;t++) {
        for(k=0;k<SIZE;k++) expected[k]=(u8)(k*37+i*13+t*7);
        e()[2]=(u8)(i&1); e()[3]=values[i]; e()[0]=values[(i+1)%4]; height=heights[t];
        memcpy(ps1ram+BASE,expected,SIZE); pending=0xFF; allocated=0;
        st00__func_801078B8((StgRec *)R); FT_CHECK(pending==9 && allocated==2); image();
    }
    ft_gen_hook=NULL; ft_hook_func_80031518=NULL; ft_hook_pool=NULL; ft_hook_Hud_row_take=NULL; D_8009884C=global;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,tables,sizeof(tables));
}
