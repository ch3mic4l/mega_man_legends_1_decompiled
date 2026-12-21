/* DATA-OK: synthetic actor and player position. Model: st14/interactive_and_patrol_actors/Stg_chase_player_timed.s, the same asm as st1d Stg_chase_player_timed (268 B family; a copy of that one's test). Asm checks f03==2 and the
 * masked mode word 0x60000, then unsigned counter <180. Calls turn before
 * movement; the counter increment follows movement and reloads a counter
 * optionally changed by that stub. All stores are checked. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "playerpos.h"
#include "runtime.h"
#include <string.h>
void st14__Stg_chase_player_timed(StgRec *);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned calls, change;
static s16 heading, limit, speed;
static s32 turn_result;
static void put16(unsigned off, u16 v) { memcpy(expected+16+off, &v, 2); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram+BASE, expected, SIZE)==0); }
static s32 turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    FT_CHECK(calls++==0 && (void *)a==ps1ram+BASE+16+0x14 && (void *)b==Player_work_pos);
    FT_CHECK(base==heading && lim==limit); snapshot();
    put16(0x56, ((u16)heading+(u32)turn_result)&0xFFF);
    return turn_result;
}
static void move(u8 *rec, s32 a, s32 b, s32 c) {
    FT_CHECK(calls++==1 && rec==ps1ram+BASE+16 && a==speed && b==0 && c==0); snapshot();
    if(change) { expected[16+0xCB]^=0x80; memcpy(ps1ram+BASE,expected,SIZE); }
}
void functest_st14_Stg_chase_player_timed(void) {
    static const u8 kinds[]={0,1,2,3,255}, counters[]={0,1,178,179,180,181,255};
    static const u32 modes[]={0x60000,0x600FF,((1u << 31) | 0x60000u),0x60001,0x60100,0x70000,0xFF060000};
    static const s16 values[]={-32768,-1,0,1,0xFFF,32767};
    static const s32 turns[]={-8193,-1,0,1,8193};
    u8 saved[SIZE]; unsigned k,m,t,v,r,i; u32 mode;
    memcpy(saved,ps1ram+BASE,SIZE); ft_hook_Bearing_step_yaw=turn; ft_hook_Actor_move_by_heading=move;
    for(k=0;k<5;k++) for(m=0;m<7;m++) for(t=0;t<7;t++)
    for(v=0;v<6;v++) for(r=0;r<5;r++) for(change=0;change<2;change++) {
        int special=kinds[k]==2 && (modes[m]&0xFFFF00)==0x60000;
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+k+m+t+v+r);
        { static const u8 flags[]={0,0xFF,0x40,0x80,0x55,0xAA};
          expected[16+0xCA]=flags[(k+m+t+v+r)%6]; }
        expected[16+3]=kinds[k]; expected[16+0xCB]=counters[t];
        mode=modes[m]; memcpy(expected+16+8,&mode,4);
        heading=values[v]; limit=values[(v+1)%6]; speed=values[(v+2)%6]; turn_result=turns[r];
        put16(0x56,(u16)heading); put16(0x382,(u16)limit); put16(0x44,(u16)speed);
        memcpy(ps1ram+BASE,expected,SIZE); calls=0;
        st14__Stg_chase_player_timed((StgRec *)(ps1ram+BASE+16));
        if(special && counters[t]>=180) {
            expected[16+0xCB]=0; expected[16+9]=1; expected[16+0xA]=0; expected[16+0xCA]&=0x7F;
        } else if(special) expected[16+0xCB]++;
        FT_CHECK(calls==(special && counters[t]>=180 ? 0u:2u)); snapshot();
    }
    ft_hook_Bearing_step_yaw=NULL; ft_hook_Actor_move_by_heading=NULL; memcpy(ps1ram+BASE,saved,SIZE);
}
