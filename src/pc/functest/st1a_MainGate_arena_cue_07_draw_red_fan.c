/* DATA-OK: synthetic RAM and a model derived from the handler's instructions.
 * Call snapshots check the release/init/store order and the original frame value,
 * including signed frame extremes and callee changes to the stored object address. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__MainGate_arena_cue_07_draw_red_fan(StgRec *);
extern u8 D_800BBA90[];
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__MainGate_arena_cue_07_draw_red_fan), StgFn), "handler signature");
#define REC 0x1e0000u
#define SIZE 0x2000u
static u8 initial[SIZE], expected[SIZE], alternative[SIZE];
typedef struct { int kind; u32 a,b,c; u8 global; u8 state[SIZE]; } Event;
typedef struct { unsigned n; Event e[3]; } Log;
static Log wanted,actual;
static Log *logp;
static u8 *image;
static u8 global;
static unsigned mode;
/* PS1-layout: little-endian field access within the synthetic record image. */
static u32 get(const u8 *p) { return (u32)p[0] | (u32)p[1]<<8 | (u32)p[2]<<16 | (u32)p[3]<<24; }
static void put(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(i*8)); }
static void event(int kind,u32 a,u32 b,u32 c) {
    Event *e=&logp->e[logp->n++]; e->kind=kind; e->a=a; e->b=b; e->c=c; e->global=global; memcpy(e->state,image,SIZE);
    if(kind==FTP_1988 && (mode&1)) {
        /* PS1-layout: release can replace +28, +a0 and frame +10. */
        put(image+0x28,PS1_A(ps1ram+REC+0x800)); put(image+0xa0,PS1_A(ps1ram+REC+0x900)); put(image+0x10,0x12345678u);
        global=73;
    } else if(kind==FTG_ST1A_282C && (mode&2)) {
        /* PS1-layout: init changes the eventual object's address +28 and frame +10. */
        put(image+0x28,PS1_A(ps1ram+REC+0x1000)); put(image+0x10,0xffffffffu); global=-91;
    }
}
static void release(int kind,long long a) {
    FT_CHECK(kind==FTP_1988); global=D_800BBA90[0]; event(kind,(u32)((u8 *)(intptr_t)a-ps1ram),0,0); D_800BBA90[0]=global;
}
static long long hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_ST1A_282C || kind==FTG_ST1A_25F4); global=D_800BBA90[0];
    event(kind,kind==FTG_ST1A_282C?(u32)((u8 *)(intptr_t)a-ps1ram):(u32)a,(u32)b,(u32)c); D_800BBA90[0]=global; return 0;
}
static void model(s32 frame,unsigned mutant) {
    s16 red;
    if(!frame) {
        /* PS1-layout: release sees +a0; init precedes the reloaded +28 object's halfword +56. */
        event(FTP_1988,get(image+0xa0)&0x1fffffu,0,0); event(FTG_ST1A_282C,REC,1,0);
        { u32 off=(get(image+0x28)&0x1fffffu)-REC+0x56; image[off]=128; image[off+1]=0; }
        global=0; red=0;
    } else if(frame<32) red=(s16)((u32)frame*8);
    else if(frame<64) red=mutant?254:255;
    else if(frame<96) red=(s16)(255-8*(frame-64));
    else red=0;
    event(FTG_ST1A_25F4,170,108,(30u<<16)|(u16)red);
}
void functest_st1a_MainGate_arena_cue_07_draw_red_fan(void) {
    static const s32 extremes[]={(-2147483647-1),2147483647,-1073741825,-65537,-32769,-32768,-8193,-1,0,0,31,32,63,64,95,96};
    u8 saved[SIZE]; u8 saved_global=D_800BBA90[0]; unsigned f,i,killed=0;
    FtPoolHook *old_pool=ft_hook_pool; FtGenHook *old_gen=ft_gen_hook;
    memcpy(saved,ps1ram+REC,SIZE);
    for(f=0;f<6400;f++) {
        s32 frame=(f%800)<784?(s32)(f%800)-256:extremes[f%800-784];
        mode=f/1600;
        for(i=0;i<SIZE;i++) initial[i]=(u8)(f*71u+i*37u);
        /* PS1-layout: frame +10, target +28 and released object +a0; target may alias the actor. */
        put(initial+0x10,(u32)frame); put(initial+0x28,PS1_A(ps1ram+REC+((f&1)?0:0x1800))); put(initial+0xa0,PS1_A(ps1ram+REC+0x400));
        memset(&wanted,0,sizeof wanted); memcpy(expected,initial,SIZE); image=expected; logp=&wanted; global=(s8)f; model(frame,0);
        { u8 expected_global=global;
          memset(&actual,0,sizeof actual); memcpy(ps1ram+REC,initial,SIZE); image=ps1ram+REC; logp=&actual; D_800BBA90[0]=(s8)f;
          ft_hook_pool=release; ft_gen_hook=hook; st1a__MainGate_arena_cue_07_draw_red_fan((StgRec *)(ps1ram+REC)); ft_hook_pool=old_pool; ft_gen_hook=old_gen;
          FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0); FT_CHECK(expected_global==D_800BBA90[0]); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
        }
        memset(&actual,0,sizeof actual); image=alternative; memcpy(image,initial,SIZE); logp=&actual; global=(s8)f; model(frame,1);
        if(memcmp(&wanted,&actual,sizeof wanted)) killed++;
    }
    FT_CHECK(killed==272);
    memcpy(ps1ram+REC,saved,SIZE); D_800BBA90[0]=saved_global;
}
