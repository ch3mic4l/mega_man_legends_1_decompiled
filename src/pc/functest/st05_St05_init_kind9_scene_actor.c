/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Signed heading byte, height truncation, animation table words and all sixteen
 * pool slots: active/inactive, matching/wrong kind, no match and last match.
 * Ordered call snapshots include the global flag; final full RAM checks owner
 * address, slot choice, resets and state wrap. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st05__St05_init_kind9_scene_actor(StgRec *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c; u8 image[WIN], global[32]; } Event;
static Event logs[2][MAXEV];
static unsigned which, count, model_count, mode;
static s32 height;
static void sh(u32 p, u32 v) { u16 x=(u16)v; memcpy(ram+p, &x, 2); }
static void sw(u32 p, u32 v) { memcpy(ram+p, &v, 4); }
static u32 off(long long p) { return p ? (u32)((u8 *)(intptr_t)p-ps1ram) : 0; }
static void record(int kind, u32 a, u32 b, u32 c) {
    FT_CHECK(count < MAXEV);
    if (count < MAXEV) {
        Event *e=&logs[which][count]; e->kind=kind; e->a=a; e->b=b; e->c=c;
        memcpy(e->image, ram+R-16, WIN); memcpy(e->global,ram+0x138070,32);
    }
    count++;
}

#define POOL 0x9F108u
#define ANIM 0x131A70u
static u8 saved[PS1_RAM_SIZE];
static u32 w(u32 p) { u32 v; memcpy(&v,ram+p,4); return v; }
static long long event(int kind,u32 a,u32 b,u32 c) {
    record(kind,a,b,c);
    if(mode) {
        ram[R+8]=0xFF; ram[R+9]=0xA1; ram[R+13]=0xD3;
        sh(R+0x14,0xA123); sh(R+0x18,0xB234); sh(R+0x54,0xC345); sh(R+0x58,0xD456);
        sh(0x13807C,0x6A5B); sw(0x138088,0xC3A51357);
        if(kind==FTG_F9C4) { sw(ANIM,0xFACE80FE); sw(ANIM+4,0x234567C3); }
        if(kind==FTG_22A8) { ram[POOL+15*0x3C0]=0x81; ram[POOL+15*0x3C0+2]=0x2A; }
    }
    return kind==FTG_8E6C ? height : 0;
}
static long long hook(int kind,long long a,long long b,long long c) { return event(kind,off(a),(u32)b,(u32)c); }
static void model(void) {
    unsigned i;
    sh(R+0x54,0); sh(R+0x58,0); ram[R]|=2; sh(R+0x56,(u32)(s32)(s8)ram[R+12]*16u); sh(0x13807C,0);
    event(FTG_F9C4,R,0,0);
    sw(R+0x158,0x02000200); sw(R+0x15C,0x200); sh(R+0x15E,0x4210); sw(R+0x78,0); sw(R+0x10,PS1_KSEG0_BASE+0x131B04);
    event(FTG_8E6C,R,0,0); sh(R+0x16,(u32)height); sw(R+0x20,(u32)height<<16); ram[R+13]=0;
    ram[R+14]=(u8)w(ANIM+4); event(FTG_22A8,R,w(ANIM),0);
    for(i=0;i<16;i++) if((ram[POOL+0x3C0*i]&1) && ram[POOL+0x3C0*i+2]==0x2A) sw(R+0x520,PS1_KSEG0_BASE+POOL+0x3C0*i);
    ram[R+9]=0; sw(R+0x524,0); sw(0x138088,PS1_KSEG0_BASE+R); ram[R+8]++;
}
static void exercise(u32 mask,unsigned f0c,unsigned state,s32 ht,unsigned m,unsigned seed) {
    unsigned i;
    for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+seed*17+m*131);
    initial[R+8]=(u8)state; initial[R+12]=(u8)f0c; ram=initial;
    for(i=0;i<16;i++) {
        initial[POOL+0x3C0*i]=(u8)((mask&(1u<<i))?0x81:(i&1?0x80:1));
        initial[POOL+0x3C0*i+2]=(u8)((mask&(1u<<i))?0x2A:(i&1?0x2A:0xAB));
    }
    sw(ANIM,0x12345680u+seed); sw(ANIM+4,0xFEDCAB00u+(seed&255)); sh(0x13807C,0xA5C3); sw(0x138088,0xB6D41357);
    memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs); mode=m; height=ht;
    ram=expected; which=0; count=0; model(); model_count=count;
    ram=ps1ram; which=1; count=0; st05__St05_init_kind9_scene_actor((StgRec *)(ps1ram+R));
    FT_CHECK(count==3 && count==model_count);
    FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
    FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
}
void functest_st05_St05_init_kind9_scene_actor(void) {
    static const s32 heights[]={0,1,-1,32767,-32768,0x12348001,0x7654FFFF};
    static const u32 masks[]={0,1,0x8000,0xFFFF,0x8001,0xAAAA,0x5555};
    static const u8 states[]={0,1,254,255};
    unsigned i,j,k,m; FtGenHook *oldhook=ft_gen_hook;
    memcpy(saved,ps1ram,sizeof saved); memcpy(initial,saved,sizeof initial); ft_gen_hook=hook;
    for(m=0;m<2;m++) {
        for(i=0;i<256;i++) exercise(1u<<(i%16),i,i,heights[i%7],m,i);
        for(i=0;i<23;i++) for(j=0;j<7;j++) for(k=0;k<4;k++) exercise(i<7?masks[i]:1u<<(i-7),i*17,states[k],heights[j],m,i+j+k);
    }
    ft_gen_hook=oldhook; memcpy(ps1ram,saved,sizeof saved);
}
