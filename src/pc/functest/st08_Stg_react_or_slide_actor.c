/* DATA-OK: synthetic records and instruction-derived offsets, no game data. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
void st08__Stg_react_or_slide_actor(StgRec *);
#define REC 0x1a0000u
#define CHILD 0x1b0000u
#define PLAYER 0xb51b0u
#define SIZE 0x358u
#define SOUND 1001
#define ALLOC 1002
#define BEARING 1003
typedef struct {int kind;long long a,b,c;u8 rec[SIZE],child[SIZE],scene[12];} Event;
static Event events[8];
static unsigned count,cursor,available;
static s32 angle,sine,cosine;
static u8 model[SIZE],child[SIZE],scene[12];
static void h(u8 *p,unsigned off,u16 v){memcpy(p+off,&v,2);}
static u16 rh(const u8 *p,unsigned off){u16 v;memcpy(&v,p+off,2);return v;}
static void w(u8 *p,unsigned off,u32 v){memcpy(p+off,&v,4);}
static u32 rw(const u8 *p,unsigned off){u32 v;memcpy(&v,p+off,4);return v;}
static void expect(int k,long long a,long long b,long long c){
    Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;e->c=c;
    memcpy(e->rec,model,SIZE);memcpy(e->child,child,SIZE);memcpy(e->scene,scene,12);
}
static void observe(int k,long long a,long long b,long long c){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(e->kind==k&&e->a==a&&e->b==b&&e->c==c);
    FT_CHECK(!memcmp(e->rec,ps1ram+REC,SIZE));FT_CHECK(!memcmp(e->child,ps1ram+CHILD,SIZE));
    FT_CHECK(!memcmp(e->scene,ps1ram+0xc4c50,12));
}
static long long offset(long long p){return (const u8 *)(intptr_t)p-ps1ram;}
static void sound(s16 id,void *pos){observe(SOUND,id,offset((intptr_t)pos),0);}
static u8 *allocate(void){observe(ALLOC,0,0,0);return available?ps1ram+CHILD:NULL;}
static s32 bearing(SVECTOR *a,SVECTOR *b){observe(BEARING,offset((intptr_t)a),offset((intptr_t)b),0);return angle;}
static long long trig(int k,long long a,long long b,long long c){observe(k,a,b,c);return k==FTG_RSIN?sine:cosine;}
static long long calls(int k,long long a,long long b,long long c){
    observe(k,offset(a),k==FTG_ST08_5B9C?offset(b):b,c);return 0;
}
/* Model the asm's byte writes and call boundaries. The position/fixed-point/
 * rotation copies precede the flag branch; each callback observes the complete
 * actor, child and scene image. Trig values stay in the real helper's range. */
void functest_st08_Stg_react_or_slide_actor(void){
    static const s16 xs[]={-32768,-1,0,1,19,20,21,32767};
    static const s32 angles[]={-32768,-1,0,1,4095,65535};
    static const s32 waves[]={-4096,-1,0,1,4096};
    static const s32 counters[]={-2147483647-1,-1,0,32767,2147483646};
    u8 *saved=malloc(PS1_RAM_SIZE);unsigned hit,x,a,v,i;u8 initial[SIZE],initial_child[SIZE],initial_scene[12];
    FtAlloc *oa=ft_hook_Pool_take_class60_actor;FtSound *os=ft_hook_Sound_queue_command_at;
    FtBearing *ob=ft_hook_Bearing_between_svec;FtGenHook *ot=ft_hook_debris,*og=ft_gen_hook;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_Pool_take_class60_actor=allocate;ft_hook_Sound_queue_command_at=sound;ft_hook_Bearing_between_svec=bearing;
    ft_hook_debris=trig;ft_gen_hook=calls;
    for(hit=0;hit<2;hit++)for(available=0;available<2;available++)for(x=0;x<8;x++)for(a=0;a<6;a++)for(v=0;v<5;v++){
        for(i=0;i<SIZE;i++){model[i]=(u8)(i*37+x*13+a);child[i]=(u8)(i*17+0x69);}
        for(i=0;i<12;i++)scene[i]=(u8)(i*29+0x53);
        h(model,0x14,xs[x]);h(model,0x16,xs[(x+3)%8]);h(model,0x18,xs[(x+5)%8]);
        w(model,0x350,hit?0xa0000000u:0x84000000u);model[9]=(u8)(a&1?255:0); /* PS1-layout */
        w(scene,8,(u32)counters[v]);angle=angles[a];sine=waves[v];cosine=waves[4-v];
        memcpy(initial,model,SIZE);memcpy(initial_child,child,SIZE);memcpy(initial_scene,scene,12);
        memcpy(model+0x2c,model+0x14,8);memcpy(model+0x34,model+0x1c,16);memcpy(model+0x5c,model+0x54,8);
        count=cursor=0;
        if(hit){
            expect(SOUND,0x160,REC+0x14,0);w(scene,8,rw(scene,8)+1u);expect(ALLOC,0,0,0);
            if(available){child[0]=1;child[2]=0x21;} /* PS1-layout */
            expect(BEARING,REC+0x14,PLAYER+0x14,0);scene[3]=1; /* PS1-layout */
            expect(FTG_RSIN,angle,0,0);h(model,0x44,((u32)sine*25u)>>11);h(model,0x46,65520);
            expect(FTG_RCOS,angle,0,0);h(model,0x48,((u32)cosine*15u)>>9);model[9]++; /* PS1-layout */
        }else h(model,0x14,xs[x]>0?(u16)(xs[x]-20):0);
        for(i=0;i<3;i++)w(model,0x1c+4*i,(u32)(s32)(s16)rh(model,0x14+2*i)<<16);
        expect(FTG_ST08_5B9C,REC,REC+0x348,0);expect(FTG_2488,REC,0,0);expect(FTG_C8CC,REC,40,512);
        memcpy(ps1ram+REC,initial,SIZE);memcpy(ps1ram+CHILD,initial_child,SIZE);memcpy(ps1ram+0xc4c50,initial_scene,12);
        st08__Stg_react_or_slide_actor((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count);FT_CHECK(!memcmp(ps1ram+REC,model,SIZE));
        FT_CHECK(!memcmp(ps1ram+CHILD,child,SIZE));FT_CHECK(!memcmp(ps1ram+0xc4c50,scene,12));
    }
    ft_hook_Pool_take_class60_actor=oa;ft_hook_Sound_queue_command_at=os;ft_hook_Bearing_between_svec=ob;
    ft_hook_debris=ot;ft_gen_hook=og;memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}
