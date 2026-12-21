/* Asm model tracks call-time images as well as final bytes. Cases sweep all
 * mode bytes, allocator NULL combinations and overlapping child records.
 * Hooks alter flags, state and position to check the original reloads and
 * branch decisions. The start-state and distance helpers run for real. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "wraps.h"
#include "psyq/libgte.h"
#include "../gte/gte_state.h"
#include <stdint.h>
#include <string.h>
void Effect_scale_start(u8*);
#define BASE 0x120000u
#define SIZE 0x400u
#define REC 0x80u
#define TAB 0x8A6C0u
#define CAM 0xA3950u
#define PL 0xB51B0u
#define TABLE 8
#define SLOTH 6
enum { HEIGHT=1, BANK, POOL, SOUND, SPRAY, INIT };
typedef struct World {u8 rec[SIZE],tab[32],cam[32],pl[32];} World;
typedef struct Event {int kind;u32 arg;World before,after;PcGte gte;} Event;
static World initial,model;
static Event events[8];static unsigned count,at,allocation;
static int mutation;static u32 slots[2];static s32 ground;
static void ww(u8*p,u32 x){memcpy(p,&x,4);}
static void wh(u8*p,s16 x){memcpy(p,&x,2);}
static u32 rw(const u8*p){u32 x;memcpy(&x,p,4);return x;}
static s16 rh(const u8*p){s16 x;memcpy(&x,p,2);return x;}
static int equal(const World*w) {
    return memcmp(ps1ram+BASE,w->rec,SIZE)==0 && memcmp(ps1ram+TAB,w->tab,32)==0 &&
           memcmp(ps1ram+CAM,w->cam,32)==0 && memcmp(ps1ram+PL,w->pl,32)==0;
}
static void load(const World*w) {
    memcpy(ps1ram+BASE,w->rec,SIZE);memcpy(ps1ram+TAB,w->tab,32);
    memcpy(ps1ram+CAM,w->cam,32);memcpy(ps1ram+PL,w->pl,32);
}
static void effect(World*w,int kind) {
    u8*r=w->rec+REC;
    /* PS1-layout: 48-byte effect; state +0..C, matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46. */
    if(mutation && kind==HEIGHT){r[3]^=0xA0;wh(r+0x3A,rh(r+0x3A)+1);}
    if(mutation && kind==BANK){r[3]^=0xA0;r[8]=255;r[0xC]=mutation==1?0:0x80;wh(r+0x38,101);}
    if(mutation && kind==POOL){wh(r+0x3C,rh(r+0x3C)+1);r[0xC]=mutation==1?0:0x80;}
}
static void event(int kind,u32 arg) {
    Event*e=&events[count++];e->kind=kind;e->arg=arg;e->before=model;e->gte=pc_gte;
    effect(&model,kind);e->after=model;
}
static Event*observe(int kind) {
    Event*e;
    FT_CHECK(at<count);
    if(at>=count)return 0;
    e=&events[at++];FT_CHECK(e->kind==kind);FT_CHECK(equal(&e->before));
    FT_CHECK(memcmp(&pc_gte,&e->gte,sizeof(pc_gte))==0);
    load(&e->after);return e;
}
static s32 height(s16*p){FT_CHECK((u8*)p==ps1ram+BASE+REC+0x38);observe(HEIGHT);return ground;}
static long long bank(int kind,long long a,long long b,long long c) {
    Event*e;u32 mode;(void)c;
    FT_CHECK(kind==FTG_F9C4);FT_CHECK((u8*)(intptr_t)a==ps1ram+BASE+REC);
    memcpy(&mode,(void*)(intptr_t)b,4);e=observe(BANK);if(e)FT_CHECK(mode==e->arg);return 0;
}
static long long pool(int kind,long long a,long long b,long long c) {
    u32 offset;(void)a;(void)b;(void)c;FT_CHECK(kind==FTG_31618);
    offset=slots[allocation++];observe(POOL);return offset?(long long)(intptr_t)(ps1ram+BASE+offset):0;
}
static void sound(s16 id,void*p){FT_CHECK(id==0xA1);FT_CHECK(p==ps1ram+BASE+REC+0x38);observe(SOUND);}
static void init(u8 *p){FT_CHECK(p==ps1ram+BASE+REC);observe(INIT);}
static void spray(void*p,u32 n,u32 odds,u32 row){FT_CHECK(p==ps1ram+BASE+REC+0x38);FT_CHECK(n==3&&odds==0x40404040&&row==1);observe(SPRAY);}
static void oracle(void) {
    static const s16 speeds[16]={55,55,70,55,140,174,280,55,55,55,55,55,55,55,55,55};
    /* PS1-layout: 48-byte effect; state +0..C, matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46. */
    u8*r=model.rec+REC;unsigned i;u32 kind=r[3],nibble=kind&15,entry;
    int spawn=(kind&0xA0)==0x20;
    if(kind==255) {
        /* PS1-layout: 48-byte effect; state +0..C, matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46. */
        r[0]=3;r[8]=3;ww(r+0x18,0x2C808080);ww(r+0x1C,rw(r+0x38));wh(r+0x20,rh(r+0x3C));
        event(INIT,0);
        event(SPRAY,0);return;
    }
    /* PS1-layout: 48-byte effect; state +0..C, matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46. */
    r[0xC]=kind==254?0:1;if(kind==254){r[3]=0xC2;nibble=2;spawn=0;}
    r[0]|=2;wh(r+0x44,speeds[nibble]);wh(r+0x46,nibble==6?0:nibble==5?-6:-5);
    ww(r+0x40,0x02808080);r[0xA]=0;wh(r+0x3E,0);
    for(i=0;i<8;i++)ww(r+0x18+4*i,0);
    if(r[3]&0x80)entry=0;
    else if(spawn)entry=2;
    else if(nibble>=4&&nibble<=6)entry=nibble;
    else {event(HEIGHT,0);entry=(s32)((u32)ground-(u32)rh(r+0x3A))>=30;}
    event(BANK,entry);
    if(spawn) {
        model.cam[15]=30;
        for(i=0;i<2;i++) {
            u32 address=slots[i];event(POOL,0);
            if(address) {
                u8 copy[8],*child=model.rec+address;
                /* PS1-layout: 48-byte effect; state +0..C, matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46. */
                child[0]=5;child[2]=0x80;child[3]=(u8)(5+i);
                memcpy(copy,r+0x38,8);memcpy(child+0x38,copy,8);
            }
        }
    }
    /* PS1-layout: 48-byte effect; state +0..C, matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46. */
    r[0xB]=0;r[8]=(u8)(r[8]+1);
    {int64_t x=(int)rh(r+0x38)-rh(model.pl+0x14),y=(int)rh(r+0x3A)-rh(model.pl+0x16),z=(int)rh(r+0x3C)-rh(model.pl+0x18);
     SquareRoot0((s32)(u32)(x*x+y*y+z*z));}
    if(r[0xC])event(SOUND,0);
}
void functest_Effect_scale_start(void) {
    unsigned mode,alloc,variant,j;PcGte before,after;
    ft_gen_hook=bank;ft_hook_debris=pool;ft_hook_terrain_probe=height;
    ft_hook_Sound_queue_command_at=sound;ft_hook_StgFx_spray=spray;ft_hook_Effect_scale_spray_init=init;
    for(mode=0;mode<256;mode++)for(alloc=0;alloc<4;alloc++)for(variant=0;variant<9;variant++) {
        u8*r;for(j=0;j<sizeof(initial);j++)((u8*)&initial)[j]=(u8)(j*37+mode+variant);
        /* PS1-layout: 48-byte effect; state +0..C, matrix +18..37, position +38..3D, scale +3E, color +40, velocity +44/+46. */
        r=initial.rec+REC;r[3]=(u8)mode;r[8]=(u8)(variant?255:0);r[0x22]=0xA5;r[0x23]=0x5A;
        wh(r+0x38,13);wh(r+0x3A,-27);wh(r+0x3C,45);
        wh(initial.pl+0x14,3);wh(initial.pl+0x16,-7);wh(initial.pl+0x18,5);
        slots[0]=(alloc&1)?(variant>=6?REC+4:0x200):0;
        slots[1]=(alloc&2)?(variant>=6?REC-4:0x280):0;
        mutation=variant%3;ground=-27+(s32)(variant/3)+28;
        count=at=allocation=0;model=initial;before=pc_gte;
        oracle();after=pc_gte;pc_gte=before;load(&initial);
        Effect_scale_start(ps1ram+BASE+REC);
        FT_CHECK(at==count);FT_CHECK(equal(&model));
        FT_CHECK(memcmp(&pc_gte,&after,sizeof(after))==0);
    }
    ft_gen_hook=0;ft_hook_debris=0;ft_hook_terrain_probe=0;ft_hook_Sound_queue_command_at=0;ft_hook_StgFx_spray=0;ft_hook_Effect_scale_spray_init=0;
}
