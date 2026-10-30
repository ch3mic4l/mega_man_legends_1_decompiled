/* DATA-OK: synthetic records; the oracle follows signed loads and call/store order. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__func_80122DEC(StgRec *);
void st1a__func_80122FA0(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__func_80122DEC),StgFn),"fade handler type");
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__func_80122FA0),StgFn),"fade twin type");
#define REC 0x1e0000u
#define SIZE 0x10cu
typedef struct { unsigned kind; s32 channels[4]; u8 record[SIZE]; } Event;
typedef struct { unsigned count; Event events[2]; } Log;
static u8 initial[SIZE],expected[SIZE],*image;
static Log actual,wanted,*logp;
static unsigned mode;
/* PS1-layout: the instructions load signed halfwords from +14 and +2c. */
static s32 half(const u8 *p) { unsigned v=p[0]|(unsigned)p[1]<<8; return v<32768?(s32)v:(s32)v-65536; } /* PS1-layout: little-endian synthetic packet/record bytes. */
static void record(unsigned kind,const s32 *channels) {
    Event *e=&logp->events[logp->count++];
    e->kind=kind; if(channels) memcpy(e->channels,channels,sizeof e->channels);
    memcpy(e->record,image,SIZE);
    if(kind==1) {
        if(mode==1) { image[10]=255; image[11]=0; }
        if(mode==2) { image[10]=0; image[11]=0; }
        if(mode==3) { image[10]=128; image[11]=127; }
        image[5]^=0x91;
    } else image[8]^=0x42;
}
static void blend(s32 a,s32 b,s32 c,s32 d) {
    s32 channels[4]={a,b,c,d}; record(1,channels);
}
static void release(int kind,long long address) {
    FT_CHECK(kind==FTP_18D8);
    FT_CHECK((u8 *)(intptr_t)address==ps1ram+REC);
    record(2,NULL);
}
static void model(void) {
    s32 channels[4]; unsigned i,step=image[10],steps=image[11];
    if(steps) {
        /* Widen each product independently; the instruction operands fit s32. */
        for(i=0;i<4;i++) {
            int64_t to=half(image+0x2c+2*i),from=half(image+0x14+2*i);
            channels[i]=(s32)((to*((s32)steps-(s32)step)+from*step)/steps);
        }
        record(1,channels);
        image[10]=(u8)(image[10]+1);
        if(image[11]>=image[10]) return;
    }
    record(2,NULL);
}
void functest_st1a_colour_fades(void) {
    StgFn *handlers[]={st1a__func_80122DEC,st1a__func_80122FA0};
    u8 saved[SIZE]; FtFadeHook *old_fade=ft_hook_fade; FtPoolHook *old_pool=ft_hook_pool;
    unsigned handler,steps,step,i;
    memcpy(saved,ps1ram+REC,SIZE);
    for(handler=0;handler<2;handler++) for(mode=0;mode<4;mode++)
    for(steps=0;steps<256;steps++) for(step=0;step<256;step++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(i*37u+steps*71u+step*11u);
        initial[10]=(u8)step; initial[11]=(u8)steps;
        /* These two channels cover -32768 and 32767, including extrapolation. */
        initial[0x14]=0; initial[0x15]=128;
        initial[0x2c]=255; initial[0x2d]=127;
        memcpy(expected,initial,SIZE); memset(&wanted,0,sizeof wanted);
        image=expected; logp=&wanted; model();
        memcpy(ps1ram+REC,initial,SIZE); memset(&actual,0,sizeof actual);
        image=ps1ram+REC; logp=&actual; ft_hook_fade=blend; ft_hook_pool=release;
        handlers[handler]((StgRec *)(ps1ram+REC));
        ft_hook_fade=old_fade; ft_hook_pool=old_pool;
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0);
        FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+REC,saved,SIZE);
}
