/* DATA-OK: synthetic particles, primitive buffer and deterministic trigonometry. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st14__Stg_fx_sparks_update(StgRec *);
void st1a__Stg_fx_sparks_update(StgRec *);
void st0e__Stg_fx_sparks_update(StgRec *);
#define REC 0x1c0000u
#define OBJ 0x1c1000u
#define PACKET 0x1d0000u
#define COUNT 0x988fcu

static unsigned rng, trig;
static u8 *lookup(s32 id) { FT_CHECK(id==-3); return ps1ram+OBJ; }
static long long gen(int kind,long long a,long long b,long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind==FTG_RAND); return rng++;
}
static long long trigonometry(int kind,long long a,long long b,long long c) {
    (void)a; (void)b; (void)c; trig++;
    FT_CHECK(kind==FTG_RSIN || kind==FTG_RCOS);
    return kind==FTG_RSIN?4096:0;
}
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void w32(u8 *p,u32 v) { memcpy(p,&v,4); }
static u16 r16(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static u32 r32(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
void functest_st14_Stg_fx_sparks_update(void) {
    u8 *save=malloc(PS1_RAM_SIZE), oldscr[PS1_SCRATCH_SIZE]; unsigned member,flag,case_no,i;
    void (*const functions[])(StgRec *)={st14__Stg_fx_sparks_update,st1a__Stg_fx_sparks_update,st0e__Stg_fx_sparks_update};
    const s16 radii[]={7,25,26,27,-32768,-1,0,32767,8,24};
    const u32 tables[]={0x115a64u,0x138d08u,0x110c00u};
    FT_CHECK(save!=NULL); if(!save) return;
    memcpy(save,ps1ram,PS1_RAM_SIZE); memcpy(oldscr,g_scratch,sizeof oldscr);
    for(member=0;member<3;member++) for(flag=0;flag<2;flag++) for(case_no=0;case_no<10;case_no++) {
        /* Every family copy must preserve the signed radius from the assembly. */
        StgRec *r=(StgRec *)(ps1ram+REC), *obj=(StgRec *)(ps1ram+OBJ);
        u8 *e=(u8 *)r+0x28, expected[32]; unsigned n=0, draws=10; /* PS1-layout */
        memset(r,0,sizeof *r); memset(obj,0,sizeof *obj); memset(ps1ram+PACKET,0x5a,128);
        r->f0C=(u8)-3; r->f03=1; obj->f38.x=-100; obj->f38.y=200; obj->f38.z=-300;
        ps1ram[tables[member]+8]=13; w16(ps1ram+tables[member]+10,7); w16(ps1ram+tables[member]+12,200);
        for(i=0;i<4;i++) {
            e[i*8]=i+1; e[i*8+1]=i+2; e[i*8+2]=(i==2)?2:0;
            e[i*8+3]=5+i; e[i*8+4]=(i==0?2:3);
            w16(e+i*8+6, i==0?9: i==1?23: i==2?50:radii[case_no]);
        }
        memcpy(expected,e,32); w16(g_scratch+2,flag); w32(g_scratch+0x70,(PS1_KSEG0_BASE + PACKET)); w32(ps1ram+COUNT,0);
        for(i=0;i<4;i++) {
            u8 *q=expected+i*8;
            if(q[2]) { q[2]--; continue; }
            s16 radius=(s16)r16(q+6); u8 bright=radius>=24?16:(u8)(radius-8);
            u32 col=0x52000000u | (((draws&7)+6)*bright&255)<<16 |
                    ((((draws+1)&7)+6)*bright&255)<<8 | ((((draws+2)&7)+6)*bright&255);
            u8 *packet=ps1ram+PACKET+n*32;
            u16 x0=(u16)(-100+radius),x1=(u16)(-100+radius+q[3]);
            /* Snapshot expected words separately: the real helper fills these slots. */
            w32(packet+0x14 /* PS1-layout */,col); w32(packet+0x1c /* PS1-layout */,(u32)x0|((u32)x1<<16)); /* PS1-layout */
            draws+=3; n++;
            if(flag && q[4]!=2) q[4]--;
            w16(q+6,(u16)(radius-q[4]));
            if((s16)r16(q+6)<8) {
                q[0]=draws++ &31; q[1]=draws++ &15; q[2]=(draws++ &63)+1;
                q[3]=13+(draws++ &31); q[4]=7; w16(q+6,200+(draws++ &63));
            }
        }
        rng=10; trig=0; ft_hook_Pool_record_of_id=lookup; ft_gen_hook=gen; ft_hook_debris=trigonometry;
        functions[member](r);
        ft_hook_Pool_record_of_id=NULL; ft_gen_hook=NULL; ft_hook_debris=NULL;
        FT_CHECK(rng==draws && trig==n*8 && r32(ps1ram+COUNT)==n);
        FT_CHECK(memcmp(e,expected,32)==0 && r32(g_scratch+0x70)==(PS1_KSEG0_BASE + PACKET)+n*32);
        for(i=0;i<n;i++) {
            u8 *p=ps1ram+PACKET+i*32; u32 xs=r32(p+0x1c); /* PS1-layout */
            FT_CHECK(r32(p+4)==r32(p+0x14)); /* PS1-layout */
            FT_CHECK(r32(p+8)==((xs&0xffff)|((u32)200<<16))); /* PS1-layout */
            FT_CHECK(r32(p)==((xs>>16)|((u32)200<<16)));
            FT_CHECK(r32(p+0x10)==((u32)(u16)-300<<16)+(u16)-300); /* PS1-layout */
            FT_CHECK(r32(p+0x0c)==0x10101 && r32(p+0x18)==0xe1000020); /* PS1-layout */
        }
    }
    memcpy(ps1ram,save,PS1_RAM_SIZE); memcpy(g_scratch,oldscr,sizeof oldscr); free(save);
}
