/* DATA-OK: synthetic actor, effect and collision records. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st05__St05_step_ground_wave(StgRec *);
s32 SquareRoot0(s32);
#define REC 0x1a0000u
#define FX 0x1b0000u
static u8 wanted[sizeof(StgRec)],effect[0x80],at_trig[sizeof(StgRec)];
static unsigned allocated,state,sign_case,probe_calls,height_calls,trig_calls;
static s32 hit,height;
static void put16(u8 *p,unsigned n,u16 v){memcpy(p+n,&v,2);}
static u16 get16(const u8 *p,unsigned n){u16 v;memcpy(&v,p+n,2);return v;}
static void put32(u8 *p,unsigned n,u32 v){memcpy(p+n,&v,4);}
static unsigned address(const void *p){return (unsigned)((const u8 *)p-ps1ram);}
static long long debris(int kind,long long a,long long b,long long c){
    FT_CHECK(b==0&&c==0);
    if(kind==FTG_31618){FT_CHECK(a==0);return allocated?(intptr_t)(ps1ram+FX):0;}
    FT_CHECK(kind==(trig_calls==0?FTG_RCOS:FTG_RSIN));trig_calls++;
    FT_CHECK(a==(s16)0x8123+0x800);FT_CHECK(memcmp(ps1ram+REC,at_trig,sizeof at_trig)==0);
    return kind==FTG_RCOS?0:sign_case?-4096:4096;
}
static s32 probe(SVECTOR *a,SVECTOR *b,u8 *v,u32 flags){
    unsigned p=allocated?FX+0x38:0x24;probe_calls++;
    FT_CHECK(address(a)==p&&address(b)==p&&v==NULL&&flags==65535);
    FT_CHECK(memcmp(ps1ram+REC,wanted,sizeof wanted)==0);
    /* The vector's fourth halfword is undefined stack residue in the asm. */
    if (allocated) {
        FT_CHECK(memcmp(ps1ram + FX, effect, 0x3e) == 0);
        FT_CHECK(memcmp(ps1ram + FX + 0x40, effect + 0x40, 0x40) == 0);
    } else {
        FT_CHECK(memcmp(ps1ram + FX, effect, sizeof effect) == 0);
    }
    return hit;
}
static s32 floor_height(u8 *p,s32 *v,s32 zero,u32 byte){
    unsigned expected_position = allocated ? FX + 0x38 : 0x24;
    u32 expected_pool_id = allocated ? 0x69 : 0x37;
    height_calls++;
    FT_CHECK(address(p) == expected_position && v == NULL && zero == 0 && byte == expected_pool_id);
    return height;
}
/* The real distance and hit classification helpers run. Axis-aligned vectors
 * use the same real square-root helper; hit masks avoid unrelated damage.
 * The only ignored bytes are the two original stack-residue bytes in fx+3E. */
void functest_st05_St05_step_ground_wave(void){
    u8 *saved=malloc(PS1_RAM_SIZE);unsigned threshold,hit_case,h;u32 limit,distance,displacement;
    static const s32 hits[]={0,1,-1,0x8001};static const s32 heights[]={-129,-128,-127};
    FtGenHook *old_debris=ft_hook_debris;FtMoveProbe *old_probe=ft_hook_Map_probe_move_blocked;FtHeight *old_height=ft_hook_Map_probe_floor;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_debris=debris;ft_hook_Map_probe_move_blocked=probe;ft_hook_Map_probe_floor=floor_height;
    put16(ps1ram,0x15c000+12+6,0);
    ps1ram[1] = 0x37; /* On allocation failure the height call reads low RAM's slot byte. */
    for(state=0;state<256;state++)for(allocated=0;allocated<2;allocated++)for(sign_case=0;sign_case<2;sign_case++)
    for(threshold=0;threshold<5;threshold++)for(hit_case=0;hit_case<4;hit_case++)for(h=0;h<3;h++){
        memset(wanted,0xa5,sizeof wanted);memset(effect,0x69,sizeof effect);
        wanted[10]=state;put16(wanted,0x14,100);put16(wanted,0x16,0xffff);put16(wanted,0x18,200); /* PS1-layout */
        put16(wanted,0x56,0x8123);put16(wanted,0x440,0xffff);
        displacement = allocated ? 64 * (state + 4) : 0x123;
        distance = SquareRoot0(displacement * displacement);
        limit=threshold==0?0:threshold==1?512:threshold==2?distance-512:threshold==3?distance-513:0xfffffe00u;
        put32(wanted,0x520,limit);memcpy(at_trig,wanted,sizeof wanted);memcpy(ps1ram+REC,wanted,sizeof wanted);memcpy(ps1ram+FX,effect,sizeof effect);
        put16(ps1ram, 0x24, 100 + (sign_case ? -(s32)displacement : (s32)displacement));
        put16(ps1ram, 0x26, 0xffff);
        put16(ps1ram, 0x28, 200);
        if(allocated){effect[0]=7;effect[2]=0x80;effect[3]=0xfe;put16(effect,0x38,100+(sign_case?-(s32)displacement:(s32)displacement));put16(effect,0x3a,0xffff);put16(effect,0x3c,200);} /* PS1-layout */
        if(distance>limit+512u&&state>=61)put16(wanted,0x440,0xffbf);
        hit=hits[hit_case];height=heights[h];probe_calls=height_calls=trig_calls=0;
        st05__St05_step_ground_wave((StgRec *)(ps1ram+REC));
        if(hit_case>=2||(hit_case==1&&height < -128))put16(wanted,0x440,get16(wanted,0x440)&0xffbf);
        FT_CHECK(probe_calls==1&&height_calls==(hit_case==1)&&trig_calls==(allocated?2:0));
        FT_CHECK(memcmp(ps1ram+REC,wanted,sizeof wanted)==0);
        if (allocated) {
            FT_CHECK(memcmp(ps1ram + FX, effect, 0x3e) == 0);
            FT_CHECK(memcmp(ps1ram + FX + 0x40, effect + 0x40, 0x40) == 0);
        } else {
            FT_CHECK(memcmp(ps1ram + FX, effect, sizeof effect) == 0);
        }
    }
    ft_hook_debris=old_debris;ft_hook_Map_probe_move_blocked=old_probe;ft_hook_Map_probe_floor=old_height;memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}
