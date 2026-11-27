/* DATA-OK: invented weapon tables, prices, pads and callback writes.
 * Literal asm oracles: SUPPORT (change model retained as a synthetic reference;
 * only enhance production is exercised by this fixture) 801D952C..801D9790 (change) and
 * 801D9794..801D99C8 (enhance). Halfword counter gates the entire body;
 * pad 10 then 40 selects signed direction, word selection wraps at 13/0.
 * Flag query, scroll/text reset, back and accept are separate branches.
 * The callback plan follows the delay-slot stores, including weapon byte
 * before refill, then fresh signed equip and weapon bytes after calls.
 * Enhance reads the price as unsigned halfword at row*40 + level*2.
 * All calls check arguments and full RAM/scratch, and can mutate future
 * reads. Exact entry restoration and synthetic far controls are explicit.
 */
#include "fullmem.h"
#include "wraps.h"

void __real_support__Support_roll_change_weapon_cursor(void);
void __real_support__Support_roll_enhance_weapon_cursor(void);
enum { CNT=0x1DC212, DIR=0x1DC29A, SEL=0x1DC268, ANSWER=0x1DC298,
       REQUEST=0x1DC29C, SUB=0x1DC20B, HELD=0xC0C26, EDGE=0xC0C2A,
       WEAPONS=0x1DC0C8, TEXTS=0x1DC088, FLAG_KIND=-1 };
static FmImg saved, base, want, got, calls[12];
static unsigned ncall,seen,mutate,variant;
static int kinds[12],owned;
static long long args[12][3];
static u16 g16(const u8 *p,unsigned a) {u16 v;memcpy(&v,p+a,2);return v;}
static u32 g32(const u8 *p,unsigned a) {u32 v;memcpy(&v,p+a,4);return v;}
static void p16(u8 *p,unsigned a,u16 v) {memcpy(p+a,&v,2);}
static void p32(u8 *p,unsigned a,u32 v) {memcpy(p+a,&v,4);}
/* PS1-layout: p is a full RAM image; 0xB55FE/0xB5322 are callback bytes. */
static void change(u8 *p,int k,unsigned i) {
    static const u16 edges[]={0,0x1000,0x4000,8,0x5008};
    if(!mutate)return;
    if(k==FLAG_KIND) {
        p16(p,DIR,(u16)((int)(variant%3)-1));
        p32(p,SEL,(variant+3)%13);
    }
    if(k==FTG_53AA4 || k==FTG_5382C) {
        p32(p,SEL,(variant+i)%13);p16(p,EDGE,edges[(variant+i)%5]);
        p[SUB]^=0xFD;
    }
    if(k==FTG_37594)p[0xB55FE]=(u8)((variant%3)==0?0x80:(variant%3)); /* PS1-layout: literal assembly RAM byte offsets. */
    if(k==FTG_EE90)p[0xB5322]=(u8)((variant%3)==0?0x80:(variant%3)); /* PS1-layout: literal assembly RAM byte offsets. */
}
static void plan(int k,long long a,long long b,long long c) {
    FT_CHECK(ncall<12);kinds[ncall]=k;args[ncall][0]=a;args[ncall][1]=b;args[ncall][2]=c;
    fm_copy(&calls[ncall],&want);change(want.ram,k,ncall);ncall++;
}
static long long observe(int k,long long a,long long b,long long c) {
    FT_CHECK(seen<ncall);if(seen>=ncall)return 0;
    FT_CHECK(kinds[seen]==k && args[seen][0]==a && args[seen][1]==b && args[seen][2]==c);
    fm_save(&got);FT_CHECK(fm_equal(&got,&calls[seen]));change(ps1ram,k,seen++);
    return k==FLAG_KIND?owned:0;
}
static s32 flag(u32 f) {return (s32)observe(FLAG_KIND,f,0,0);}
static void text(unsigned entry) {plan(FTG_5382C,0,(PS1_KSEG0_BASE+0x1E4000u),entry);}
/* PS1-layout: RAM bytes 0xB5320, 0xB5322, 0xB55FE and 0xB55FF
 * model the weapon/equip flags in the literal assembly. */
