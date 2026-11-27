/* Literal load/store models from expected SUPPORT text.c.o (PS1 reference):
 * main 801D82DC..8390; talk 801D8DC0..8E84; weapons 8E84..8F68,
 * item menu 801DB1E0..B2AC; item OK B2AC..B43C; car B5B8..B800.
 * Jump-table targets, delay-slot stores, lbu/lb/lh/lw widths and call order
 * are read from that assembly, not inferred from the production C.
 * All 256 state bytes, signed text/fade gates, byte-counter wrap, all car
 * choices and both flag answers are covered. Every callback compares the
 * complete pre-call image and arguments, then changes live state/text/stage
 * bytes so cached loads or misplaced stores fail. Whole RAM AND scratch are
 * compared to the literal model and exactly restored. Far-store controls are
 * synthetic comparison controls; real production mutants are run separately. */
#include "fullmem.h"
#include "wraps.h"
#include "ps1ptr.h"

void support__Support_main_menu_step(void);
void __real_support__Support_roll_menu_talk(void);
void __real_support__Support_roll_weapons_menu(void);
void __real_support__Support_roll_item_menu(void);
void __real_support__Support_roll_item_ok(void);
void __real_support__Support_roll_car_menu(void);

#define STATE 0x1DC208u
#define STEP (STATE+1)
#define SUB (STATE+2)
#define SUB2 (STATE+3)
#define ANIM 0x1DC29Cu
#define SEL 0x1DC268u
#define TEXT 0x98A58u
#define FADE 0x98A72u
#define STAGE 0xC1B60u
#define ENTRY 0xC1B61u
#define FLAG 6100

static FmImg saved, base, want, got, calls[8];
static struct { int k; long long a,b,c; } trace[8];
static unsigned ne, na, variant, flag_answer, bad;
static int modeling;
static u32 r32(const u8 *p,u32 o) { u32 x; memcpy(&x,p+o,4); return x; }
static s16 r16(const u8 *p,u32 o) { s16 x; memcpy(&x,p+o,2); return x; }
static void w32(u8 *p,u32 o,u32 x) { memcpy(p+o,&x,4); }
static void w16(u8 *p,u32 o,u16 x) { memcpy(p+o,&x,2); }
/* Controlled writes at every call, shared only by the two stand-in paths. */
static long long event(int k,long long a,long long b,long long c) {
    u8 *p=modeling?want.ram:ps1ram;
    unsigned i=modeling?ne++:na++;
    if (i>=8) { bad++; return 0; }
    if (modeling) {
        trace[i].k=k;trace[i].a=a;trace[i].b=b;trace[i].c=c;
        fm_copy(&calls[i],&want);
    } else {
        fm_save(&got);
        if (i>=ne || trace[i].k!=k || trace[i].a!=a || trace[i].b!=b || trace[i].c!=c || !fm_equal(&got,&calls[i])) bad++;
    }
    p[STEP]=(u8)(0xF0+variant+i);
    p[SUB]=(u8)(0xFC+variant+i);
    p[SUB2]=(u8)(0xFE +variant+i);
    w32(p,TEXT,(variant+i)%3==2 ? 8u : (variant+i)%2 ? 0x103u : 0xFFFFFFFFu);
    p[STAGE]=(variant+i)%2 ? 0xFE : 7;
    w32(p,SEL,(variant+i)%10);
    return k==FLAG ? (long long)flag_answer : k==FTG_SUP_DEVELOP ? (variant&1 ? -128 : 0) : 0;
}
static s32 query(u32 n) { return (s32)event(FLAG,n,0,0); }
static void text(u32 slot,u32 entry) { event(FTG_5382C,slot,SUPPORT_TEXT,entry); }
static void anim(void) { w16(want.ram,ANIM,8); }

