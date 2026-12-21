/* DATA-OK: synthetic four-byte sequence entries, cursor aliases and counters.
 * Asm steps each stream once: signed duration <=0 resets its halfword
 * counter and adds duration*4 to the stored cursor; increment wraps at 16
 * bits, equality advances and calls D404 then D320. It does not retry jumps. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void st00__Stg_step_sequences_ab(StgRec *);
#define REC 0x140000u
#define GLOBAL 0x122460u
#define RETARGET 0x170000u
#define WIN 0x100u
static u8 saved[PS1_RAM_SIZE],initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE];
static struct Event { int kind;long long a,b,c,d;u8 g[16],r[WIN]; } events[4];
static unsigned count,seen,change;
static s32 result(unsigned n) { u32 v=(change?0xf1234500u:0x71234500u)+n;return v<=2147483647u?(s32)v:(s32)((int64_t)v-4294967296ll); }
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static u32 get32(const u8 *p) { u32 v;memcpy(&v,p,4);return v; }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static s32 signed16(u16 v) { return v<32768?v:(s32)v-65536; }
static void effect(u8 *img,unsigned n) {
    /* PS1-layout: img spans all RAM. Every callee may change record+0x88;
     * the first stream's final call may replace the second stream's cursor,
     * tick counter and synthetic entry before that stream is read. */
    if(!change) return;
    put32(img+REC+0x88,0x24681357u+n);
    if(n==1) {
        put32(img+GLOBAL+8,PS1_KSEG0_BASE+RETARGET);put16(img+GLOBAL+12,0);
        put16(img+RETARGET+2,1);img[RETARGET+4]=0xd9;
    }
}
static s32 record(int kind,long long a,long long b,long long c,long long d) {
    struct Event *e=&events[count];
    e->kind=kind;e->a=a;e->b=b;e->c=c;e->d=d;
    memcpy(e->g,expected+GLOBAL,16);memcpy(e->r,expected+REC,WIN);
    effect(expected,count);return result(count++);
}
static long long call(int kind,long long a,long long b,long long c,long long d) {
    FT_CHECK(seen<count);
    if(seen>=count) return 0;
    struct Event *e=&events[seen];
    FT_CHECK(kind==e->kind && a==e->a && b==e->b && c==e->c && d==e->d);
    FT_CHECK(memcmp(ps1ram+GLOBAL,e->g,16)==0 && memcmp(ps1ram+REC,e->r,WIN)==0);
    effect(ps1ram,seen);return result(seen++);
}
static void model(void) {
    for(unsigned stream=0;stream<2;stream++) {
        u8 *g=expected+GLOBAL+stream*8;
        u32 cursor=get32(g),off=cursor&0x1fffffu;
        s32 duration=signed16(get16(expected+off+2));
        /* PS1-layout: stream cursor word at +0 and tick counter halfword at +4. */
        if(duration<=0) { put16(g+4,0);cursor+=(u32)(duration*4);put32(g,cursor); }
        u16 n=(u16)(get16(g+4)+1);put16(g+4,n);
        off=cursor&0x1fffffu;
        if(signed16(n)==signed16(get16(expected+off+2))) {
            /* PS1-layout: advance the cursor at +0 and reset the counter at +4. */
            put32(g,cursor+4);put16(g+4,0);
            s32 result=record(FTA_D404,expected[off+4],0x2a,0x33,6);
            record(FTA_D320,get32(expected+REC+0x88),stream?0x130012:0x110010,result,0);
        }
    }
}
static void exercise(unsigned changes) {
    memcpy(ps1ram,expected,sizeof expected);count=seen=0;change=changes;model();
    st00__Stg_step_sequences_ab((StgRec *)(ps1ram+REC));
    FT_CHECK(seen==count);FT_CHECK(memcmp(ps1ram,expected,sizeof expected)==0);
}
void functest_st00_Stg_step_sequences_ab(void) {
    static const s32 duration[]={1,2,2,0,-1,-2,32767,32767,1,-32768,-1};
    static const u16 counter[]={0,0,1,5,23,0,32766,32767,65535,65535,0};
    static const u32 aliases[]={0,PS1_KSEG0_BASE,PS1_KSEG1_BASE};
    FtAnimHook *oldhook=ft_hook_anim;
    unsigned a,b,alias,k,stream,i,target,bit,cases=0;
    memcpy(saved,ps1ram,sizeof saved);
    for(i=0;i<sizeof initial;i++) initial[i]=(u8)(i*37+11);
    ft_hook_anim=call;
    for(a=0;a<11;a++) for(b=0;b<11;b++) for(alias=0;alias<3;alias++) for(k=0;k<2;k++) {
        memcpy(expected,initial,sizeof expected);
        for(stream=0;stream<2;stream++) {
            unsigned mode=stream?b:a;
            u32 off=0x180008+stream*0x1000;
            /* Also exercise the null cursor's defined low-RAM path. */
            if(alias==0 && mode<4) off=stream*0x400;
            put32(expected+GLOBAL+stream*8,aliases[alias]+off);
            put16(expected+GLOBAL+stream*8+4,counter[mode]);
            put16(expected+off+2,(u16)duration[mode]);
            if(duration[mode]<0) {
                off+=(u32)(duration[mode]*4);
                put16(expected+off+2,mode==10?0xfffe:mode==5?2:1);
            }
            expected[off+4]=(u8)(a*23+b*71+stream);
        }
        exercise(k);cases++;
    }
    /* A middle counter bit must prevent equality with duration 1. The other
     * stream also misses, so callback effects cannot obscure this decision. */
    for(target=0;target<2;target++) for(bit=0;bit<16;bit++) for(alias=0;alias<3;alias++) {
        memcpy(expected,initial,sizeof expected);
        for(stream=0;stream<2;stream++) {
            u32 off=0x180008+stream*0x1000;
            put32(expected+GLOBAL+stream*8,aliases[alias]+off);
            put16(expected+GLOBAL+stream*8+4,stream==target?(u16)(1u<<bit):0);
            put16(expected+off+2,stream==target?1:2);expected[off+4]=(u8)(0x71+stream);
        }
        exercise(0);cases++;
    }
    FT_CHECK(cases==822);
    ft_hook_anim=oldhook;
    memcpy(ps1ram,saved,sizeof saved);
    FT_CHECK(memcmp(ps1ram,saved,sizeof saved)==0);
    FT_CHECK(ft_hook_anim==oldhook);
}
