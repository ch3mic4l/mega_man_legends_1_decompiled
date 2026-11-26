/* DATA-OK: synthetic records, tables, masks and offsets; no game data. */
/* Assembly model: three lbu-indexed actor pairs, lh x/z distances accumulated
 * modulo 2^32, the first eligible pair's ordered byte/halfword writes, then
 * the block/damage/handler calls and the jump-table transition (states 1..10).
 * Raw image accesses are PS1-layout: all offsets below address complete RAM. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/st05obj.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st05__Stg_update_paired_actor(StgRec *obj);
#define REC 0x1E0000u
#define HADDR (PS1_KSEG0_BASE + 0x12000u)
#define KH 900
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], alternate[PS1_RAM_SIZE];
static u8 *ram;
static u32 random_state = 0x13E6C;
static u32 rnd(void) { random_state ^= random_state << 13; random_state ^= random_state >> 17; random_state ^= random_state << 5; return random_state; }
static u32 r32(u32 o) { u32 v; memcpy(&v,ram+o,4); return v; }
static u16 r16(u32 o) { u16 v; memcpy(&v,ram+o,2); return v; }
static void w32(u32 o,u32 v) { memcpy(ram+o,&v,4); }
static void w16(u32 o,u16 v) { memcpy(ram+o,&v,2); }
static u32 ptr(u32 o) { return r32(o)&(PS1_RAM_SIZE-1); }
static u32 hash(void) { u32 h=0,i; for(i=0;i<0x380;i++) h=h*33+ram[REC+i]; return h; }
typedef struct { int kind; u32 a,b,c,h; } Event;
static Event logbuf[2][12];
static int nlog, which, block_result, cone_result, damage_state, handler_state;
static u16 handler_flags, damage_flags;
static u8 frame;
static void event(int kind,u32 a,u32 b,u32 c) {
    Event e={kind,a,b,c,hash()};
    if(nlog<12) logbuf[which][nlog]=e;
    nlog++;
    if(kind==FTG_ST05_6254 && damage_state>=0) {
        ram[REC+9]=(u8)damage_state; w16(REC+0x308,damage_flags);
    }
    if(kind==KH && handler_state>=0) {
        ram[REC+9]=(u8)handler_state; w16(REC+0x308,handler_flags);
        w16(REC+0x312,0x8000); w16(REC+0x35A,1);
    }
    if(kind==FTG_ST05_6528) w16(REC+0x308,r16(REC+0x308)^0x80);
}
static u32 off(const void *p) { return (u32)((const u8 *)p-ps1ram); }
static long long hook(int kind,long long a,long long b,long long c) {
    (void)c;
    event(kind,off((void *)(intptr_t)a),kind==FTG_3648C?off((void *)(intptr_t)b):0,0);
    return kind==FTG_3648C?block_result:1;
}
static s32 cone(VECTOR *a,s32 b,s32 c,VECTOR *d,s32 e,s32 f) {
    event(FTG_31DCC,off(a),(u32)b,(u32)c);
    FT_CHECK(off(d)==0xB51CC && e==(s16)r16(0xB5206) && f==0x800);
    return cone_result;
}
static void handler(StgRec *obj) { event(KH,off(obj),0,0); }
static const Ps1FnEntry handlers[]={{HADDR,(void (*)(void))handler}};
static const char *const names[]={"ovlbig2_st05_handler"};
static const Ps1FnTable table={handlers,names,1,NULL,0};

static void model(int mutant) {
    u32 k,a,b,p,q,x,z,side,t;
    u16 flags;
    if(!r32(0x138078) && r32(0x138020)!=frame) {
        if(r32(0x138080)) w32(0x138080,r32(0x138080)-1);
        else {
            for(k=0;k<3;k++) {
                a=ptr(0x1380A0+4*ram[0x1317C0+2*k]);
                b=ptr(0x1380A0+4*ram[0x1317C1+2*k]);
                w32(0x137F48,r32(0x1380A0+4*ram[0x1317C0+2*k]));
                w32(0x137F4C,r32(0x1380A0+4*ram[0x1317C1+2*k]));
                x=(u32)((s32)(s16)r16(a+20)-(s16)r16(b+20));
                z=(u32)((s32)(s16)r16(a+24)-(s16)r16(b+24));
                w32(0x138028+4*k,x*x+z*z);
            }
            for(k=0;k<3;k++) {
                if(r32(0x138028+4*k)>(mutant?0x7FFFu:0x7FFFFFu)) continue;
                a=ram[0x1317C0+2*k]; b=ram[0x1317C1+2*k];
                w32(0x137F48,r32(0x1380A0+4*a)); w32(0x137F4C,r32(0x1380A0+4*b));
                w32(0x137F50,r32(0x1380B8+4*a)); w32(0x137F54,r32(0x1380B8+4*b));
                p=ptr(0x137F48); q=ptr(0x137F4C);
                if(!((ram[p+15]|ram[q+15])&64) || ((ram[p+14]|ram[q+14])&76)) continue;
                for(side=0;side<2;side++) {
                    p=ptr(side?0x137F4C:0x137F48); q=ptr(side?0x137F54:0x137F50);
                    ram[p+13]=(u8)(side?a:b); ram[p+14]|=2;
                    if(ram[p+15]&64) { ram[p+14]|=128;ram[p+9]=8; }
                    else ram[p+9]=7;
                    ram[q+9]=10;w16(p+10,0);w16(q+10,0);
                }
                w32(0x138078,1);break;
            }
        }
        w32(0x138020,frame);
    }
    event(FTG_3648C,REC+0x32C,REC,0);
    flags=r16(REC+0x308);w16(REC+0x308,block_result?flags|16:flags&~16);
    if(r16(REC+0x308)&2) event(FTG_ST05_6254,REC,0,0);
    event(KH,REC,0,0);
    flags=r16(REC+0x308);
    if(flags&1) {
        switch(ram[REC+9]) {
        case 1: ram[REC+9]=ram[0x1317C8+ram[REC+3]];break;
        case 9:
            event(FTG_31DCC,REC+28,(u32)(s32)(s16)r16(REC+0x56),0x400);
            if(cone_result) event(FTG_ST05_6528,REC,0,0);
            else w16(REC+0x308,flags&~32);
            ram[REC+9]=5;break;
        case 6:case 7:ram[REC+9]=5;break;
        case 5:ram[REC+9]=flags&32?2:1;break;
        case 4:ram[REC+9]=2;break;
        case 3:ram[REC+9]=1;break;
        case 10:w16(REC+0x308,flags&~128);ram[REC+9]=5;break;
        default:ram[REC+9]=0;break;
        }
        w16(REC+10,0);w16(REC+0x308,r16(REC+0x308)&~1);
    }
    t=r16(REC+0x312);if(t)w16(REC+0x312,t-1);
    t=r16(REC+0x35A);if(t)w16(REC+0x35A,t-1);
}
void functest_st05_Stg_update_paired_actor(void) {
    u8 *save=malloc(PS1_RAM_SIZE),scratch[PS1_SCRATCH_SIZE];
    u32 i,j,k,changed=0;int want;
    FT_CHECK(save!=NULL);if(!save)return;
    memcpy(save,ps1ram,PS1_RAM_SIZE);memcpy(scratch,g_scratch,sizeof scratch);
    pc_r4_install(&table);ft_gen_hook=hook;ft_st1a_wrap=1;ft_hook_Bearing_in_opposed_windows_vec=cone;
    for(i=0;i<1400;i++) {
        ram=initial;for(j=0;j<PS1_RAM_SIZE;j++)ram[j]=(u8)(j*17u+i);
        for(j=0;j<6;j++) {
            u32 p=0x1D0000+j*0x800;
            w32(0x1380A0+4*j,PS1_KSEG0_BASE+p);
            w32(0x1380B8+4*j,PS1_KSEG0_BASE+p+0x400);
            ram[0x1317C0+j]=(u8)(i%9==0?j/2:j);
            w16(p+20,(i%5==0)?(j&1?32767:32768):rnd()%5000);
            w16(p+24,(i%5==0)?(j&1?32767:32768):rnd()%5000);
            ram[p+14]=(u8)(i%4?0:rnd());ram[p+15]=(u8)(i%3?64:rnd());
        }
        w32(0x138078,i%7==0);w32(0x138080,i%11==0?rnd():0);
        frame=(u8)i;w32(0x138020,i%13==0?frame:(u32)frame+1);
        ram[REC+9]=(u8)(i%16);ram[REC+3]=(u8)(i%8);
        w16(REC+0x308,(u16)rnd());w16(REC+0x312,(u16)(i%5?rnd():0));w16(REC+0x35A,(u16)(i%3?rnd():0));
        for(j=0;j<16;j++)w32(0x1313F8+4*j,HADDR);
        for(j=0;j<8;j++)ram[0x1317C8+j]=(u8)(rnd()%11);
        block_result=(int)(i&1);cone_result=(int)(i&2);
        damage_state=i%3==0?(int)(i%11):-1;damage_flags=(u16)rnd();
        handler_state=i%2==0?(int)(i%16):-1;handler_flags=(u16)rnd();
        memcpy(expected,initial,PS1_RAM_SIZE);ram=expected;which=0;nlog=0;memset(logbuf,0,sizeof logbuf);model(0);want=nlog;
        memcpy(alternate,initial,PS1_RAM_SIZE);ram=alternate;which=1;nlog=0;model(1);changed+=memcmp(alternate,expected,PS1_RAM_SIZE)!=0;
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;which=1;nlog=0;memset(logbuf[1],0,sizeof logbuf[1]);g_scratch[0]=frame;
        st05__Stg_update_paired_actor((StgRec *)(ps1ram+REC));
        FT_CHECK(nlog==want);FT_CHECK(memcmp(logbuf[0],logbuf[1],sizeof logbuf[0])==0);
        k=0;while(k<PS1_RAM_SIZE && expected[k]==ps1ram[k])k++;
        FT_CHECK(k==PS1_RAM_SIZE);
    }
    FT_CHECK(changed>20);
    ft_gen_hook=NULL;ft_st1a_wrap=0;ft_hook_Bearing_in_opposed_windows_vec=NULL;pc_r4_install(NULL);
    memcpy(ps1ram,save,PS1_RAM_SIZE);memcpy(g_scratch,scratch,sizeof scratch);free(save);
}