static void model(unsigned enhance) {
    u8 *p=want.ram;
    s32 selection;
    unsigned held,position;
    ncall=0;if(g16(p,CNT))return;
    held=g16(p,HELD);
    if(held&0x10)p16(p,DIR,0xFFFF);
    if(held&0x40)p16(p,DIR,1);
    selection=(s32)(g32(p,SEL)+(u32)(s32)(s16)g16(p,DIR));
    if(selection>=13)selection=0;
    if(selection<0)selection=12;
    p32(p,SEL,(u32)selection);
    plan(FLAG_KIND,g16(p,WEAPONS+(unsigned)selection*2)+0x4C0,0,0);
    if(!owned) {p16(p,CNT,(u16)(g16(p,DIR)*16));return;}
    if(g16(p,DIR)) {
        p16(p,CNT,(u16)(g16(p,DIR)*16));p16(p,DIR,0);plan(FTG_53AA4,0,0,0);
        if(enhance) {plan(FTG_C24C,(s32)g32(p,SEL),0,0);text(0x83);}
        else text(p[TEXTS+g32(p,SEL)*2]);
        p16(p,0x1DC294,0);p16(p,0x1DC292,0);p16(p,0x1DC290,0);
    }
    if(g16(p,EDGE)&0x1000) {
        p16(p,ANSWER,2);if(enhance)p[SUB]++;
        plan(FTG_53AA4,0,0,0);if(enhance)plan(FTG_53AA4,1,0,0);
    }
    if(g16(p,EDGE)&0x4008) {
        plan(FTG_53AA4,0,0,0);
        if(enhance) {
            position=g32(p,SEL);
            plan(FTG_5C224,g16(p,0x8D8EC+position*40+p[0xB56A4+g16(p,WEAPONS+position*2)*8]*2)*10,0,0);
            text(0x99);p16(p,REQUEST,8);p16(p,ANSWER,1);
        } else {
            text(0x65);plan(FTG_A008,0x88,0,0);p16(p,REQUEST,8);
            position=g32(p,SEL);p16(p,ANSWER,1);p[0xB5322]=(u8)g16(p,WEAPONS+position*2); /* PS1-layout: literal assembly RAM byte offsets. */
            plan(FTG_37594,0,0,0);
            if((s8)p[0xB55FE]>0) { /* PS1-layout: literal assembly RAM byte offsets. */
                plan(FTG_EE90,8,0x80,0);p[0xB5320]=p[0xB5322]; /* PS1-layout: literal assembly RAM byte offsets. */
                p[0xB55FF]=(s8)p[0xB5320]>0;plan(FTG_1F5E4,0,0,0); /* PS1-layout: literal assembly RAM byte offsets. */
            }
        }
    }
}
static void fixture(unsigned enhance) {
    static const u16 edges[]={0,0x1000,0x4000,8,0x5008};
    static const u16 helds[]={0,0x10,0x40,0x50};
    unsigned sel,h,e,d,busy,count=0,i,controls=0;
    fm_save(&saved);fm_pattern();
    for(i=0;i<13;i++) {p16(ps1ram,WEAPONS+i*2,(u16)(i*7));p16(ps1ram,TEXTS+i*2,(u16)(0xFE01+i*53));}
    for(i=0;i<100;i++)ps1ram[0xB56A4+i*8]=(u8)(i%20);
    fm_save(&base);ft_gen_hook=observe;ft_hook_Sce_flag_test=flag;
    for(mutate=0;mutate<2;mutate++)for(sel=0;sel<13;sel++)for(h=0;h<4;h++)
    for(e=0;e<5;e++)for(d=0;d<3;d++)for(owned=0;owned<2;owned++)for(busy=0;busy<2;busy++) {
        fm_load(&base);variant=count;
        p32(ps1ram,SEL,sel);p16(ps1ram,DIR,(u16)((int)d-1));
        p16(ps1ram,CNT,busy?(u16)(count|1):0);p16(ps1ram,HELD,helds[h]);p16(ps1ram,EDGE,edges[e]);
        ps1ram[SUB]=(u8)(0xFEu+count);ps1ram[0xB55FE]=(u8)(count%3?1:0xFF);
        fm_save(&want);model(enhance);seen=0;
        if(enhance)__real_support__Support_roll_enhance_weapon_cursor();
        else __real_support__Support_roll_change_weapon_cursor();
        FT_CHECK(seen==ncall);fm_save(&got);FT_CHECK(fm_equal(&want,&got));count++;
    }
    FT_CHECK(count==6240);fm_copy(&calls[0],&got);
    FT_CHECK(fm_far_controls(&want,&got,&calls[0],&controls)==2 && controls==2);
    ft_gen_hook=NULL;ft_hook_Sce_flag_test=NULL;
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));(void)fm_cmp;
}
void functest_support_Support_roll_enhance_weapon_cursor(void) {fixture(1);}
