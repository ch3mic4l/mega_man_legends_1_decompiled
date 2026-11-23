/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Registration branches (f03 zero/one/other), all post-call state choices,
 * nine cleared rows, fourteen tint slots and type-table hit points. Callback
 * changes prove the f03/type/pointer reloads and the late counter/tint stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st05__St05_init_landing_actor(StgRec *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c; u8 image[WIN]; } Event;
static Event logs[2][MAXEV];
static unsigned which, count, model_count, mode;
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

#define TBL 0x190000u
#define ALT 0x191000u
#define TYP 0x192000u
static u8 saved[PS1_RAM_SIZE];
static u32 w(u32 p) { u32 v; memcpy(&v,ram+p,4); return v; }
static long long event(int kind,u32 a,u32 b,u32 c) {
    record(kind,a,b,c);
    if(mode) {
        ram[R+3]=(u8)((ram[R+3]+1)&3); ram[R+2]^=0xFF;
        ram[R+8]=0xA8; ram[R+9]=0xA9; ram[R+10]=0xAA; ram[R+11]=0xAB;
        sh(R+0x15E,0xABCD); sw(R+0x444,0x12345678); ram[R+0x52D]=0xDA; ram[R+0x52E]=0xDB;
        if(kind==FTG_6478) { sw(0x9884C,PS1_KSEG0_BASE+ALT); ram[TYP+16*(255-ram[R+2])+8]^=0xA5; }
    }
    return 0;
}
static long long hook(int kind,long long a,long long b,long long c) { return event(kind,off(a),(u32)b,(u32)c); }
static void model(void) {
    unsigned i,kind; u32 table,type,hp;
    ram[R]|=2; sh(R+0x54,0);
    if(ram[R+3]==0) sh(R+0x56,((u32)ram[R+12]<<9)&0xE00);
    sh(R+0x58,0); sw(R+0x64,0); ram[R+12]&=0xF0;
    event(ram[R+3]==1?FTG_F9EC:FTG_F9C4,R,0,0);
    sw(R+0x158,0x04000400); sw(R+0x15C,0x400); sh(R+0x440,0x19E); sw(R+0x444,0); sw(R+0x448,0);
    for(i=0;i<9;i++) { sw(R+0x450+16*i,0); sw(R+0x454+16*i,0); }
    event(FTG_6478,R+0x4E0,10,(u32)-500);
    table=w(0x9884C)&(PS1_RAM_SIZE-1); type=w(table+4*ram[R+2])&(PS1_RAM_SIZE-1); hp=(u32)ram[type+8]<<6;
    sw(R+0x78,PS1_KSEG0_BASE+0x1319C8); sh(R+0x6E,hp); sh(R+0xB0,hp); sh(R+0xB2,hp);
    kind=ram[R+3]; if(kind<=2) { ram[R+8]=(u8)(kind==0?1:3); ram[R+9]=0; sh(R+10,0); }
    event(FTG_22A8,R,0,0);
    for(i=0;i<14;i++) sh(R+0x186+8*i,0x4210);
    sh(R+0x15E,0); ram[R+0x52D]=1; ram[R+0x52E]=1; ram[R+0x52B]=0; ram[R+0x52A]=0; sh(R+0x444,15);
}
static void exercise(unsigned arg3,unsigned f0c,unsigned kind,unsigned hp,unsigned m,unsigned seed) {
    unsigned i;
    for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+seed*17+m*131);
    initial[R+2]=(u8)kind; initial[R+3]=(u8)arg3; initial[R+12]=(u8)f0c; ram=initial; sw(0x9884C,PS1_KSEG0_BASE+TBL);
    for(i=0;i<256;i++) initial[TYP+16*i+8]=(u8)(hp+i-kind);
    memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs); mode=m;
    ram=expected; which=0; count=0; model(); model_count=count;
    ram=ps1ram; which=1; count=0; st05__St05_init_landing_actor((StgRec *)(ps1ram+R));
    FT_CHECK(count==3 && count==model_count);
    FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
    FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
}
void functest_st05_St05_init_landing_actor(void) {
    static const u8 kinds[]={0,1,2,3,128,255};
    unsigned i,j,m; FtGenHook *oldhook=ft_gen_hook, *oldreg=ft_hook_st06_Stg_step_actor_motion_snapshot;
    memcpy(saved,ps1ram,sizeof saved); memcpy(initial,saved,sizeof initial); ram=initial;
    for(i=0;i<256;i++) { sw(TBL+4*i,PS1_KSEG0_BASE+TYP+16*i); sw(ALT+4*i,PS1_KSEG0_BASE+TYP+16*(255-i)); }
    ft_gen_hook=hook; ft_hook_st06_Stg_step_actor_motion_snapshot=hook;
    for(m=0;m<2;m++) for(i=0;i<256;i++) {
        exercise(i,i^0xA5,i,i,m,i);
        for(j=0;j<6;j++) exercise(kinds[j],i,(i+j)&255,0x81,m,i+j);
        for(j=0;j<4;j++) exercise(j,0x87,i,i,m,i+j);
    }
    ft_gen_hook=oldhook; ft_hook_st06_Stg_step_actor_motion_snapshot=oldreg; memcpy(ps1ram,saved,sizeof saved);
}
