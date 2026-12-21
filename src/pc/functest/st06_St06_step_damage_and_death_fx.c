/* DATA-OK: expectations model the instructions of st06 St06_step_damage_and_death_fx. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st06__St06_step_damage_and_death_fx(StgRec *, void *);
typedef struct { u16 flags; u8 pad[6]; s32 hp, prev; u32 hit; } Hit;
static StgFx effect;
static StgRec *active;
static int events[16], count, allow, random_value;
enum { E_ALLOC=1, E_RAND, E_ROT, E_ROUND, E_SOUND_A0, E_SOUND_9B, E_DEAD };
static long long gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_RAND) { events[count++]=E_RAND; return random_value; }
    if (kind == FTG_E3F0) { FT_CHECK(a==0x1b); events[count++]=E_DEAD; return 0; }
    if (kind == FTG_30150) {
        s16 *p=(s16 *)(intptr_t)b; s32 *v=(s32 *)(intptr_t)a;
        events[count++]=E_ROUND; FT_CHECK(v[0]==123 && v[1]==456 && v[2]==789);
        p[0]=10; p[1]=0; p[2]=-20; return 0;
    }
    FT_CHECK(0); return 0;
}
static long long alloc_hook(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_31618); events[count++]=E_ALLOC;
    return allow ? (long long)(intptr_t)&effect : 0;
}
static s32 *rotate(s32 *out, s32 yaw, s32 f, s32 u, s32 side) {
    events[count++]=E_ROT; FT_CHECK(yaw==active->f56 && f==-0x2000 && u==0 && side==0);
    out[0]=123; out[1]=456; out[2]=789; return out;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(pos==&active->pos); FT_CHECK(id==0xa0 || id==0x9b);
    events[count++]=id==0xa0 ? E_SOUND_A0 : E_SOUND_9B;
}
static void model(StgRec *r, Hit *h, StgFx *fx, int *ev, int *n) {
    u32 damage=h->hit & ((1u << 24) - 1u); s32 x, z;
    if (damage && (h->hit & 0x38000000u)) {
        if (h->flags & 1) {
            h->prev=h->hp; h->hp=(s32)((u32)h->hp-damage);
            if ((s32)h->hp <= 0) { h->flags &= 0xfffe; r->f0C=0; r->state=1; ev[(*n)++]=E_DEAD; }
            ev[(*n)++]=E_SOUND_A0; r->fB4=(1u << 24) - 1u;
        } else ev[(*n)++]=E_SOUND_9B;
    }
    if (r->state==1) {
        if (r->f0C % 5 == 0) {
            ev[(*n)++]=E_ALLOC;
            if (allow) {
                ev[(*n)++]=E_RAND; fx->flag=5; fx->kind=0x80; fx->f3=0x41; fx->f0D=1;
                ev[(*n)++]=E_ROT; ev[(*n)++]=E_ROUND;
                x=10 + ((random_value & 1) ? -((random_value >> 2)&15) : ((random_value >> 2)&15));
                z=-20 + ((random_value >> 6)&15);
                fx->pos.x=r->pos.x+x; fx->pos.z=r->pos.z+z; fx->pos.y=r->pos.y+((random_value >> 8)&15);
            }
        }
        r->f0C=(s8)((u8)r->f0C+1); if (r->f0C==21) r->state++;
    } else if (r->state==2) {
        ev[(*n)++]=E_ALLOC;
        if (allow) {
            fx->flag=1; fx->kind=11; fx->f3=3; fx->f0E=40; fx->f0C=0; fx->f0D=0; fx->f0F=12;
            ev[(*n)++]=E_ROT; ev[(*n)++]=E_ROUND;
            fx->f1C=r->pos.x+10; fx->f1E=r->pos.y; fx->f20=r->pos.z-20;
            ev[(*n)++]=E_RAND; fx->f09=random_value & 15;
        }
    }
}
void functest_st06_St06_step_damage_and_death_fx(void) {
    static const int timer[]={0,1,4,5,20,127,-1,-5};
    StgRec *r=(StgRec *)(ps1ram+0x1e0000), saved, expected;
    Hit hit, want; StgFx wantfx; int expected_events[16], n, state, t, hitcase, permit, bit;
    FtGenHook *oldgen=ft_gen_hook, *oldalloc=ft_hook_debris;
    FtTurnVec *oldrot=ft_hook_Offset_rotate_y; FtSound *oldsound=ft_hook_Sound_queue_command_at;
    int oldevent=ft_st06_event_wrap;
    memcpy(&saved,r,sizeof saved); ft_gen_hook=gen; ft_hook_debris=alloc_hook; ft_hook_Offset_rotate_y=rotate; ft_hook_Sound_queue_command_at=sound; active=r;
    ft_st06_event_wrap=1;
    for(state=0;state<4;state++) for(t=0;t<8;t++) for(hitcase=0;hitcase<5;hitcase++) for(permit=0;permit<2;permit++) for(bit=0;bit<2;bit++) {
        memset(r,0,sizeof *r); memset(&hit,0,sizeof hit); memset(&effect,0x5a,sizeof effect);
        r->state=state; r->f0C=timer[t]; r->f56=-123; r->pos.x=200; r->pos.y=-300; r->pos.z=400;
        hit.flags=hitcase>=2; hit.hp=hitcase==3 ? 3 : (hitcase==4 ? INT32_MIN : 30); hit.prev=0x31415926;
        hit.hit=hitcase ? 0x08000005 : 0; if(hitcase==1) hit.flags=0;
        allow=permit; random_value=0x1d4|bit; count=0; n=0;
        expected=*r; want=hit; wantfx=effect; model(&expected,&want,&wantfx,expected_events,&n);
        st06__St06_step_damage_and_death_fx(r,&hit);
        FT_CHECK(memcmp(r,&expected,sizeof expected)==0); FT_CHECK(memcmp(&hit,&want,sizeof want)==0);
        FT_CHECK(memcmp(&effect,&wantfx,sizeof effect)==0); FT_CHECK(count==n);
        if(count==n) FT_CHECK(memcmp(events,expected_events,n*sizeof(int))==0);
    }
    ft_gen_hook=oldgen; ft_hook_debris=oldalloc; ft_hook_Offset_rotate_y=oldrot; ft_hook_Sound_queue_command_at=oldsound; memcpy(r,&saved,sizeof saved);
    ft_st06_event_wrap=oldevent;
}