static void model(unsigned fn) {
    u8 *p=want.ram;
    unsigned s=p[fn==0?STEP:fn==4?SUB2:SUB];
    if (fn==0) {
        if (s==0) {
            if (event(FLAG,0x24,0,0)) {
                w32(p,STATE,5);event(FTG_DCD0,0x24,0,0);
                event(FTG_SUP_8490,0,0,0);return;
            }
            p[STEP]++;text(0,1);
        }
        if ((s32)r32(p,TEXT)>=0) w32(p,STATE,r32(p,0x1DC190u+4*(r32(p,TEXT)&255)));
        event(FTG_SUP_8490,0,0,0);
    } else if (fn==1) {
        if (s==0) { text(0,10);anim();p[SUB]++; }
        else if (s==2 || (s==1 && (s32)r32(p,TEXT)>=0)) p[SUB]=(u8)(s+1);
        else if (s==3) w32(p,STATE,0x203);
    } else if (fn==2) {
        if (s==0) { text(0,15);text(1,16);anim();p[SUB]++; }
        else if (s==1 && (s32)r32(p,TEXT)>=0) p[SUB]=(u8)(r32(p,TEXT)+2);
        else if (s==2) event(FTG_SUP_CHANGE,0,0,0);
        else if (s==3) event(FTG_SUP_ENHANCE,0,0,0);
        else if (s==4) w32(p,STATE,0x203);
    } else if (fn==3) {
        if (s==0) { text(0,20);anim();p[SUB]++; }
        else if (s==1 && (s32)r32(p,TEXT)>=0) p[SUB]=(u8)(r32(p,TEXT)+2);
        else if (s==2) event(FTG_SUP_ITEM,0,0,0);
        else if (s==3) w32(p,STATE,0x203);
    } else if (fn==4) {
        if (s==0) { event(FTG_17C30,9,0,0);p[SUB2]++; }
        else if (s==1 && r16(p,FADE)==0) { p[0x1DC2A9]=60;p[SUB2]++; } /* PS1-layout: literal byte oracle for shared RAM. */
        else if (s==2) { p[0x1DC2A9]--;if (p[0x1DC2A9]==0) p[SUB2]++; } /* PS1-layout: literal byte oracle for shared RAM. */
        else if (s==3) { p[0x1DC2AA]=(u8)event(FTG_SUP_DEVELOP,0,0,0);event(FTG_17C30,1,0,0);p[SUB2]++; } /* PS1-layout: literal byte oracle for shared RAM. */
        else if ((s==4 && r16(p,FADE)==0) || (s==6 && (s32)r32(p,TEXT)>=0)) p[SUB2]++;
        else if (s==5) { text(0,p[0x1DC2AA]?21:23);anim();p[SUB2]++; } /* PS1-layout: literal byte oracle for shared RAM. */
        else if (s==7) w32(p,STATE,0x203);
    } else {
        if (s==0) {
            event(FTG_DA8C,0x318,0,0);event(FTG_DA8C,0x319,0,0);event(FTG_DA8C,0x31A,0,0);
            event(FTG_DCD0,(s8)p[0x1DC138+(s8)p[STAGE]]+0x318,0,0);
            text(0,25);anim();p[SUB]++;
        } else if (s==1 && (s32)r32(p,TEXT)>=0) {
            event(FTG_DA8C,(s8)p[0x1DC138+(s8)p[STAGE]]+0x318,0,0);
            w32(p,SEL,p[TEXT]);
            if (r32(p,SEL)==8) p[SUB]=3;
            else { event(FTG_SUP_SAVE,0,0,0);p[SUB]++; }
        } else if (s==2) {
            unsigned c=r32(p,SEL);
            static const u8 stages[]={3,5,6,8,12,25,25,18};
            static const u8 entries[]={1,0,0,0,0,3,2,0};
            if (c<8) {
                u8 st=stages[c];
                if (c==0 && event(FLAG,0x55,0,0)) st=27;
                p[STAGE]=st;p[ENTRY]=entries[c];
            }
            p[0xC1B89]=p[STAGE];p[0xC1B8A]=p[ENTRY]; /* PS1-layout: literal byte oracle for shared RAM. */
            event(FTG_SUP_LEAVE,0,0,0);
        } else if (s==3) w32(p,STATE,0x203);
    }
}

void functest_support_state_menus(void) {
    static void (*const fn[])(void)={support__Support_main_menu_step,__real_support__Support_roll_menu_talk,
        __real_support__Support_roll_weapons_menu,__real_support__Support_roll_item_menu,
        __real_support__Support_roll_item_ok,__real_support__Support_roll_car_menu};
    static const s32 texts[]={-1,0,8,0x123,(-2147483647-1),0x7FFFFF00,255,256};
    unsigned f,s,v,ncontrols=0;
    fm_save(&saved);fm_pattern();fm_save(&base);
    for (f=0;f<6;f++) for (s=0;s<256;s++) for (v=0;v<32;v++) {
        fm_copy(&want,&base);
        want.ram[STEP]=want.ram[SUB]=want.ram[SUB2]=(u8)s;
        w32(want.ram,TEXT,(u32)texts[v%8]);w16(want.ram,FADE,v&1?0x8000:0);
        want.ram[0x1DC2A9]=(u8)(v==0?0:v==1?1:v==2?128:255);
        want.ram[0x1DC2AA]=v&1?128:0;
        want.ram[STAGE]=(u8)(v&1?127:-128);
        w32(want.ram,SEL,v%10);
        variant=v;flag_answer=(v/8)&1;ne=na=bad=0;
        fm_load(&want);modeling=1;model(f);modeling=0;
        ft_gen_hook=event;ft_hook_Sce_flag_test=query;
        fn[f]();
        ft_gen_hook=NULL;ft_hook_Sce_flag_test=NULL;
        fm_save(&got);
        FT_CHECK(bad==0 && na==ne);
        if (!fm_equal(&want,&got)) {
            fprintf(stderr,"SUPPORT menu %u state %u variant %u\n",f,s,v);
            fm_cmp("SUPPORT menus","production",&want,&got);
        }
        FT_CHECK(fm_equal(&want,&got));
    }
    fm_copy(&base,&got);
    FT_CHECK(fm_far_controls(&want,&got,&base,&ncontrols)==2 && ncontrols==2);
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
