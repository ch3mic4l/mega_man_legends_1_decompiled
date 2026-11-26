/* DATA-OK: synthetic byte records, flag results and callback mutations only.
 * Assembly byte oracles: st00 801148F4..80114A30 and 80115330..8011547C.
 * Queries short circuit in order 622, own flag; signed entry+8 selects
 * 0/1. State 0 queries the box; 61C additionally tests 608 || 609 and
 * chooses the signed message from 61B; 614 masks signed yaw-200 by FFF
 * and compares against 400. State=1 is stored BEFORE the message call;
 * POST-message player+BD OR40, then EE90(27E,1), then POST-call obj+0 OR1.
 * State 1 tests busy word bit 08000000, sets own flag, clears POST-call
 * player+BD bit40 and calls EE90(27E,2), then marks POST-call obj flags.
 * Full RAM/scratchpad at every call and at return, including padding;
 * no model uses production record structs. Far-store controls synthetic.
 */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include <stdint.h>
void st00__St00_step_scene_flag_614_prompt(StgRec *,u8 *);
void st00__St00_step_scene_flag_61C_prompt(StgRec *,u8 *);
enum { K_QUERY, K_BOX, K_MESSAGE, K_SET, K_EVENT };
static FmImg saved,start,expected,actual,at_call[10];
static unsigned ncall,next,rec,entry,flagmask,box_result;
static struct Call { unsigned k; s32 a,b,result; } calls[10];
static void put16(u8 *p,u32 a,u16 v) { memcpy(p+a,&v,2); }
static void put32(u8 *p,u32 a,u32 v) { memcpy(p+a,&v,4); }
static u32 word(const u8 *p,u32 a) { u32 v;memcpy(&v,p+a,4);return v; }
static s16 half(const u8 *p,u32 a) { s16 v;memcpy(&v,p+a,2);return v; }
static s32 flag(unsigned id) {
    unsigned bit=id==0x622?0:(id==0x614||id==0x61C)?1:id==0x608?2:id==0x609?3:4;
    return flagmask&(1u<<bit)?-3:0;
}
static void change(u8 *p,unsigned k) {
    if(k==K_BOX) { p[entry+1]^=0x85; p[0xB526D]^=0xB3; put16(p,0xB5206,(u16)(half(p,0xB5206)+0x1000)); } /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    if(k==K_MESSAGE || k==K_SET) p[0xB526D]^=0xA5; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    if(k==K_EVENT) p[rec]^=0xA6;
}
static s32 expect(unsigned k,s32 a,s32 b,s32 result) {
    FT_CHECK(ncall<10); calls[ncall]=(struct Call){k,a,b,result}; fm_copy(&at_call[ncall++],&expected);
    change(expected.ram,k);return result;
}
static s32 observe(unsigned k,s32 a,s32 b) {
    s32 v;
    FT_CHECK(next<ncall);if(next>=ncall)return 0;
    FT_CHECK(calls[next].k==k && calls[next].a==a && calls[next].b==b);
    fm_save(&actual);FT_CHECK(fm_equal(&actual,&at_call[next])); v=calls[next++].result;
    change(ps1ram,k);return v;
}
static s32 query(u32 id) { return observe(K_QUERY,(s32)id,0); }
static s32 box(StgRec *p,u8 *e) {
    FT_CHECK((u8 *)p==ps1ram+rec && e==ps1ram+entry);
    return observe(K_BOX,0,0);
}
static long long generic(int k,long long a,long long b,long long c) {
    FT_CHECK(c==0);
    if(k==FTG_53A08)return observe(K_MESSAGE,(s32)a,(s32)b);
    if(k==FTG_DA8C)return observe(K_SET,(s32)a,(s32)b);
    FT_CHECK(k==FTG_EE90);return observe(K_EVENT,(s32)a,(s32)b);
}
static void model(unsigned which) {
    u8 *p=expected.ram;
    unsigned own=which?0x61C:0x614;
    s32 message;
    ncall=0;
    if(expect(K_QUERY,0x622,0,flag(0x622)))return;
    if(expect(K_QUERY,(s32)own,0,flag(own)))return;
    if((s8)p[entry+8]==0) {
        if(!expect(K_BOX,0,0,(s32)box_result))return;
        if(which && expect(K_QUERY,0x608,0,flag(0x608)) && expect(K_QUERY,0x609,0,flag(0x609)))return;
        p[entry+8]=1;
        if(which) message=expect(K_QUERY,0x61B,0,flag(0x61B))?(s8)p[entry+1]:(s8)p[entry+1]+1;
        else message=(((half(p,0xB5206)-0x200)&0xFFF)<0x400)?(s8)p[entry+1]:(s8)p[entry+1]+1;
        expect(K_MESSAGE,0,message,-17); p[0xB526D]|=0x40; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
        expect(K_EVENT,0x27E,1,0); p[rec]|=1;
    } else if((s8)p[entry+8]==1 && !(word(p,0x98A58)&0x08000000)) {
        expect(K_SET,(s32)own,0,0);p[0xB526D]&=0xBF; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
        expect(K_EVENT,0x27E,2,0);p[rec]|=1;
    }
}
static void run(unsigned which) {
    static const u8 states[]={0,1,2,0x7F,0x80,0xFF,0,1};
    static const u16 yaws[]={0x1FF,0x200,0x5FF,0x600,0xFFFF,0x8000,0x1200,0xF600};
    unsigned k,controls=0;
    fm_save(&saved);fm_pattern();fm_save(&start);
    ft_hook_Sce_flag_test=query;ft_gen_hook=generic;ft_hook_st00_entry_box=box;
    for(k=0;k<8192;k++) {
        fm_load(&start);rec=0x140000u+(k&1)*0x10004u;entry=0x160000u;
        flagmask=(k/8)%32;box_result=(k/2048)&1;
        ps1ram[entry+8]=states[k%8];ps1ram[entry+1]=(u8)(k*73);ps1ram[rec]=(u8)(k*97);
        ps1ram[0xB526D]=(u8)(k*29);put16(ps1ram,0xB5206,yaws[(k/256)%8]);
        put32(ps1ram,0x98A58,0xF75391AFu|((k/4096)*0x08000000u));
        fm_save(&expected);model(which);next=0;
        if(which)st00__St00_step_scene_flag_61C_prompt((StgRec *)(ps1ram+rec),ps1ram+entry);
        else st00__St00_step_scene_flag_614_prompt((StgRec *)(ps1ram+rec),ps1ram+entry);
        FT_CHECK(next==ncall);fm_save(&actual);FT_CHECK(fm_cmp("st00 prompts","C",&expected,&actual)==0);
    }
    fm_copy(&at_call[0],&actual);FT_CHECK(fm_far_controls(&expected,&actual,&at_call[0],&controls)==2 && controls==2);
    ft_hook_Sce_flag_test=NULL;ft_gen_hook=NULL;ft_hook_st00_entry_box=NULL;
    fm_load(&saved);fm_save(&actual);FT_CHECK(fm_equal(&saved,&actual));
}
void functest_st00_St00_step_scene_flag_614_prompt(void) { run(0); }
void functest_st00_St00_step_scene_flag_61C_prompt(void) { run(1); }
