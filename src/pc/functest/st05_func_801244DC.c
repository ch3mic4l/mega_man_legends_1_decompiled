/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Both sides and equality of the signed-halfword height clamp, including zero
 * and nonzero input y; two random masks, five ordered calls, sub-record stores,
 * byte-state overflow and height callback reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st05__func_801244DC(StgRec *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c; u8 image[WIN]; } Event;
static Event logs[2][MAXEV];
static unsigned which, count, model_count, mode;
static s32 height;
static u16 h(u32 p) { u16 v; memcpy(&v, ram+p, 2); return v; }
static void sh(u32 p, u32 v) { u16 x=(u16)v; memcpy(ram+p, &x, 2); }
static void sw(u32 p, u32 v) { memcpy(ram+p, &v, 4); }
static u32 off(long long p) { return p ? (u32)((u8 *)(intptr_t)p-ps1ram) : 0; }
static void record(int kind, u32 a, u32 b, u32 c) {
    FT_CHECK(count < MAXEV);
    if (count < MAXEV) {
        Event *e=&logs[which][count]; e->kind=kind; e->a=a; e->b=b; e->c=c;
        memcpy(e->image, ram+R-16, WIN);
    }
    count++;
}

static u32 randoms[2];
static unsigned random_index;
static u16 chosen_y;
static long long event(int kind,u32 a,u32 b,u32 c) {
    u32 result=0;
    record(kind,a,b,c);
    if(kind==FTG_RAND) { FT_CHECK(random_index<2); result=randoms[random_index++ & 1]; }
    if(mode) {
        ram[R+8]=0xFF; sh(R+0x16,chosen_y); sw(R+0xE8,0xBAD13579); sw(R+0xEC,0xA5C3E197);
        if(kind==FTG_6478) { sw(R+0xE4,0x76543210); sw(R+0xB4,0x87654321u); }
    }
    return kind==FTG_8E6C ? height : (s32)result;
}
static long long hook(int kind,long long a,long long b,long long c) { return event(kind,kind==FTG_RAND?0:off(a),(u32)b,(u32)c); }
static void model(void) {
    u32 rnd; s32 y,lim;
    ram[R]|=6; event(FTG_F9C4,R,0,0);
    sw(R+0x78,PS1_KSEG0_BASE+0x13227C); ram[R+0x74]=1; ram[R+12]=0; sh(R+0x44,0);
    rnd=(u32)event(FTG_RAND,0,0,0); sh(R+0x56,rnd&4095); sw(R+0xB4,0x808080); sw(R+0xE4,0x02000000);
    event(FTG_6478,R+0xCC,1,(u32)-96); sw(R+0xEC,0); sw(R+0xE8,0);
    rnd=(u32)event(FTG_RAND,0,0,0); sh(R+0xDC,rnd&4095);
    event(FTG_8E6C,R,0,0); y=(s16)h(R+0x16); lim=(s16)height-130; sh(R+0xDE,(u32)height);
    if(lim<y) { sh(R+0x16,(u32)height-130); sh(R+0xE0,130); }
    else sh(R+0xE0,(u32)y-(u32)height);
    sh(R+0xE2,(u32)-130); ram[R+8]++;
}
void functest_st05_func_801244DC(void) {
    static const s32 heights[]={0,130,-1,32767,-32768,0x12348001,0x7654FFFF};
    static const s16 ys[]={-32768,-32767,-131,-130,-129,-1,0,1,129,130,131,32766,32767};
    static const u32 rng[]={0,1,4095,4096,0x123450FE,(u32)-1};
    static const u8 states[]={0,1,254,255};
    unsigned i,j,k,n,m,t; u8 saved[WIN]; FtGenHook *oldhook=ft_gen_hook;
    memcpy(initial,ps1ram,sizeof initial); memcpy(saved,ps1ram+R-16,WIN); ft_gen_hook=hook;
    for(m=0;m<2;m++) for(j=0;j<7;j++) for(k=0;k<16;k++) for(n=0;n<6;n++) for(t=0;t<4;t++) {
        s32 lim=(s16)heights[j]-130;
        chosen_y=(u16)(k<13?ys[k]:lim+(s32)k-14);
        for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+j*17+k+n+m*131);
        initial[R+8]=states[t]; ram=initial; sh(R+0x16,chosen_y);
        memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs);
        mode=m; height=heights[j]; randoms[0]=rng[n]; randoms[1]=rng[5-n];
        ram=expected; which=0; count=0; random_index=0; model(); model_count=count;
        ram=ps1ram; which=1; count=0; random_index=0; st05__func_801244DC((StgRec *)(ps1ram+R));
        FT_CHECK(random_index==2 && count==5 && count==model_count);
        FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
        FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
    }
    ft_gen_hook=oldhook; memcpy(ps1ram,initial,sizeof initial); memcpy(ps1ram+R-16,saved,WIN);
}
