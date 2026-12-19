/* DATA-OK: synthetic actor and player. m7-d16sweep5 r1: st0e Stg_interactive_object_state has the same asm as st09/st1a Stg_interactive_object_state
 * (the 1080 B F270 family): a copy of st09's test with the st0e callees (Stg_interactive_object_setup, Stg_interactive_object_available, Stg_interactive_object_facing_test (gated by ft_stage_sixmode_wrap, as their doubles are)).
 * The D16 site: state 3's grab clears Player_work f0C..f0F with one STG_SET_BYTE_QUAD; the model stores the word (p32 +0xC) and
 * every run compares the whole player image. Negative controls (each grab run): a model that clears only f0C/f0D, and one
 * that also clears +0x10, must each differ from the image the C produced (both counted, at least once each).
 * Asm's eleven states and default, fallthroughs, low-byte replies, signed byte branches and group/message
 * flags are modeled as call plans with complete call-boundary/final images.
 * The release stub flips a player flag before the caller reloads it.
 * Initializer/animation callbacks can change state and group before reloads.
 * Saved and put back: the record window, the whole Player_work image and D_80098A58. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "memmap.h"
#include "startscr.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0e__Stg_interactive_object_state(StgRec *, s32);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec)+32)
#define SOUND -1
#define EFFECT -2
static u8 expected[SIZE],player[sizeof(PL_WORK)];
static struct { int kind; long long a,b,c; s32 result; u8 rec[SIZE],pl[sizeof(PL_WORK)]; } events[8];
static unsigned planned,seen,change;
static u8 release_flags;
static int grabbed; static u8 pre_e,pre_f; static unsigned narrow_seen,spill_seen;
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static s32 signed8(u8 v) { return v>=128?(s32)v-256:v; }
static long long packed(u32 c,s32 d) { return (long long)d * (1LL << 32) + c; }
static void callback(int kind,u8 *image) {
    u16 group;
    if(!change) return;
    if(kind==FTG_ST0E_12F0) image[16+8]=255;
    else if(kind==FTG_22A8) {
        image[16+8]^=0x80;
        memcpy(&group,image+16+0x308 /* PS1-layout: actor group within its guarded image. */,2);
        group^=0x8000;
        memcpy(image+16+0x308 /* PS1-layout: actor group within its guarded image. */,&group,2);
    }
}
static void event(int kind,long long a,long long b,long long c,s32 result) {
    unsigned n=planned++; FT_CHECK(n<8); if(n>=8) return;
    events[n].kind=kind; events[n].a=a; events[n].b=b; events[n].c=c; events[n].result=result;
    memcpy(events[n].rec,expected,SIZE); memcpy(events[n].pl,player,sizeof(player));
    callback(kind,expected);
}
static s32 observe(int kind,long long a,long long b,long long c) {
    unsigned n=seen++; FT_CHECK(n<planned); if(n>=planned) return 0;
    FT_CHECK(kind==events[n].kind && a==events[n].a && b==events[n].b && c==events[n].c);
    FT_CHECK(memcmp(ps1ram+BASE,events[n].rec,SIZE)==0 && memcmp(Player_work,events[n].pl,sizeof(player))==0);
    callback(kind,ps1ram+BASE);
    if(kind==FTG_42314) memcpy(Player_work,&release_flags,1);
    return events[n].result;
}
static long long generic(int k,long long a,long long b,long long c) { return observe(k,a,b,c); }
static void sound(s16 id,void *pos) { observe(SOUND,id,(long long)(uintptr_t)pos,0); }
static s32 effect(u8 *pos,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    FT_CHECK(pos==ps1ram+BASE+16+0x14 && b==0x28 && c==0 && d==0x8000);
    FT_CHECK(e==expected[16+1] && f==ps1ram+BASE+16+0x320 && g==0x04000000 && h==0 && i==0x80);
    return observe(EFFECT,0,0,0);
}
static void model(unsigned mode,u16 group,unsigned binding,s32 first,s32 second,s32 probe,u32 message) {
    long long rec=(long long)(uintptr_t)(ps1ram+BASE+16),pl=(long long)(uintptr_t)Player_work;
    s32 pos=(s32)(PS1_KSEG0_BASE+BASE+16+0x14);
    if(mode<=2) {
        if(mode==0) { event(FTG_ST0E_12F0,rec,0,0,0); expected[16+8]++; }
        if(mode<=1) {
            event(FTG_ST0E_1D20,rec,0,0,first);
            if(first&255) event(FTG_22A8,rec,0,0,0);
            else {
                u16 current_group;
                event(FTG_22A8,rec,2,0x10,0);
                memcpy(&current_group,expected+16+0x308,2);
                p16(expected+16,0x308,current_group|2);
            }
            expected[16+8]++;
        }
        if(binding==1) {
            event(FTG_ST0E_1D6C,rec,0,0,second);
            if(second&255) expected[16+8]++; else p32(player,0x184,0);
        }
    } else if(mode==3) {
        event(FTG_42238,pl,0,0,probe);
        if(probe) {
            grabbed=1; pre_e=player[0xE]; pre_f=player[0xF];
            player[8]=3; player[9]=0; player[0x448]=0x30; p32(player,0xC,0);
            event(FTG_EE90,0x3FE,1,0,0); expected[16+0]|=1; expected[16+6]|=1; expected[16+8]++;
        }
    } else if(mode==4) expected[16+8]++;
    else if(mode==5 || (mode==8 && !(message&0x08000000))) {
        if(group&2) expected[16+8]++;
        else {
            event(FTG_22A8,rec,mode==5?1:2,0,0);
            event(SOUND,mode==5?0x103:0x104,(long long)(uintptr_t)(ps1ram+BASE+16+0x14),0,0);
        }
        expected[16+8]++;
    } else if(mode==6 || mode==9) {
        if(expected[16+0xA7]&128) expected[16+8]++;
        event(FTG_2488,rec,0,0,0);
    } else if(mode==7) {
        event(FTG_ST0E_1D20,rec,0,0,first);
        if(!(first&255)) event(FTG_5C150,2,2,0,0);
        else if(expected[16+0xD]==0) event(FTG_63BC8,pos,2,packed(0,signed8(expected[16+0xE])),0);
        else if(expected[16+0xD]==1) event(FTG_63BC8,pos,2,0,0);
        else if(expected[16+0xD]&128) {
            event(FTG_5C150,2,1,((expected[16+0xD]&127u)<<8)|expected[16+0xE],0);
            event(FTG_DA8C,signed8(expected[16+0xC])+0x400,0,0,0);
        } else if(expected[16+0xE]==255) event(FTG_5C150,2,2,0,0);
        else {
            if(expected[16+0xC]==0x40 || expected[16+0xC]==0x42) event(FTG_63BC8,pos,2,packed(0,12),0);
            else event(FTG_5C150,2,0,expected[16+0xE],0);
            event(FTG_DA8C,signed8(expected[16+0xC])+0x400,0,0,0); player[0x448]=0x35;
        }
        expected[16+8]++;
    } else if(mode==10) {
        event(FTG_EE90,0x3FE,2,0,0); event(FTG_42314,pl,0,0,0);
        player[0]=release_flags;
        p32(player,0x184,0); player[0]|=2; p16(expected+16,0x308,group&0xFFFD); expected[16+8]=1;
    }
    event(FTG_51B68,rec,1,0,0); event(EFFECT,0,0,0,0); p32(expected+16,0x320,0);
}
static void run(unsigned mode,u16 group,unsigned binding,s32 first,s32 second,s32 probe,u32 message,u8 c,u8 d,u8 e,u8 anim,unsigned seed) {
    unsigned i; u32 address=binding==1?PS1_KSEG0_BASE+BASE+16:binding==2?PS1_KSEG0_BASE+BASE+32:0;
    for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+seed);
    for(i=0;i<sizeof(player);i++) player[i]=(u8)(i*53+seed);
    { static const u8 flags[]={0,0xFF,0x80,0x40,0x55,0xAA};
      expected[16]=flags[seed%6]; expected[16+6]=flags[(seed+1)%6]; player[0]=flags[(seed+2)%6]; }
    expected[16+8]=(u8)mode; expected[16+0xC]=c; expected[16+0xD]=d; expected[16+0xE]=e; expected[16+0xA7]=anim;
    p16(expected+16,0x308,group); p32(player,0x184,address);
    release_flags=(u8)(player[0]^0x80u); memcpy(&D_80098A58,&message,4);
    memcpy(ps1ram+BASE,expected,SIZE); memcpy(Player_work,player,sizeof(player));
    planned=seen=0; grabbed=0; model(mode,group,binding,first,second,probe,message);
    st0e__Stg_interactive_object_state((StgRec *)(ps1ram+BASE+16),0);
    FT_CHECK(seen==planned); FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0 && memcmp(Player_work,player,sizeof(player))==0);
    FT_CHECK((u32)D_80098A58==message);
    if(grabbed) {
        u8 alt[sizeof(PL_WORK)];
        memcpy(alt,player,sizeof alt); alt[0xE]=pre_e; alt[0xF]=pre_f;   /* f0C/f0D cleared only */
        if(pre_e|pre_f) { FT_CHECK(memcmp(Player_work,alt,sizeof alt)!=0); narrow_seen++; }
        memcpy(alt,player,sizeof alt); alt[0x10]=0;                       /* a spill past f0F */
        if(player[0x10]) { FT_CHECK(memcmp(Player_work,alt,sizeof alt)!=0); spill_seen++; }
    }
}
void functest_st0e_Stg_interactive_object_state(void) {
    static const s32 answers[]={0,1,2,4,8,16,32,64,128,0x100,-1,0xFF00,0x10080};
    static const s32 probes[]={0,1,-1,0x100,(-2147483647-1)};
    static const u16 groups[]={0,2,0xFFFD,0xFFFF};
    static const u8 anims[]={0,127,128,255}, cs[]={0,1,0x3F,0x40,0x41,0x42,0x43,127,128,255},ds[]={0,1,2,127,128,129,255},es[]={0,1,127,128,254,255};
    u8 saved[SIZE],pl_saved[sizeof(player)]; s32 message_saved=D_80098A58;
    unsigned mode,g,b,a,q,p,m,anim,c,d,e;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(pl_saved,Player_work,sizeof(player));
    ft_gen_hook=generic; ft_stage_sixmode_wrap=1; ft_hook_Sound_queue_command_at=sound; ft_hook_Nearobj_append_single=effect; narrow_seen=spill_seen=0;
    for(change=0;change<2;change++) {
    for(mode=0;mode<256;mode++) {
        if(mode>=11) { run(mode,0xFFFF,1,1,1,1,0,0x40,0,127,0,mode); continue; }
        for(g=0;g<4;g++) for(b=0;b<3;b++) for(a=0;a<(mode<=1||mode==7?sizeof(answers)/sizeof(answers[0]):1);a++) for(q=0;q<(mode<=2?sizeof(answers)/sizeof(answers[0]):1);q++)
        for(p=0;p<(mode==3?sizeof(probes)/sizeof(probes[0]):1);p++) for(m=0;m<2;m++) for(anim=0;anim<4;anim++)
            run(mode,groups[g],b,answers[a],answers[q],probes[p],m?0x08000000:0,0x40,0,127,anims[anim],mode+g+b+a+q+p+m+anim);
    }
    for(c=0;c<10;c++) for(d=0;d<7;d++) for(e=0;e<6;e++) for(a=0;a<sizeof(answers)/sizeof(answers[0]);a++)
        run(7,0xFFFF,1,answers[a],0,1,0,cs[c],ds[d],es[e],0,c+d+e+a);
        }
    ft_gen_hook=NULL; ft_stage_sixmode_wrap=0; ft_hook_Sound_queue_command_at=NULL; ft_hook_Nearobj_append_single=NULL;
    FT_CHECK(narrow_seen>0 && spill_seen>0); D_80098A58=message_saved;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(Player_work,pl_saved,sizeof(player));
}
