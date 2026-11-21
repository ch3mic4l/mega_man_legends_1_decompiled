/* DATA-OK: synthetic queues and records. Instruction-derived queue oracle:
 * signed kind/argument halfwords, work-block copies, retries capped at nine,
 * result truncation and both queue resets. Doubles fingerprint full RAM at every call. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "actorhit.h"
#include <string.h>
void Contact_run_queue(void);
s32 __real_Contact_move_target(u32,u32,s32,s32);
s32 __real_Contact_test_object(u32,u32,u32,s32,u32,s32);
static u8 saved[PS1_RAM_SIZE], final[PS1_RAM_SIZE];
static unsigned active, modeling, row, cursor, count;
static u32 seed = 0x51BE4;
typedef struct { u32 args[6], kind, answer; unsigned long long ram; } Call;
static Call calls[512];
static u32 next(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static u32 word(u32 a) { u32 v; memcpy(&v,ps1ram+(a&0x1FFFFF),4); return v; }
static u16 half(u32 a) { u16 v; memcpy(&v,ps1ram+(a&0x1FFFFF),2); return v; }
static void put(u32 a,u32 v) { memcpy(ps1ram+(a&0x1FFFFF),&v,4); }
static void sh(u32 a,u16 v) { memcpy(ps1ram+(a&0x1FFFFF),&v,2); }
static u32 response(unsigned n) {
    if(row%5 == 0) return 0;
    if(row%5 == 1) return 0xABCD1234;
    if(row%5 == 2) return n%3 ? 0 : ((1u << 31) | 1u);
    if(row%5 == 3) return n%11 < 8 ? 0xFFFF0000 : 0;
    return (n%4 == 0) ? 0 : 0x8000+n;
}
static s32 observe(u32 kind,u32 a,u32 b,u32 c,u32 d,u32 e,u32 f) {
    Call got; unsigned j;
    memset(&got,0,sizeof got);
    got.args[0]=a;got.args[1]=b;got.args[2]=c;got.args[3]=d;got.args[4]=e;got.args[5]=f;got.kind=kind;
    got.ram=14695981039346656037ull;
    for(j=0;j<PS1_RAM_SIZE;j++)got.ram=(got.ram^ps1ram[j])*1099511628211ull;
    unsigned n = modeling ? count : cursor;
    got.answer=response(n);
    if(modeling) { FT_CHECK(count<512); if(count<512)calls[count++]=got; }
    else {
        FT_CHECK(cursor<count);
        if(cursor<count)FT_CHECK(memcmp(&got,&calls[cursor],sizeof got)==0);
        cursor++;
    }
    /* A callee changes an object coordinate. The next work-block build must
     * observe it; this also makes record/object snapshots observable. */
    put(0x110014,word(0x110014)+0x10001);
    return (s32)got.answer;
}
s32 Contact_move_target(u32 a,u32 b,s32 c,s32 d) {
    return active?observe(0,a,b,(u32)c,(u32)d,0,0):__real_Contact_move_target(a,b,c,d);
}
s32 Contact_test_object(u32 a,u32 b,u32 c,s32 d,u32 e,s32 f) {
    return active?observe(1,a,b,c,(u32)d,e,(u32)f):__real_Contact_test_object(a,b,c,d,e,f);
}
static void work(u32 obj) {
    u32 a,b,c;
    a=half(obj+0x38);sh(0x9A79C,a);sh(0x9A784,a);
    b=half(obj+0x3A);sh(0x9A79E,b);sh(0x9A786,b);
    c=half(obj+0x3C);
    put(0x9A7A4,a<<16);put(0x9A78C,a<<16);
    put(0x9A7A8,b<<16);put(0x9A790,b<<16);
    sh(0x9A7C4,0);sh(0x9A7C6,0);sh(0x9A7C8,0);
    sh(0x9A7B4,0);sh(0x9A7B6,0);sh(0x9A7B8,0);
    sh(0x9A7A0,c);sh(0x9A788,c);
    put(0x9A7AC,c<<16);put(0x9A794,c<<16);
    put(0x9A7F8,word(obj+0x14));put(0x9A7E8,word(obj+0x44));
}
static void oracle(void) {
    u32 t=0xBC360,n=0;
    while(t!=(word(0x98898)&0x1FFFFF)) {
        u32 r=0xBC058,hit=0,obj,target=word(t),kind,val; s32 arg;
        while(r!=(word(0x98894)&0x1FFFFF)) {
            obj=word(r);kind=(u32)(s32)(s16)half(r+4);arg=(s16)half(r+6);val=word(r+8);
            if(obj!=target && kind<8) {
                if(kind>=4)work(obj);
                if(!(kind&1))hit=(u32)observe(0,kind<4?obj:(PS1_KSEG0_BASE + 0x9A770),target,kind<4?(u32)arg:0xFFFFFFFF,kind<2?0:1,0,0);
                else hit=(u32)observe(1,kind<4?obj:(PS1_KSEG0_BASE + 0x9A770),target,obj,kind<4?(u32)arg:0xFFFFFFFF,val,kind<2?0:1);
            }
            if(hit)break;
            r+=12;
        }
        if(hit) { sh(target+0x7C,hit); if(++n<9)continue; }
        n=0;t+=4;
    }
    put(0x98894,(PS1_KSEG0_BASE + 0xBC058));put(0x98898,(PS1_KSEG0_BASE + 0xBC360));
}
/* Call fingerprints cover all RAM, including intermediate result stores and
 * work-block rebuilding; the final comparison checks every byte directly. */
