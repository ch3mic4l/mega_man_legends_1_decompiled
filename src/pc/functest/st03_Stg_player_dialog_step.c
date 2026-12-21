/* DATA-OK: assembly-derived state and callback sequence. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__Stg_player_dialog_step(StgRec *);
#define REC 0x140000u
#define PLAYER 0xB51B0u
#define RODATA 0x100294u
#define TITLE 0x989FCu
#define MSG 0x98A58u
static int ev[12], n, qcount, firstflag, lastflag, turnval, test_state;
static long long generic(int kind,long long a,long long b,long long c) {
    StgRec *r=(StgRec *)(ps1ram+REC);
    if(kind==FTG_ST03_B2CC) { FT_CHECK(a==(long long)(intptr_t)r && b==0 && c==0); ev[n++]=1; r->f08=40; }
    else if(kind==FTG_53A08) { FT_CHECK(a==0 && b>=13 && b<=17 && c==0); ev[n++]=10+(int)b; }
    else if(kind==FTG_22A8) { FT_CHECK(a==(long long)(intptr_t)r && c==0); ev[n++]=b==8?2:3; }
    else if(kind==FTG_F158) { FT_CHECK(a==0 && b==0 && c==0); ev[n++]=4; }
    else { FT_CHECK(kind==FTG_51B68 && a==(long long)(intptr_t)r && b==1 && (unsigned long long)c==0xffffffffu); ev[n++]=9; }
    return 0;
}
static s32 flag(u32 x) { FT_CHECK(x==0x1a); ev[n++]=5; return qcount++==0 && test_state==14 ? firstflag : lastflag; }
static s32 turn(SVECTOR *a,SVECTOR *b,s16 base,s32 lim) {
    StgRec *r=(StgRec *)(ps1ram+REC); FT_CHECK(memcmp(a,&r->pos,8)==0 && base==-300 && lim==123);
    FT_CHECK(memcmp(b,ps1ram+(r->f08==13?RODATA:PLAYER+0x14),8)==0); ev[n++]=6; r->f56=-200; return turnval;
}
static void move(u8 *p,s32 a,s32 b,s32 c) { FT_CHECK(p==ps1ram+REC && a==0x50 && b==0 && c==0); ev[n++]=7; ((StgRec *)p)->fA6=1; }
static void sound(s16 id,void *p) { FT_CHECK(id==0x111 && p==ps1ram+REC+0x14); ev[n++]=8; }
static void release(u8 *p) { FT_CHECK(p==ps1ram+REC); ev[n++]=11; }
static void w32(u8 *p,u32 v) { memcpy(p,&v,4); }
void functest_st03_Stg_player_dialog_step(void) {
    static const s32 turns[]={0,1,0x10000,(s32)(1u << 31)};
    u8 save[0x400], player[0x188], ro[8], title; u32 msg; unsigned state,busy,t,bound,flags,i;
    memcpy(save,ps1ram+REC,sizeof(save)); memcpy(player,ps1ram+PLAYER,sizeof(player)); memcpy(ro,ps1ram+RODATA,8); title=ps1ram[TITLE]; memcpy(&msg,ps1ram+MSG,4);
    ft_gen_hook=generic; ft_hook_Sce_flag_test=flag; ft_hook_Bearing_step_yaw=turn; ft_hook_Actor_move_by_heading=move; ft_hook_Sound_queue_command_at=sound; ft_hook_Pool_defer_class20_free=release;
    for(state=0;state<16;state++) for(busy=0;busy<2;busy++) for(t=0;t<4;t++) for(bound=0;bound<2;bound++) for(flags=0;flags<4;flags++) {
        u8 expected[0x400]; int want[12],wn=0; StgRec *r=(StgRec *)(ps1ram+REC);
        for(i=0;i<sizeof(expected);i++) { expected[i]=(u8)(i*23+state); } expected[8]=state; expected[9]=4; expected[10]=bound?1:0; expected[0xa6]=0;
        { s16 v=-300; memcpy(expected+0x56,&v,2); v=123; memcpy(expected+0x64,&v,2); }
        memcpy(r,expected,sizeof(expected)); memset(ps1ram+PLAYER,0,0x188); w32(ps1ram+PLAYER+0x184,bound?((1u << 31) + REC):0); memset(ps1ram+RODATA,0x36,8); ps1ram[TITLE]=99; w32(ps1ram+MSG,busy?0x08000000:0);
        test_state=state; turnval=turns[t]; firstflag=flags&1; lastflag=(flags>>1)&1; n=qcount=0;
        if(state==0) {want[wn++]=1; expected[8]=41;}
        else if(state==1 && bound) {expected[8]++; expected[10]=5;}
        else if(state==2) {if(bound) expected[10]--; else { s16 v=((u16)-200+(u16)turnval)&0xfff; want[wn++]=6; memcpy(expected+0x56,&v,2); if((u16)turnval==0) expected[8]++; }}
        else if(state==3 || state==7 || state==11) {want[wn++]=10+13+(state-3)/2; want[wn++]=2; expected[9]=0; expected[8]++;}
        else if(state==5 || state==9) {want[wn++]=10+14+(state-5)/2; expected[8]++;}
        else if((state==4 || state==6 || state==8 || state==10 || state==12) && !busy) {if(state==4 || state==10 || state==12) want[wn++]=4; expected[8]++;}
        else if(state==13) {s16 v=((u16)-200+(u16)turnval)&0xfff; want[wn++]=6; memcpy(expected+0x56,&v,2); if((u16)turnval==0) {want[wn++]=3; expected[9]=0; expected[8]++;}}
        else if(state==14) {want[wn++]=5; if(!firstflag) {want[wn++]=7; want[wn++]=8; expected[0xa6]=1;}}
        want[wn++]=5; if(lastflag) want[wn++]=11; want[wn++]=9;
        st03__Stg_player_dialog_step(r);
        FT_CHECK(n==wn && memcmp(ev,want,wn*sizeof(int))==0); FT_CHECK(memcmp(r,expected,sizeof(expected))==0);
        FT_CHECK(ps1ram[TITLE]==(state==1 && bound?4:99));
        {u32 v; memcpy(&v,ps1ram+PLAYER+0x184,4); FT_CHECK(v==(bound && state!=1?((1u << 31) + REC):0));}
    }
    ft_gen_hook=NULL; ft_hook_Sce_flag_test=NULL; ft_hook_Bearing_step_yaw=NULL; ft_hook_Actor_move_by_heading=NULL; ft_hook_Sound_queue_command_at=NULL; ft_hook_Pool_defer_class20_free=NULL;
    memcpy(ps1ram+REC,save,sizeof(save)); memcpy(ps1ram+PLAYER,player,sizeof(player)); memcpy(ps1ram+RODATA,ro,8); ps1ram[TITLE]=title; memcpy(ps1ram+MSG,&msg,4);
}
