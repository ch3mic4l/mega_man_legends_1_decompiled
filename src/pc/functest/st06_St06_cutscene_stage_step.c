/* DATA-OK: synthetic scene/player/actor records, pad words and scripted calls.
 * Model derived from the 17-entry assembly switch. Every call observes all
 * record/player/actor/global destination windows; the final comparison covers
 * the entire RAM image. Callee numerical implementations are not exercised.
 * Actor pointers use KSEG0/KSEG1 except for the early skip's empty slots. The rejected
 * KUSEG probe is recorded in the lane report. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
void st06__St06_cutscene_stage_step(StgRec *);
#define REC 0x140000u
#define PLAYER 0xb51b0u
#define CHILD 0x150000u
#define REQUEST 0xc3558u
#define MODE (REQUEST+0x14u)
#define PAD 0x98a58u
#define TRANSITION 0x98a72u
#define CAMERA_FLAG 0xa395cu
#define RESET_HW 0xc0f96u
#define TABLE_A 0x123efcu
#define TABLE_B 0x123f4cu
#define MAX_EVENT 24
#define SNAP_SIZE 0x1200u
static const struct Region { unsigned off,len; } regions[]={
    {REC,0x600},{PLAYER,0x500},{CHILD,0x100},{CHILD+0x1000,0x100},
    {CHILD+0x2000,0x100},{CHILD+0x3000,0x100},{CHILD+0x4000,0x100},
    {CHILD+0x5000,0x100},{REQUEST,0x40},{PAD,0x20},{CAMERA_FLAG,4},{RESET_HW,2}
};
static u8 saved[PS1_RAM_SIZE],initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE];
static struct Event { int kind;s32 reply;long long a,b,c;u8 snap[SNAP_SIZE]; } events[MAX_EVENT];
static unsigned count,seen,case_id,diagnosed,effects,paths[18][2];
static s32 ready_reply,input_reply,flag_reply;
enum { K_FREE=-1,K_FLAG_TEST=-2 };
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static u32 get32(const u8 *p) { u32 v;memcpy(&v,p,4);return v; }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static long long pointer(unsigned off) { return (long long)(intptr_t)(ps1ram+off); }
static int branch(unsigned id,int value) { paths[id][!!value]++;return !!value; }
static unsigned object(unsigned slot) { return get32(expected+REC+0x24+slot*4)&0x1fffffu; }
static void object_byte(unsigned slot,unsigned off,u8 value) { expected[object(slot)+off]=value; }
static void object_half(unsigned slot,unsigned off,u16 value) { put16(expected+object(slot)+off,value); }
static void object_word(unsigned slot,unsigned off,u32 value) { put32(expected+object(slot)+off,value); }
static void increment(void) { expected[REC+4]++; }
static void effect(u8 *image,int kind) {
    /* PS1-layout: image is all PS1 RAM; REC is the complete scene record,
     * PLAYER its player record and MODE the request byte at REQUEST+0x14. */
    if(!effects) return;
    if(kind==FTG_ST06_SCENE_INIT) { image[REC+4]=0xff;image[PLAYER]^=0x80; }
    if(kind==FTG_F158) image[REC+4]=0xff;
    if(kind==K_FREE) { image[REC+4]=effects==1?0xff:0xfe;image[MODE]=effects==1?0xff:0x7f; }
    if(kind==FTG_DE84) image[REC+0xa]^=1;
    if(kind==FTG_ST06_SCENE_DISPATCH) image[REC+0xf]^=0x3c;
    if(kind==FTG_ST06_SCENE_FINISH) image[REC]=0x6a;
    if(kind==FTG_EC0C) image[REC+0xf]^=0x57;
    if(kind==FTG_F070) image[PLAYER+0xbd]^=0x80;
    if(effects==2 && kind==K_FREE) put32(image+REC+0x24,PS1_KSEG0_BASE+CHILD+0x4000);
    if(effects==2 && kind==FTG_EAE8) put32(image+REC+0x30,PS1_KSEG0_BASE+CHILD+0x5000);
}
static s32 answer(int kind) {
    return kind==FTG_42238?ready_reply:kind==FTG_DE84?input_reply:kind==K_FLAG_TEST?flag_reply:0;
}
static s32 event(int kind,long long a,long long b,long long c) {
    FT_CHECK(count<MAX_EVENT);
    if(count>=MAX_EVENT) return 0;
    struct Event *e=&events[count++];unsigned at=0;
    e->kind=kind;e->a=a;e->b=b;e->c=c;e->reply=answer(kind);
    for(unsigned i=0;i<sizeof regions/sizeof regions[0];i++) {
        memcpy(e->snap+at,expected+regions[i].off,regions[i].len);at+=regions[i].len;
    }
    FT_CHECK(at<=SNAP_SIZE);effect(expected,kind);return e->reply;
}
static long long actual(int kind,long long a,long long b,long long c) {
    FT_CHECK(seen<count);if(seen>=count) return 0;
    struct Event *e=&events[seen++];unsigned at=0;int same=1;
    FT_CHECK(kind==e->kind && a==e->a && b==e->b && c==e->c);
    for(unsigned i=0;i<sizeof regions/sizeof regions[0];i++) {
        unsigned off=regions[i].off,len=regions[i].len;
        if(memcmp(ps1ram+off,e->snap+at,len)) {
            same=0;
            if(!diagnosed) for(unsigned j=0;j<len;j++) if(ps1ram[off+j]!=e->snap[at+j]) {
                fprintf(stderr,"scene case=%u event=%u kind=%d off=%x expected=%02x actual=%02x\n",case_id,seen-1,kind,off+j,e->snap[at+j],ps1ram[off+j]);diagnosed=1;break;
            }
        }
        at+=len;
    }
    FT_CHECK(same);effect(ps1ram,kind);return e->reply;
}
static void free_call(u8 *rec) { actual(K_FREE,(long long)(intptr_t)rec,0,0); }
static s32 flag_call(u32 n) { return (s32)actual(K_FLAG_TEST,n,0,0); }
static void model_tail(void) { event(FTG_EC0C,0,0,0);event(FTG_F070,0,0,0); }
static void model_dispatch(void) { event(FTG_ST06_SCENE_DISPATCH,pointer(REC),0,0);model_tail(); }
static void model_free(unsigned slot) { event(K_FREE,pointer(object(slot)),0,0); }
static void model_finish(void) { event(FTG_DCD0,0x7e0,0,0);event(FTG_ST06_SCENE_FINISH,0,0,0);expected[REC]=0; }
static void pair_byte(unsigned off,u8 value) {
    unsigned a=object(3),b=object(0);expected[a+off]=value;expected[b+off]=value;
}
static void actor_zero_setup(void) {
    object_half(0,0x14,0x6f);object_half(0,0x16,0xffff);object_half(0,0x18,0xff9b);
    object_word(0,0x1c,0x006f0000);object_word(0,0x20,0xffff0000u);object_word(0,0x24,0xff9b0000u);
    object_half(0,0x56,0);object_byte(0,0xe,0);object_byte(0,0xd,1);object_half(0,0x44,0);
}
static void actor_three_position(void) {
    object_half(3,0x14,get16(expected+object(3)+0x14)+10);object_half(3,0x18,0xfec3);
}
static void actor_pair_counters(void) { pair_byte(8,0);object_byte(0,0xc,0x46);object_byte(3,0xc,0x47); }
static void model_camera(void) { event(FTG_ST06_SCENE_CAMERA,0,0,0);expected[CAMERA_FLAG]=1;event(FTG_39820,0,0,0); }
static void model_effect_pair(void) { event(FTG_EAE8,pointer(TABLE_B),0,0);event(FTG_EAE8,pointer(TABLE_B+0x14),0,0); }
static void model(void) {
    unsigned state=expected[REC+4];
    if(!branch(0,state<17)) return;
    switch(state) {
    case 0:
        event(FTG_17C30,2,0,0);event(FTG_ST06_SCENE_INIT,pointer(REC),0,0);
        increment();expected[PLAYER]|=3;model_tail();return;
    case 1:
        if(branch(1,event(FTG_42238,pointer(PLAYER),0,0)!=0)) {
            expected[PLAYER+8]=3;expected[PLAYER+9]=1;expected[PLAYER+0x448]=0x30;
            put16(expected+PLAYER+0x438,0x200);put16(expected+PLAYER+0x43a,0xfcff);put16(expected+PLAYER+0x43c,0x2e8);
            put32(expected+PLAYER+0x428,0x02000000);put32(expected+PLAYER+0x42c,0xfcff0000u);put32(expected+PLAYER+0x430,0x02e80000);
            put16(expected+PLAYER+0x440,0);put16(expected+PLAYER+0x442,0x800);put16(expected+PLAYER+0x444,0);
            expected[PLAYER+0xbd]|=0x10;increment();
        }
        model_tail();return;
    case 2:
        if(branch(2,get16(expected+TRANSITION)==0)) increment();
        model_tail();return;
    case 3:
        put16(expected+RESET_HW,0);expected[PLAYER+0xbd]|=0x20;expected[REC+0xa]=1;
        event(FTG_F158,0,0,0);increment();model_tail();return;
    case 4:
        if(!branch(3,expected[REC+0xb]==0)) { increment();return; }
        if(branch(4,event(FTG_DE84,0,0,0)!=0) && branch(5,expected[REC+0xa]==1)) {
            event(FTG_53AA4,0,0,0);event(FTG_ENQ2,0,1,0);expected[REC+4]=12;
        }
        model_dispatch();return;
    case 5:
        if(branch(6,expected[MODE]==2)) { model_free(0);increment();expected[MODE]++; }
        model_dispatch();return;
    case 6:
        if(branch(7,expected[MODE]==0)) { event(FTG_17C30,2,0,0);event(FTG_E6C0,0,0,0);increment();event(FTG_F158,0,0,0); }
        model_dispatch();return;
    case 7:
        increment();event(FTG_F158,0,0,0);return;
    case 8:
        if(branch(8,get16(expected+TRANSITION)==0)) { expected[REC+0xa]=1;increment();event(FTG_F158,0,0,0); }
        model_dispatch();return;
    case 9:
        if(branch(9,expected[REC+8]==0xff)) { increment();return; }
        if(branch(10,event(FTG_DE84,0,0,0)!=0) && branch(11,expected[REC+0xa]==1)) {
            event(FTG_53AA4,0,0,0);event(FTG_ENQ2,0,1,0);expected[REC+4]=16;
        }
        model_dispatch();return;
    case 10:
        if(branch(12,get16(expected+TRANSITION)==0)) increment();
        return;
    case 11:
        if(branch(13,(get32(expected+PAD)&0x08000000u)!=0)) return;
        expected[PLAYER]|=2;event(FTG_42314,pointer(PLAYER),0,0);model_camera();
        pair_byte(3,1);actor_pair_counters();object_half(0,0x14,0x6f);
        object_half(0,0x18,get16(expected+object(0)+0x18)-20);actor_three_position();
        model_free(1);model_free(2);model_free(3);model_effect_pair();event(FTG_DA8C,0x2c,0,0);model_finish();return;
    case 12:
        expected[MODE]=1;expected[REQUEST+0x16]=6;
        expected[REQUEST+0x17]=branch(14,event(K_FLAG_TEST,0x629,0,0)!=0)?4:1;
        expected[REQUEST+0x19]=9;expected[REQUEST+0x15]=0;expected[REQUEST+0x18]=0xff;increment();return;
    case 13:
        if(branch(15,expected[MODE]==2)) { model_free(0);model_camera();increment();expected[MODE]++; }
        return;
    case 14:
        if(!branch(16,expected[MODE]==0)) return;
        put16(expected+PLAYER+0x438,0xffb2);put16(expected+PLAYER+0x14,0xffb2);
        put16(expected+PLAYER+0x43c,0xffaf);put16(expected+PLAYER+0x18,0xffaf);
        put32(expected+PLAYER+0x428,0xffb20000u);put32(expected+PLAYER+0x1c,0xffb20000u);
        put16(expected+PLAYER+0x43a,0xffff);put16(expected+PLAYER+0x16,0xffff);
        put32(expected+PLAYER+0x42c,0xffff0000u);put32(expected+PLAYER+0x20,0xffff0000u);
        put32(expected+PLAYER+0x430,0xffaf0000u);put32(expected+PLAYER+0x24,0xffaf0000u);
        put16(expected+PLAYER+0x442,0x800);put16(expected+PLAYER+0x56,0x800);expected[PLAYER+0x448]=0x30;
        expected[PLAYER]|=2;event(FTG_EAE8,pointer(TABLE_A),0,0);actor_zero_setup();
        event(FTG_EAE8,pointer(TABLE_A+0x50),0,0);event(FTG_EAE8,pointer(TABLE_A+0x64),0,0);event(FTG_EAE8,pointer(TABLE_A+0x3c),0,0);
        pair_byte(3,1);actor_three_position();actor_pair_counters();
        object_half(1,0x56,0);object_half(1,0x44,0);object_half(2,0x56,0);object_half(2,0x44,0);
        object_half(3,0x56,0x800);object_half(3,0x44,0);event(FTG_17C30,1,0,0);increment();return;
    case 15:
        if(!branch(17,get16(expected+TRANSITION)==0)) return;
        event(FTG_DA8C,0x2c,0,0);event(FTG_42314,pointer(PLAYER),0,0);
        model_free(4);model_free(5);model_free(3);model_effect_pair();model_finish();return;
    case 16:
        expected[PLAYER]|=2;model_camera();actor_zero_setup();pair_byte(3,1);actor_three_position();
        model_free(1);model_free(2);model_free(3);model_effect_pair();actor_pair_counters();
        object_half(3,0x56,0x800);object_half(3,0x44,0);event(FTG_DA8C,0x2c,0,0);event(FTG_42314,pointer(PLAYER),0,0);
        model_free(1);model_free(2);model_free(3);model_finish();return;
    }
}
typedef struct Case {
    unsigned state,sub,byte8,byte_b,mode,transition,pad,layout,seed,changes;
    s32 reply;
} Case;
static void run_case(Case c) {
    static const u16 positions[]={0,1,0x7fff,0x8000,0xfff5,0xffff};
    static const u32 segments[]={PS1_KSEG0_BASE,PS1_KSEG1_BASE};
    unsigned i,j;
    /* Vary the old substate so the stores of 1 in states 3 and 8 are observable. */
    if(c.state!=4 && c.state!=9) { static const u8 old_sub[]={0,1,2,0x80,0xff};c.sub=old_sub[c.seed%5]; }
    memcpy(expected,initial,sizeof expected);
    for(i=0;i<sizeof regions/sizeof regions[0];i++)
        for(j=0;j<regions[i].len;j++) expected[regions[i].off+j]=(u8)(j*37+c.seed);
    for(i=0;i<6;i++) {
        unsigned target=CHILD+i*0x1000;
        if(c.layout==1 && i==3) target=CHILD;
        if(c.layout==2 && (i==0 || i==3)) target=CHILD+(i==0?3:0)*0x1000;
        put32(expected+REC+0x24+i*4,segments[c.seed%2]+target);
        put16(expected+CHILD+i*0x1000+0x14,positions[(i+c.seed)%6]);
        put16(expected+CHILD+i*0x1000+0x16,positions[(i+c.seed+1)%6]);
        put16(expected+CHILD+i*0x1000+0x18,positions[(i+c.seed+2)%6]);
    }
    if(c.layout==3) put32(expected+REC+0x24,0);
    if(c.layout>=4) {
        if(c.layout!=5) put32(expected+REC+0x28,0);
        if(c.layout!=4) put32(expected+REC+0x2c,0);
        put16(expected+0x44,0xffff);
        put16(expected+0x56,0xffff);
    }
    expected[REC+4]=(u8)c.state;expected[REC+0xa]=(u8)c.sub;expected[REC+8]=(u8)c.byte8;expected[REC+0xb]=(u8)c.byte_b;
    expected[MODE]=(u8)c.mode;put16(expected+TRANSITION,(u16)c.transition);put32(expected+PAD,c.pad);
    memcpy(ps1ram,expected,sizeof expected);
    effects=c.changes;ready_reply=input_reply=flag_reply=c.reply;count=seen=0;
    model();st06__St06_cutscene_stage_step((StgRec *)(ps1ram+REC));
    FT_CHECK(seen==count);
    if(!diagnosed && memcmp(ps1ram,expected,sizeof expected)) for(i=0;i<sizeof expected;i++) if(ps1ram[i]!=expected[i]) {
        fprintf(stderr,"scene final case=%u state=%u sub=%u b8=%u bB=%u mode=%u trans=%u pad=%x layout=%u seed=%u changes=%u reply=%d off=%x expected=%02x actual=%02x\n",case_id,c.state,c.sub,c.byte8,c.byte_b,c.mode,c.transition,c.pad,c.layout,c.seed,c.changes,c.reply,i,expected[i],ps1ram[i]);diagnosed=1;break;
    }
    FT_CHECK(memcmp(ps1ram,expected,sizeof expected)==0);case_id++;
}
void functest_st06_St06_cutscene_stage_step(void) {
    static const unsigned bytes[]={0,1,0x80,0xff};
    static const unsigned modes[]={0,1,2,3,0x80,0xff};
    static const unsigned subs[]={0,1,2,0x80,0xff};
    static const unsigned transitions[]={0,1,0x7fff,0x8000,0xffff};
    static const unsigned pads[]={0,1,0x04000000u,0x08000000u,0xffffffffu};
    static const unsigned seeds[]={0,1,2,3,0x7f,0x80,0xfe,0xff};
    static const s32 replies[]={0,1,0x100,-2147483647-1};
    static const unsigned mode_states[]={5,6,13,14};
    static const unsigned sub_states[]={4,9};
    static const unsigned transition_states[]={2,8,10,15};
    static const unsigned reply_states[]={1,4,9,12};
    FtGenHook *oldgen=ft_gen_hook,*oldscene=ft_hook_st06_St06_cutscene_stage_step;
    FtFree *oldfree=ft_hook_Pool_defer_class20_free;FtFlagQuery *oldflag=ft_hook_Sce_flag_test;
    int oldgate=ft_st1a_wrap;
    unsigned state,a,b,r,l,k,s,i;
    Case c={0};
    memcpy(saved,ps1ram,sizeof saved);
    for(i=0;i<sizeof initial;i++) initial[i]=(u8)(i*37+11);
    memset(paths,0,sizeof paths);case_id=diagnosed=0;
    ft_gen_hook=actual;ft_hook_st06_St06_cutscene_stage_step=actual;ft_hook_Pool_defer_class20_free=free_call;ft_hook_Sce_flag_test=flag_call;ft_st1a_wrap=1;
    for(state=0;state<256;state++) {
        c=(Case){0};c.state=state;c.sub=1;
        if(state>=17) { for(s=0;s<2;s++) { c.seed=seeds[s];run_case(c); }continue; }
        if(state==4 || state==9) {
            for(b=0;b<4;b++) for(r=0;r<4;r++) for(a=0;a<5;a++) for(l=0;l<3;l++) for(k=0;k<3;k++) {
                c.byte_b=bytes[b];c.byte8=bytes[b];c.reply=replies[r];c.sub=subs[a];c.layout=l;c.changes=k;c.seed=seeds[(a+b+r)%8];run_case(c);
            }
        } else if(state==5 || state==6 || state==13 || state==14) {
            for(a=0;a<6;a++) for(l=0;l<3;l++) for(k=0;k<3;k++) for(s=0;s<4;s++) {
                c.mode=modes[a];c.layout=l;c.changes=k;c.seed=seeds[s];run_case(c);
            }
        } else if(state==1 || state==12) {
            for(r=0;r<4;r++) for(l=0;l<3;l++) for(k=0;k<3;k++) for(s=0;s<8;s++) {
                c.reply=replies[r];c.layout=l;c.changes=k;c.seed=seeds[s];run_case(c);
            }
        } else if(state==2 || state==8 || state==10 || state==15) {
            for(a=0;a<5;a++) for(l=0;l<3;l++) for(k=0;k<3;k++) for(s=0;s<4;s++) {
                c.transition=transitions[a];c.layout=l;c.changes=k;c.seed=seeds[s];run_case(c);
            }
        } else if(state==11) {
            for(a=0;a<5;a++) for(l=0;l<3;l++) for(k=0;k<3;k++) for(s=0;s<4;s++) {
                c.pad=pads[a];c.layout=l;c.changes=k;c.seed=seeds[s];run_case(c);
            }
        } else {
            for(l=0;l<3;l++) for(k=0;k<3;k++) for(s=0;s<8;s++) { c.layout=l;c.changes=k;c.seed=seeds[s];run_case(c); }
        }
    }
    /* Isolate every pad bit and every nonzero transition-halfword bit. */
    for(i=0;i<32;i++) { c=(Case){.state=11,.pad=1u<<i,.seed=i};run_case(c); }
    for(s=0;s<4;s++) for(i=0;i<16;i++) {
        c=(Case){.state=transition_states[s],.transition=1u<<i,.seed=i};run_case(c);
    }
    /* The mode and substate tests compare complete bytes, not low bits. */
    for(s=0;s<4;s++) for(a=0;a<256;a++) {
        c=(Case){.state=mode_states[s],.mode=a,.seed=a};run_case(c);
    }
    for(s=0;s<2;s++) for(a=0;a<256;a++) {
        c=(Case){.state=sub_states[s],.sub=a,.reply=1,.seed=a};run_case(c);
    }
    for(a=0;a<256;a++) {
        c=(Case){.state=4,.byte_b=a,.sub=1,.reply=1,.seed=a};run_case(c);
        c=(Case){.state=9,.byte8=a,.sub=1,.reply=1,.seed=a};run_case(c);
    }
    /* Every callee result bit is a nonzero word, including the sign bit. */
    for(s=0;s<4;s++) for(i=0;i<32;i++) {
        c=(Case){.state=reply_states[s],.sub=1,.reply=i==31?(-2147483647-1):(s32)(1u<<i),.seed=i};run_case(c);
    }
    for(i=0;i<18;i++) FT_CHECK(paths[i][0] && paths[i][1]);
    /* Skip before slot zero exists. model_free expects ps1ram itself here. */
    run_case((Case){.state=13,.mode=2,.layout=3});
    /* Each missing actor separately and both aliasing the same low RAM. */
    for(l=4;l<=6;l++) run_case((Case){.state=14,.layout=l});
    FT_CHECK(case_id==6822);
    ft_gen_hook=oldgen;ft_hook_st06_St06_cutscene_stage_step=oldscene;ft_hook_Pool_defer_class20_free=oldfree;ft_hook_Sce_flag_test=oldflag;ft_st1a_wrap=oldgate;
    memcpy(ps1ram,saved,sizeof saved);
}