static void one(unsigned r) {
    unsigned i,k;row=r;
    memset(ps1ram,0xA5,PS1_RAM_SIZE);
    for(i=0;i<3;i++) {
        put(0xBC360+i*4,(PS1_KSEG0_BASE + 0x120000)+i*0x1000);
        for(k=0;k<0x90;k+=4)put(0x120000+i*0x1000+k,next());
    }
    for(i=0;i<12;i++) {
        put(0xBC058+i*12,i==0?(PS1_KSEG0_BASE + 0x120000):(PS1_KSEG0_BASE + 0x110000)+(i-1)*0x100);
        sh(0xBC05C+i*12,i==11?0xFFFF:(i==10?8:(i+row)%8));
        sh(0xBC05E + i*12,(i&1)?0x8001:0x7FFE);put(0xBC060+i*12,next());
        for(k=0;k<0x80;k+=4)put(0x110000+i*0x100+k,next());
    }
    put(0x98894,(PS1_KSEG0_BASE + 0xBC058)+(row%7==0?0:12*12));
    put(0x98898,(PS1_KSEG0_BASE + 0xBC360)+(row%11==0?0:3*4));
    if (row >= 35) {
        /* The object's Z source aliases work.position[0]. The assembly stores
         * X before fetching Z, so a three-coordinate snapshot is incorrect. */
        put(0xBC058,(PS1_KSEG0_BASE + 0x9A748));sh(0xBC05C,row-31);
        sh(0x9A780,0x1111);sh(0x9A782,0x2222);sh(0x9A784,0x3333);
        put(0x98894,(PS1_KSEG0_BASE + 0xBC064));put(0x98898,(PS1_KSEG0_BASE + 0xBC364));
    }
    memcpy(saved,ps1ram,sizeof saved);modeling=1;count=0;oracle();memcpy(final,ps1ram,sizeof final);
    memcpy(ps1ram,saved,sizeof saved);modeling=0;cursor=0;active=1;
    Contact_run_queue();active=0;
    FT_CHECK(cursor==count);FT_CHECK(memcmp(ps1ram,final,sizeof final)==0);
}
void functest_Contact_run_queue(void) { unsigned i;for(i=0;i<39;i++)one(i);memcpy(ps1ram,saved,sizeof saved); }
