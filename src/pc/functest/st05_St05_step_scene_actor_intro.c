/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Every f09 case/default, first/later calls, fA4 parity and value 9, sub-byte
 * parity/wrap and all scene guards. Ordered call images and full RAM cover
 * initialization, additive height, animation table and callback-driven reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st05__St05_step_scene_actor_intro(StgRec *, void *);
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

#define SUB (R+0x4E0)
#define TAB 0x131BBCu
static u8 saved[PS1_RAM_SIZE];
static long long event(int kind,u32 a,u32 b,u32 c) {
    record(kind,a,b,c);
    if(mode) {
        ram[R+8]=mode==1?0xFF:0x7F; ram[R+9]=0xFE; ram[R+10]=0xFF;
        if(kind==FTG_F9C4) sh(R+0x16,mode==1?0x7FFF:0xFFFF);
        if(kind==FTG_ST05_20268) ram[SUB+0x15]=mode==1?0xFF:0xFE;
        else ram[SUB+0x15]^=0x80;
        if(kind==FTG_2488) { ram[0xC4C4D]=4; ram[0xC4C51]=0; sw(0xC4C58,mode==1?1:0x10001); }
    }
    return kind==FTG_8E6C ? height : 0;
}
static long long hook(int kind,long long a,long long b,long long c) {
    if(kind==FTG_C8CC) FT_CHECK(((unsigned long long)c>>32)==0);
    return event(kind,off(a),kind==FTG_F9C4?off(b):(u32)b,(u32)c);
}
static u32 w(u32 p) { u32 v; memcpy(&v,ram+p,4); return v; }
static void model(void) {
    unsigned state=ram[R+9]; u32 y;
    if(state==0 || state==1) {
        if(ram[R+10]==0) {
            if(state==0) {
                ram[R]|=2; event(FTG_F9C4,R,R+3,0);
                sw(R+0x158,0x02000200); sw(R+0x15C,0x200); sh(R+0x15E,0x4210); sw(R+0x78,0);
                event(FTG_8E6C,R,0,0); y=(u32)h(R+0x16)+(u32)height; sh(R+0x16,y); sw(R+0x20,y<<16);
                ram[SUB+0x15]=0; event(FTG_ST05_200DC,SUB,0,0); event(FTG_22A8,R,ram[TAB+ram[R+8]],0);
            } else event(FTG_22A8,R,25,0);
            event(FTG_ST05_20268,R,0,0); ram[R+10]++;
        } else {
            if(!(ram[R+0xA4]&1)) event(FTG_ST05_20268,R,0,0);
            event(FTG_2488,R,0,0);
        }
    } else if(state==2) {
        if(ram[SUB+0x15]&1) event(FTG_ST05_20268,R,0,0);
        ram[SUB+0x15]++; event(FTG_22A8,R,26,0);
    } else if(state==3) {
        if(ram[R+10]==0) { event(FTG_22A8,R,26,0); ram[R+10]++; }
        else {
            if(ram[R+0xA4]==9) event(FTG_ST05_20348,R,0,0);
            event(FTG_2488,R,0,0);
            if(ram[0xC4C4D]==4 && ram[0xC4C51]==0 && w(0xC4C58)==1) { ram[R+9]=0; ram[R+10]=0; ram[R+8]++; }
        }
    }
    event(FTG_C8CC,R,48,512);
}
static void exercise(unsigned state,unsigned phase,unsigned fa4,unsigned timer,unsigned idx,u16 y,s32 ht,unsigned s5,unsigned s9,u32 scene,unsigned m,unsigned seed) {
    unsigned i;
    for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+seed*17+m*131);
    initial[R+8]=(u8)idx; initial[R+9]=(u8)state; initial[R+10]=(u8)phase; initial[R+0xA4]=(u8)fa4; initial[SUB+0x15]=(u8)timer;
    initial[0xC4C4D]=(u8)s5; initial[0xC4C51]=(u8)s9; ram=initial; sh(R+0x16,y); sw(0xC4C58,scene);
    memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs); mode=m; height=ht;
    ram=expected; which=0; count=0; model(); model_count=count;
    ram=ps1ram; which=1; count=0; st05__St05_step_scene_actor_intro((StgRec *)(ps1ram+R),ps1ram+SUB);
    FT_CHECK(count==model_count); FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0); FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
}
void functest_st05_St05_step_scene_actor_intro(void) {
    static const u16 ys[]={0,1,0x7FFF,0x8000,0xFFFF,0xFEDC,0x1234};
    static const s32 heights[]={0,1,-1,32767,-32768,0x12348001,0x7654FFFF};
    static const u8 phases[]={1,2,255}, scenes5[]={3,4,5,255}, scenes9[]={0,1,255}, fa4s[]={0,1,8,9,10,255};
    static const u32 scenes[]={0,1,2,0x10001,(u32)-1};
    unsigned i,j,k,l,n,t,m; FtGenHook *oldhook=ft_gen_hook;
    memcpy(saved,ps1ram,sizeof saved); memcpy(initial,saved,sizeof initial); for(i=0;i<256;i++) initial[TAB+i]=(u8)(i^0x93); ft_gen_hook=hook;
    for(m=0;m<3;m++) {
        for(i=0;i<256;i++) {
            exercise(i,0,i,i,i,ys[i%7],heights[i%7],4,0,1,m,i);
            exercise(0,0,0,0,i,ys[i%7],heights[i%7],0,1,0,m,i);
            exercise(2,255,i,i,i,0,0,0,0,0,m,i);
            for(j=0;j<2;j++) for(k=0;k<3;k++) exercise(j,phases[k],i,i,i,0,0,0,0,0,m,i+j+k);
        }
        for(i=0;i<7;i++) for(j=0;j<7;j++) exercise(0,0,0,0,i,ys[j],heights[i],0,0,0,m,i+j);
        for(i=0;i<4;i++) for(j=0;j<3;j++) for(k=0;k<5;k++) for(l=0;l<6;l++) for(n=0;n<2;n++) {
            t=i+j+k+l+n; exercise(3,n?255:1,fa4s[l],255,t,0,0,scenes5[i],scenes9[j],scenes[k],m,t);
        }
    }
    ft_gen_hook=oldhook; memcpy(ps1ram,saved,sizeof saved);
}
