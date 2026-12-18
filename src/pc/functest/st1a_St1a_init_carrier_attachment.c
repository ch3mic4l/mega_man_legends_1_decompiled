/* DATA-OK: synthetic RAM, literal instruction offsets, and a hand-derived model.
 * The entry byte selects four special cases or a carrier attachment initializer.
 * The bank/step/sound doubles snapshot state and change fields across calls.
 * The four-halfword helper runs for real against synthetic, saved globals. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__St1a_init_carrier_attachment(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__St1a_init_carrier_attachment), StgFn), "handler signature");
#define REC 0x1e0000u
#define SIZE 0x2000u
#define COPY 0x9a370u
#define SCRIPT 0x13311cu
static u8 initial[SIZE], expected[SIZE], alternative[SIZE];
typedef struct { int kind; u32 a,b; u8 state[SIZE]; } Event;
typedef struct { unsigned n; Event event[3]; } Log;
static Log wanted,actual;
static Log *logp;
static u8 *image;
static unsigned mode,fixture;
static u32 carrier;
/* PS1-layout: little-endian reads/writes within complete synthetic images. */
static u32 get(const u8 *p,unsigned n) { u32 v=0; unsigned i; for(i=0;i<n;i++) v|=(u32)p[i]<<(8*i); return v; }
static void put(u8 *p,u32 v,unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(v>>(8*i)); }
static void event(int kind,u32 a,u32 b) {
    Event *e=&logp->event[logp->n++]; e->kind=kind; e->a=a; e->b=b; memcpy(e->state,image,SIZE);
    if(kind==FTG_F9C4) {
        /* PS1-layout: the bank helper supplies carrier +d4 and may change phase +8/+b. */
        put(image+0xd4,PS1_A(ps1ram+carrier),4);
        if(mode&1) { image[8]=(u8)fixture; image[11]=(u8)(fixture^0xff); put(image+0x28,fixture*0x723456u,4); }
    } else if(kind==FTG_ST1A_2CC8 && (mode&2)) {
        /* PS1-layout: step helper changes the position +14, visible to the following sound. */
        put(image+0x14,fixture*971u,2); image[8]^=0x95;
    }
}
static long long hook(int kind,long long a,long long b,long long c) {
    (void)c; FT_CHECK(kind==FTG_F9C4 || kind==FTG_ST1A_2CC8);
    event(kind,(u32)((u8 *)(intptr_t)a-ps1ram),kind==FTG_F9C4?(u32)((u8 *)(intptr_t)b-ps1ram):0); return 0;
}
static void sound(s16 id,void *pos) { event(-1,(u32)id,(u32)((u8 *)pos-ps1ram)); }
static void model(unsigned mutant) {
    u8 *r=image,point[8]; unsigned j;
    /* PS1-layout: the four special kind bytes update phase +8, counters +a/+b, flags +0 or color +b4. */
    if(r[3]==255) { r[8]=7; r[11]=128; put(r+0xb4,0x02808080u,4); r[0]|=0x26; }
    else if(r[3]==254) { r[8]=8; r[10]=0; r[11]=16; }
    else if(r[3]==253) r[8]=9;
    else if(r[3]==252) {
        /* PS1-layout: 36b00 writes four halfwords at +2c from the three bytes and final halfword. */
        for(j=0;j<3;j++) put(r+0x2c+j*2,ps1ram[COPY+j],2);
        put(r+0x32,get(ps1ram+COPY+4,2),2); r[8]=10;
    } else {
        /* PS1-layout: four word clears +bc..cb, script +78, direction +44..4b saved at +cc. */
        memset(r+0xbc,0,16); put(r+0x78,PS1_A(ps1ram+SCRIPT),4); r[0]|=6; memcpy(r+0xcc,r+0x44,8);
        event(FTG_F9C4,REC,REC+3);
        /* PS1-layout: carrier attachment +1f8 supplies pos +14..1b, saved xyz +ac..b1 and fix +1c..27. */
        memcpy(point,image+(get(r+0xd4,4)&0x1fffffu)-REC+0x1f8,8); memcpy(r+0x14,point,8);
        for(j=0;j<3;j++) { put(r+0xac+j*2,get(point+j*2,2),2); put(r+0x1c+j*4,get(point+j*2,2)<<16,4); }
        memcpy(r+0x34,r+0x1c,16); memcpy(r+0x2c,r+0x14,8); put(r+0xb4,0x02808080u,4); put(r+0xb2,0,2);
        r[8]+=(mutant?2:1); r[11]++;
        event(FTG_ST1A_2CC8,REC,0); event(-1,0x1f4,REC+0x14);
    }
}
void functest_st1a_St1a_init_carrier_attachment(void) {
    static const u16 coords[]={0,1,0x7fff,0x8000,0xffff,0x5555,0xaaaa,0x100};
    u8 saved[SIZE],saved_copy[6]; unsigned i,j,killed=0;
    memcpy(saved,ps1ram+REC,SIZE); memcpy(saved_copy,ps1ram+COPY,6);
    for(fixture=0;fixture<4096;fixture++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(fixture*137u+i*31u);
        for(i=0;i<6;i++) ps1ram[COPY+i]=(u8)(fixture+i*53u);
        initial[3]=(u8)fixture; initial[8]=(u8)(fixture/16); initial[11]=(u8)(fixture/16+241);
        carrier=(fixture&256)?REC:REC+0x1000; mode=(fixture/512)%4;
        for(j=0;j<4;j++) put(initial+carrier-REC+0x1f8+j*2,coords[(fixture/256+j)%8],2);
        put(initial+0xd4,PS1_A(ps1ram+REC+0x800),4);
        memset(&wanted,0,sizeof wanted); memcpy(expected,initial,SIZE); image=expected; logp=&wanted; model(0);
        memset(&actual,0,sizeof actual); memcpy(ps1ram+REC,initial,SIZE); image=ps1ram+REC; logp=&actual;
        ft_gen_hook=hook; ft_hook_Sound_queue_command_at=sound; st1a__St1a_init_carrier_attachment((StgRec *)(ps1ram+REC)); ft_gen_hook=NULL; ft_hook_Sound_queue_command_at=NULL;
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
        image=alternative; memcpy(image,initial,SIZE); memset(&actual,0,sizeof actual); logp=&actual; model(1);
        if(memcmp(expected,alternative,SIZE)) killed++;
    }
    FT_CHECK(killed>4000);
    memcpy(ps1ram+REC,saved,SIZE); memcpy(ps1ram+COPY,saved_copy,6);
}
