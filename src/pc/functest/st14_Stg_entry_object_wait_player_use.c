/* DATA-OK: synthetic actor and player. Asm-derived call plans include the
 * stage-byte and stage-halfword distinction, signed yaw interval, binding,
 * message sign/low byte, every flag/probe branch and the saved-player stores.
 * The second player probe changes position/heading before they are copied. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "ovl/st0e_decls.h"
#include "plwork.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_entry_object_wait_player_use(StgRec *);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec)+32)
#define QUERY -1
#define SOUND -2
static u8 expected[SIZE], player[sizeof(PL_WORK)];
static struct { int kind; long long a,b,c; s32 result; u8 rec[SIZE],pl[sizeof(PL_WORK)]; } events[8];
static unsigned planned,seen,planned_probes,seen_probes;
static u16 rd16(const u8 *p,unsigned o) { u16 v; memcpy(&v,p+o,2); return v; }
static s32 signed16(u16 v) { return v>=0x8000?(s32)v-65536:v; }
static u32 rd32(const u8 *p,unsigned o) { u32 v; memcpy(&v,p+o,4); return v; }
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static void move_player(u8 *image) {
    unsigned axis;
    for(axis=0;axis<3;axis++) p16(image,0x14+axis*2,rd16(image,0x14+axis*2)^0x8000u);
    p16(image,0x56,rd16(image,0x56)^0x8000u);
}
static void event(int kind,long long a,long long b,long long c,s32 result) {
    unsigned n=planned++; FT_CHECK(n<8); if(n>=8) return;
    events[n].kind=kind; events[n].a=a; events[n].b=b; events[n].c=c; events[n].result=result;
    memcpy(events[n].rec,expected,SIZE); memcpy(events[n].pl,player,sizeof(player));
    if(kind==FTG_42238 && ++planned_probes==2) move_player(player);
}
static s32 observe(int kind,long long a,long long b,long long c) {
    unsigned n=seen++; FT_CHECK(n<planned); if(n>=planned) return 0;
    FT_CHECK(kind==events[n].kind && a==events[n].a && b==events[n].b && c==events[n].c);
    FT_CHECK(memcmp(ps1ram+BASE,events[n].rec,SIZE)==0 && memcmp(Player_work,events[n].pl,sizeof(player))==0);
    if(kind==FTG_42238 && ++seen_probes==2) move_player(Player_work);
    return events[n].result;
}
static long long generic(int k,long long a,long long b,long long c) { return observe(k,a,b,c); }
static s32 query(u32 f) { return observe(QUERY,f,0,0); }
static void sound(s16 id,void *pos) { observe(SOUND,id,(long long)(uintptr_t)pos,0); }
static void sound_event(u32 id) { event(SOUND,id,(long long)(uintptr_t)(ps1ram+BASE+16+0x38),0,0); }
static int flag(u32 n,int result) { event(QUERY,n,0,0,result); return result; }
static void model(u16 stage,u32 message,unsigned flags,s32 probe) {
    unsigned state=expected[16+0xA]; int first=(flags>>1)&1,later=(flags>>2)&1;
    s32 msg=message<(1u<<31)?(s32)message:-1;
    if((stage&255)==0x13 && flag(0x64B,flags&1)) return;
    if(state!=1 && flag(0x49,first)) msg=0;
    if(state==0) {
        s32 heading=signed16(rd16(expected+16,0x32)), yaw=signed16(rd16(player,0x56));
        if(((heading+0x620)&0xFFF)>=yaw || yaw>=((heading+0x9E0)&0xFFF) || rd32(player,0x184)!=PS1_KSEG0_BASE+BASE+16) return;
        expected[16+0xA]=1; p32(player,0x184,0); player[0xBD]|=0x40;
        if((stage&255)==0xE || (stage&255)==0x14) event(FTG_53A08,0,0x13,0,0);
        else if(expected[16+5]==0) event(FTG_53A08,0,0x17,0,0);
        else if(!flag(0x49,later)) event(FTG_53A08,0,6,0,0);
        return;
    }
    if(msg<0) return;
    if((msg&255)==0) {
        event(FTG_42238,(long long)(uintptr_t)Player_work,0,0,probe);
        if(!probe) return;
        if((stage&255)==0xE || (stage&255)==0x14 || stage==0x13) {
            expected[16+9]=1; expected[16+0xD]=0x9F; expected[16+0xE]=(u8)(0u-expected[16+0xE]); sound_event(0x178); return;
        }
        if(flag(0x49,later)) {
            if((expected[16+5]&15)==2) {
                event(FTG_42238,(long long)(uintptr_t)Player_work,0,0,0);
                player[8]=3; player[9]=1; player[0xBD]|=0x10;
                p16(player,0x438,rd16(player,0x14)); p16(player,0x43A,rd16(player,0x16)); p16(player,0x43C,rd16(player,0x18));
                p16(player,0x440,0); p16(player,0x444,0); player[0x448]=0;
                p16(player,0x442,rd16(player,0x56));
                p32(player,0x428,(u32)rd16(player,0x438)<<16); p32(player,0x42C,(u32)rd16(player,0x43A)<<16); p32(player,0x430,(u32)rd16(player,0x43C)<<16);
                if(expected[16+5]&0xF0) {
                    if(flag(0x6B,(flags>>3)&1)) {
                        expected[16+0xE]=4; expected[16+9]=2; p16(player,0x442,0x7FF); sound_event(0x176); return;
                    }
                    expected[16+0xE]=12; event(FTG_DA8C,0x6B,0,0,0); event(FTG_53A08,0,0x13,0,0);
                    expected[16+9]=5; p16(player,0x442,0x7FF); return;
                }
                expected[16+0xE]=12; expected[16+9]=2; sound_event(0x176); return;
            }
            expected[16+0xE]=0xF4; expected[16+9]=1; sound_event(0x178); return;
        }
    }
    player[0xBD]&=0xBF; expected[16+0xA]=0;
}
static void run(u16 stage,u8 state,u32 message,unsigned flags,s32 probe,u8 type,u16 heading,u16 yaw,unsigned binding,u8 direction,unsigned seed) {
    unsigned i; u32 address=binding==1?PS1_KSEG0_BASE+BASE+16:binding==2?PS1_KSEG0_BASE+BASE+32:0;
    for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+seed);
    for(i=0;i<sizeof(player);i++) player[i]=(u8)(i*53+seed);
    { static const u8 flags[]={0,0xFF,0x40,0x80,0x55,0xAA}; player[0xBD]=flags[seed%6]; }
    expected[16+0xA]=state; expected[16+5]=type; expected[16+0xE]=direction;
    p16(expected+16,0x32,heading);
    { static const u16 saved_headings[]={0,1,0x7FF,0x800,0xFFF,0x7FFF,0x8000,0xFFFF,0xA55A};
      p16(player,0x56,state?saved_headings[seed%9]:yaw); }
    p32(player,0x184,address);
    { static const u16 positions[]={0,0x7FFF,0x8000,0xFFFF}; for(i=0;i<3;i++) p16(player,0x14+i*2,positions[(seed+i)%4]); }
    memcpy(ps1ram+BASE,expected,SIZE); memcpy(Player_work,player,sizeof(player)); memcpy(Game_stage,&stage,2); memcpy(&D_80098A58,&message,4);
    planned=seen=planned_probes=seen_probes=0; model(stage,message,flags,probe);
    st14__Stg_entry_object_wait_player_use((StgRec *)(ps1ram+BASE+16));
    FT_CHECK(seen==planned); FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0 && memcmp(Player_work,player,sizeof(player))==0);
    FT_CHECK(rd16((const u8 *)Game_stage,0)==stage && (u32)D_80098A58==message);
}
void functest_st14_Stg_entry_object_wait_player_use(void) {
    static const u16 stages[]={0,0xE,0x13,0x113,0x14,0x80}, headings[]={0,0x7FF,0xFFF,0x7FFF,0x8000,0xFFFF};
    static const u8 states[]={1,2,255}, types[]={0,1,2,0x12,0x42,0xF2,255}, directions[]={0,1,127,128,255};
    static const u32 messages[]={0,1,2,4,8,16,32,64,128,0x100,0x101,0x10080,0x7FFFFFFF,(1u<<31),0xFFFFFFFF};
    static const s32 probes[]={0,1,-1,0x100};
    u8 saved[SIZE],pl_saved[sizeof(player)],stage_saved[2]; s32 message_saved=D_80098A58;
    unsigned s,h,angle,b,f,t,st,m,p,d; u16 yaws[9];
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(pl_saved,Player_work,sizeof(player)); memcpy(stage_saved,Game_stage,2);
    ft_gen_hook=generic; ft_hook_Sce_flag_test=query; ft_hook_Sound_queue_command_at=sound;
    for(s=0;s<6;s++) for(h=0;h<6;h++) {
        s32 low=(signed16(headings[h])+0x620)&0xFFF,high=(signed16(headings[h])+0x9E0)&0xFFF;
        yaws[0]=(u16)(low-1); yaws[1]=(u16)low; yaws[2]=(u16)(low+1); yaws[3]=(u16)(high-1); yaws[4]=(u16)high; yaws[5]=(u16)(high+1);
        yaws[6]=0x8000; yaws[7]=0xFFFF; yaws[8]=0x7FFF;
        for(angle=0;angle<9;angle++) for(b=0;b<3;b++) for(f=0;f<8;f++) for(t=0;t<7;t++)
            run(stages[s],0,0,f,1,types[t],headings[h],yaws[angle],b,0,s+h+angle+b+f+t);
    }
    for(st=0;st<3;st++) for(s=0;s<6;s++) for(m=0;m<sizeof(messages)/sizeof(messages[0]);m++) for(f=0;f<16;f++)
    for(t=0;t<7;t++) for(p=0;p<4;p++) for(d=0;d<5;d++)
        run(stages[s],states[st],messages[m],f,probes[p],types[t],0,0,1,directions[d],st+s+m+f+t+p+d);
    ft_gen_hook=NULL; ft_hook_Sce_flag_test=NULL; ft_hook_Sound_queue_command_at=NULL; D_80098A58=message_saved;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(Player_work,pl_saved,sizeof(player)); memcpy(Game_stage,stage_saved,2);
}
