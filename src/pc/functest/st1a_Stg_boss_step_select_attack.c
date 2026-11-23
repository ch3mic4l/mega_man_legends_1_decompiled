/* DATA-OK: synthetic actor/history bytes and an instruction-derived choice model. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <string.h>
void st1a__Stg_boss_step_select_attack(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__Stg_boss_step_select_attack),StgFn),"handler type");
#define BASE 0x1c0000u
#define SIZE 0x800u
#define REC 0x100u
typedef struct { u32 result; u8 image[SIZE]; } Event;
typedef struct { unsigned count; Event event[16]; } Log;
static Log wanted,actual,*logp;
static u8 initial[SIZE],expect[SIZE],*image;
static unsigned seed;
static unsigned half(const u8 *p) { return p[0]|(unsigned)p[1]<<8; } /* PS1-layout */
static void put16(u8 *p,unsigned v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout */
static s32 signed16(unsigned v) { return v<32768?(s32)v:(s32)v-65536; }
static u32 random_result(unsigned call) {
    unsigned nibble=seed&15;
    if(seed&32) nibble=(nibble+call*7)&15;
    return (seed*0x9e3779b9u&0xfffffff0u)|nibble;
}
static u32 random_call(void) {
    unsigned call=logp->count; Event *event=&logp->event[call]; u32 value=random_result(call);
    FT_CHECK(call<16); logp->count++; event->result=value; memcpy(event->image,image,SIZE);
    if(seed&64) {
        put16(image+REC+0x6e,seed+call*31u); put16(image+REC+0xb0,seed*3u+call*47u);
        put16(image+REC+0x4de,0xffff);
        if(seed&128) { image[REC+0x4e1]=(u8)(call+2); image[REC+0x4e2]=(u8)(call+2); }
        image[REC+8]=0x99;
    }
    return value;
}
static long long hook(int kind,long long a,long long b,long long c) {
    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_RAND); return (s32)random_call();
}
static unsigned selected(unsigned mode,unsigned value) {
    if(mode==0) return value<8?2:3;
    if(mode==1) {
        if(value<=1) return 2;
        if(value==2) return 3;
        if(value<=8) return 4;
        return 5;
    }
    if(value<=2) return 2;
    if(value<=7) return 4;
    if(value<=9) return 5;
    return 6;
}
static void model(void) {
    /* PS1-layout: mode +0x4DE and history +0x4E0..0x4E3. */
    u8 *p=image+REC; unsigned old0=p[0x4e0],old1=p[0x4e1],old2=p[0x4e2];
    unsigned mode=half(p+0x4de),tries,value,choice; s32 hp,life;
    /* PS1-layout: header +9/+10/+11, signed life +0x6E and half-life +0xB0,
     * decision mode +0x4DE and four history bytes +0x4E0..0x4E3 are modeled below. */
    p[0x4e1]=(u8)old0; p[0x4e2]=(u8)old1; p[0x4e3]=(u8)old2;
    if(mode>2) return;
    for(tries=0;tries<16;tries++) {
        /* PS1-layout: history +0x4E0..0x4E2 and selected state +9/+10/+11. */
        value=random_call()&15; choice=selected(mode,value);
        p[0x4e0]=(u8)choice; p[9]=(u8)choice; p[10]=0; p[11]=0;
        if(mode==0 || value<=2) {
            /* PS1-layout: life +0x6E, half-life +0xB0 and next mode +0x4DE. */
            hp=signed16(half(p+0xb0)); life=signed16(half(p+0x6e));
            put16(p+0x4de,(unsigned)(life<hp/2?2:1));
        } else {
            /* PS1-layout: clear next mode +0x4DE. */
            put16(p+0x4de,0);
        }
        /* PS1-layout: stop on a changed history pair +0x4E0..0x4E2. */
        if(mode==0 || p[0x4e1]!=p[0x4e0] || p[0x4e2]!=p[0x4e1]) break;
    }
}
void functest_st1a_Stg_boss_step_select_attack(void) {
    static const unsigned edges[]={0,1,2,3,32767,32768,65533,65535};
    u8 saved[SIZE]; unsigned i,mode,choice; FtGenHook *old=ft_gen_hook;
    memcpy(saved,ps1ram+BASE,SIZE);
    for(seed=0;seed<131072;seed++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*31u+i*47u);
        mode=seed<65536?seed:(seed>>4)%3;
        put16(initial+REC+0x4de,mode);
        put16(initial+REC+0x6e,edges[(seed>>8)&7]); put16(initial+REC+0xb0,edges[(seed>>11)&7]);
        choice=selected(mode<=2?mode:0,seed&15);
        initial[REC+0x4e0]=(seed&16)?(u8)choice:(u8)seed;
        initial[REC+0x4e1]=(seed&16)?(u8)choice:(u8)(seed>>8);
        initial[REC+0x4e2]=(u8)(seed>>5); initial[REC+0x4e3]=0x77;
        memcpy(expect,initial,SIZE); memset(&wanted,0,sizeof wanted); image=expect; logp=&wanted; model();
        memcpy(ps1ram+BASE,initial,SIZE); memset(&actual,0,sizeof actual); image=ps1ram+BASE; logp=&actual; ft_gen_hook=hook;
        st1a__Stg_boss_step_select_attack((StgRec *)(image+REC)); ft_gen_hook=old;
        FT_CHECK(memcmp(expect,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE);
}
