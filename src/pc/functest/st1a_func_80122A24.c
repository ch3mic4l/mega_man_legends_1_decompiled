/* DATA-OK: synthetic records/tables and a hand-derived instruction model.
 * Sound/allocation/free and sine/cosine are recorded; doubles change actor
 * fields so snapshots expose cached reads and store/call ordering. The real
 * ratan2 is a shared, unmodified callee of both executions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include <stdint.h>
#include <string.h>
void st1a__func_80122A24(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__func_80122A24), StgFn), "handler signature");
#define REC 0x1e0000u
#define SIZE 0x2000u
#define TABLE 0x133160u
#define PLAYER 0xb51c4u
#define MODE 0xc1b6bu
static u8 initial[SIZE], expected[SIZE], alternative[SIZE];
typedef struct { int kind; s32 a; u32 b; u8 state[SIZE]; } Event;
typedef struct { unsigned n; Event event[18]; } Log;
static Log wanted, actual;
static Log *logp;
static u8 *image;
static unsigned alloc_index, null_mask, scribble, case_index;
/* PS1-layout: these helpers read/write complete little-endian synthetic buffers. */
static u16 half(const u8 *p) { return (u16)(p[0] | (u32)p[1]<<8); }
static void put(u8 *p,u32 v,unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(v>>(8*i)); }
static s32 trig(int kind,s32 angle) { return (s32)((u32)angle*(kind==FTG_RSIN?173u:251u)+0x7ff5u); }
static u32 event(int kind,s32 a,u32 b) {
    Event *e=&logp->event[logp->n++]; unsigned i=alloc_index;
    e->kind=kind; e->a=a; e->b=b; memcpy(e->state,image,SIZE);
    if(scribble && (kind==1 || kind==2 || kind==3)) {
        put(image+0x14,0xfffeu+case_index+i,2); put(image+0x18,0x7ffdu-case_index-i,2);
        image[10]=(u8)(case_index+i*13u);
    }
    if(kind!=2) return 0;
    alloc_index++;
    return (null_mask&(1u<<i))?0:REC+0x1000+i*0x100;
}
static void sound(s16 id,void *pos) { event(1,id,(u32)((u8 *)pos-ps1ram)); }
static u8 *alloc(void) { u32 p=event(2,0,0); return p?ps1ram+p:NULL; }
static void release(int kind,long long p) { FT_CHECK(kind==FTP_18D8); event(3,0,(u32)((u8 *)(intptr_t)p-ps1ram)); }
static long long trighook(int kind,long long a,long long b,long long c) {
    (void)b; (void)c; event(kind,(s32)a,0); return trig(kind,(s32)a);
}
/* PS1-layout: actor +9/+10, position +14..1b, color +b4; effect +0/+2/+3,
 * direction +44/+46/+48 and position +14..1b are literal ASM offsets. */
static void model(unsigned mutant) {
    u8 *r=image,*effect; s32 heading; unsigned n,i; u32 p,color;
    /* PS1-layout: actor phase +9, countdown +a and position +14..1b. */
    if(r[9]==0) {
        /* PS1-layout: actor phase +9 and countdown +a. */
        r[10]=16; r[9]++;
        if((s16)half(r+0x16)>=-30) {
            event(1,0x1f6,REC+0x14);
            /* PS1-layout: signed X/Z at +14/+18 of the actor. */
            heading=ratan2((s16)half(ps1ram+PLAYER)-(s16)half(r+0x14),(s16)half(ps1ram+PLAYER+4)-(s16)half(r+0x18));
            n=(s8)ps1ram[MODE]>=2?5:3;
            for(i=0;i<n;i++) {
                p=event(2,0,0); if(!p) continue; effect=image+p-REC;
                /* PS1-layout: effect kind +0/+2/+3, direction +44..49, position +14..1b. */
                effect[0]=1; effect[2]=0x32; effect[3]=3;
                event(FTG_RSIN,heading+(s16)half(ps1ram+TABLE+i*2),0);
                put(effect+0x44,trig(FTG_RSIN,heading+(s16)half(ps1ram+TABLE+i*2)),2);
                put(effect+0x46,0,2);
                event(FTG_RCOS,heading+(s16)half(ps1ram+TABLE+i*2),0);
                put(effect+0x48,trig(FTG_RCOS,heading+(s16)half(ps1ram+TABLE+i*2)),2);
                memcpy(effect+0x14,r+0x14,8);
            }
        }
    } else { /* PS1-layout: countdown +a; release when it reaches zero. */
        /* PS1-layout: countdown byte +a. */
        r[10]--; if(r[10]==0) event(3,0,REC); }
    /* PS1-layout: countdown +a packs the color word +b4. */
    color=r[10];
    put(r+0xb4,(color*8u)|(color*0x800u)|(color*(mutant?0x40000u:0x80000u))|0x02000000u,4);
}
void functest_st1a_func_80122A24(void) {
    static const s16 heights[]={-32768,-31,-30,-1,0,32767};
    static const s8 modes[]={-128,-1,0,1,2,127};
    u8 saved[SIZE], save_table[10], save_player[8], save_mode=ps1ram[MODE];
    unsigned i,killed=0;
    memcpy(saved,ps1ram+REC,SIZE); memcpy(save_table,ps1ram+TABLE,10); memcpy(save_player,ps1ram+PLAYER,8);
    for(case_index=0;case_index<3072;case_index++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(case_index*73u+i*37u);
        for(i=0;i<5;i++) put(ps1ram+TABLE+i*2,(case_index*113u+i*0x7001u),2);
        put(ps1ram+PLAYER,case_index*271u,2); put(ps1ram+PLAYER+4,0xffffu-case_index*137u,2);
        ps1ram[MODE]=(u8)modes[(case_index/24)%6];
        initial[9]=(case_index%4)?(u8)(case_index%255+1):0;
        initial[10]=(u8)(case_index/4); put(initial+0x16,(u16)heights[(case_index/4)%6],2);
        scribble=(case_index/144)%2; null_mask=(case_index/288)%32;
        memset(&wanted,0,sizeof wanted); image=expected; memcpy(image,initial,SIZE); logp=&wanted; alloc_index=0; model(0);
        memset(&actual,0,sizeof actual); memcpy(ps1ram+REC,initial,SIZE); image=ps1ram+REC; logp=&actual; alloc_index=0;
        ft_hook_func_8001A050=sound; ft_hook_func_80031518=alloc; ft_hook_pool=release; ft_hook_debris=trighook;
        st1a__func_80122A24((StgRec *)(ps1ram+REC));
        ft_hook_func_8001A050=NULL; ft_hook_func_80031518=NULL; ft_hook_pool=NULL; ft_hook_debris=NULL;
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
        image=alternative; memcpy(image,initial,SIZE); logp=&actual; memset(&actual,0,sizeof actual); alloc_index=0; model(1);
        if(memcmp(expected,alternative,SIZE)) killed++;
    }
    FT_CHECK(killed>2000);
    memcpy(ps1ram+REC,saved,SIZE); memcpy(ps1ram+TABLE,save_table,10); memcpy(ps1ram+PLAYER,save_player,8); ps1ram[MODE]=save_mode;
}
