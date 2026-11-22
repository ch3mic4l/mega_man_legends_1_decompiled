/* DATA-OK: synthetic scroll row, display buffer and GPU packets. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st14__Stg_vram_strip_scroll(StgRec *);
void st0e__Stg_vram_strip_scroll(StgRec *);
void st11__Stg_vram_strip_scroll(StgRec *);
void st09__Stg_vram_strip_scroll(StgRec *);
#define REC 0x1c0000u
#define DB 0x1c2000u
#define PACKET 0x1d0000u

#define DBPTR 0x98934u
static int flag_result, queries;
static s32 flag_hook(u32 id) { FT_CHECK(id==0x4321); queries++; return flag_result; }
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void w32(u8 *p,u32 v) { memcpy(p,&v,4); }
static u32 rd32(u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static u32 xy(s32 x,s32 y) { return (u16)x | ((u32)(u16)y<<16); }
static void expect_move(u8 *buf,int index,int x,int y,int width,int height,int dx,int dy,u32 old_link) {
    u8 *p=buf+index*24;
    w32(p,((width && height)?0x05000000u:0)|old_link);
    w32(p+4 /* PS1-layout */,0x01000000u); w32(p+8 /* PS1-layout */,(1u << 31)); /* PS1-layout */
    w32(p+12 /* PS1-layout */,xy(x,y)); w32(p+16 /* PS1-layout */,xy(dx,dy)); w32(p+20 /* PS1-layout */,xy(width,height)); /* PS1-layout */
}
void functest_st14_Stg_vram_strip_scroll(void) {
    u8 *save=malloc(PS1_RAM_SIZE), oldscr[PS1_SCRATCH_SIZE];
    unsigned member,enabled,mode_i,row_i,step,state_i;
    void (*const functions[])(StgRec *)={st14__Stg_vram_strip_scroll,st0e__Stg_vram_strip_scroll,st11__Stg_vram_strip_scroll,st09__Stg_vram_strip_scroll};
    const u32 rows[]={0x1161b0u,0x110c1cu,0x10e230u,0x11e3e0u};
    const u8 states[]={0,1,2,17,63,64,127,128,255};
    const u8 modes[]={0,1,2,3,0xff}, row_indices[]={0,1,3};
    FT_CHECK(save!=NULL); if(!save) return;
    memcpy(save,ps1ram,PS1_RAM_SIZE); memcpy(oldscr,g_scratch,sizeof oldscr);
    for(member=0;member<4;member++) for(enabled=0;enabled<2;enabled++)
    for(mode_i=0;mode_i<sizeof modes;mode_i++) for(row_i=0;row_i<sizeof row_indices;row_i++)
    for(step=0;step<2;step++) for(state_i=0;state_i<sizeof states;state_i++) {
        StgRec *r=(StgRec *)(ps1ram+REC); u8 expected[96];
        int a=states[state_i], n=0, mode=modes[mode_i]; u32 link=0x00abcdefu;
        u8 *row=ps1ram+rows[member]+row_indices[row_i]*12;
        memset(r,0,sizeof *r); memset(ps1ram+PACKET,0x5a,96); memset(expected,0x5a,sizeof expected);
        r->f03=row_indices[row_i]; r->f0C=mode; r->f0B=step; r->state=a;
        memset(ps1ram+rows[member],0,60); /* Five real 12-byte rows; unused rows stay distinct. */
        /* PS1-layout: row x0/y0/x1/y1 at 0/2/4/6, step at 8, scene flag at 10. */
        w16(row,100); w16(row+2,200); w16(row+4,300); w16(row+6,400);
        row[8]=7; w16(row+10,0x4321);
        w32(ps1ram+DBPTR,(PS1_KSEG0_BASE + DB)); w32(ps1ram+DB+0x88,0x7fabcdefu);
        w32(g_scratch+0x70,(PS1_KSEG0_BASE + PACKET));
        if(enabled) {
            if(mode!=2) {
                expect_move(expected,n,100,200+a,16,64-a,100,136,link); link=PACKET+n++*24;
                if(a) { expect_move(expected,n,100,200,16,a,100,200-a,link); link=PACKET+n++*24; }
            }
            a/=2;
            if(mode!=1) {
                expect_move(expected,n,300,400+a,8,32-a,300,368,link); link=PACKET+n++*24;
                if(a) { expect_move(expected,n,300,400,8,a,300,400-a,link); link=PACKET+n++*24; }
            }
        }
        queries=0; flag_result=enabled; ft_hook_Sce_flag_test=flag_hook;
        functions[member](r); ft_hook_Sce_flag_test=NULL;
        FT_CHECK(queries==1 && r->state==(enabled?((states[state_i]+(step?7:-7))&63):states[state_i]));
        FT_CHECK(rd32(g_scratch+0x70)==(PS1_KSEG0_BASE + PACKET)+n*24);
        FT_CHECK(rd32(ps1ram+DB+0x88)==(0x7f000000u|link));
        FT_CHECK(memcmp(expected,ps1ram+PACKET,sizeof expected)==0);
    }
    memcpy(ps1ram,save,PS1_RAM_SIZE); memcpy(g_scratch,oldscr,sizeof oldscr); free(save);
}
