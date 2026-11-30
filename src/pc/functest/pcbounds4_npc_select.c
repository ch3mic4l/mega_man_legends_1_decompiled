/* DATA-OK: invented records and callback results only.
 * Literal shared oracle: 15 expected assembly streams, each 76 instructions;
 * normalized only relocations, branch targets and 0x40/0x80 player mask.
 * Repeated signed turn calls, unsigned negative arm shift, player handshake
 * word, three signed camera stores and post-call fresh yaw are all modeled.
 * Per-unit camera addresses and masks are listed in each entry below.
 * Full RAM/scratch per-call comparisons and exact entry restoration;
 * far-store controls are synthetic, production mutants recorded separately.
 */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
typedef s32 FtNpcSelect(StgRec *);
static unsigned camera_addr,player_mask;
enum { K_TURN, K_BEARING, K_CAMERA };
static FmImg saved,start,expected,actual,at_call[4];
static unsigned rec,ncall,next,turn_count;
static s32 first,second,bearing_value;
static struct Call { unsigned k; s32 a,b,c,result; } calls[4];
static void put16(u8 *p,u32 a,u16 v) { memcpy(p+a,&v,2); }
static void put32(u8 *p,u32 a,u32 v) { memcpy(p+a,&v,4); }
static s16 half(const u8 *p,u32 a) { s16 v;memcpy(&v,p+a,2);return v; }
static u32 word(const u8 *p,u32 a) { u32 v;memcpy(&v,p+a,4);return v; }
static void change(u8 *p,unsigned k) {
    if(k==K_TURN) { put16(p,rec+0x56,(u16)(half(p,rec+0x56)+0x4811)); p[0xB51B0]^=0xA7; p[0xB526D]^=0x91; put16(p,rec+0x182,(u16)(half(p,rec+0x182)^0xC83D)); } /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    if(k==K_BEARING) { put32(p,(camera_addr+4),word(p,(camera_addr+4))^0x23817AB1u); }
    if(k==K_CAMERA) p[0x1E0001]^=0xD5; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
}
static s32 expect(unsigned k,s32 a,s32 b,s32 c,s32 result) {
    FT_CHECK(ncall<4);calls[ncall]=(struct Call){k,a,b,c,result};fm_copy(&at_call[ncall++],&expected);change(expected.ram,k);return result;
}
static s32 observe(unsigned k,s32 a,s32 b,s32 c) {
    s32 v;FT_CHECK(next<ncall);if(next>=ncall)return 0;
    FT_CHECK(calls[next].k==k && calls[next].a==a && calls[next].b==b && calls[next].c==c);
    fm_save(&actual);FT_CHECK(fm_equal(&actual,&at_call[next]));v=calls[next++].result;change(ps1ram,k);return v;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 yaw,s32 lim) {
    FT_CHECK((u8 *)a==ps1ram+rec+0x14 && (u8 *)b==ps1ram+0xB51C4);turn_count++;
    return observe(K_TURN,yaw,lim,0);
}
static s32 bearing(SVECTOR *a,SVECTOR *b) {
    FT_CHECK((u8 *)a==ps1ram+0xB51C4 && (u8 *)b==ps1ram+rec+0x14);return observe(K_BEARING,0,0,0);
}
static void camera(s32 *p,s32 dist,s32 yaw,s32 pitch) {
    FT_CHECK((u8 *)p==ps1ram+camera_addr);observe(K_CAMERA,dist,yaw,pitch);
}
static s32 model(void) {
    u8 *p=expected.ram;s32 sign,value;
    ncall=0;
    if(word(p,0xB5334)!=((1u << 31)|rec))return 0;
    sign=(s16)expect(K_TURN,half(p,rec+0x56),0x800,0,first);
    value=(s16)expect(K_TURN,half(p,rec+0x56),0x800,0,second);
    put16(p,rec+0x64,(u16)(sign<0?((u32)-value>>3):((u32)(value>>3))));
    put32(p,0xB5334,0);p[0xB51B0]&=0xFD;p[0xB526D]|=player_mask; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    put32(p,camera_addr,(u32)(s32)half(p,rec+0x180));
    put32(p,(camera_addr+4),(u32)(half(p,rec+0x182)-0x20));
    put32(p,(camera_addr+8),(u32)(s32)half(p,rec+0x184));
    expect(K_BEARING,0,0,0,bearing_value);
    expect(K_CAMERA,0x100,(s32)((u32)bearing_value+0x800), (s32)word(p,0xA396C),0);
    return 1;
}
static void run(FtNpcSelect *subject,unsigned cam,unsigned mask) {
    camera_addr=cam;player_mask=mask;
    unsigned k,controls=0; s32 result;
    fm_save(&saved);fm_pattern();fm_save(&start);
    ft_hook_Bearing_step_yaw=turn;ft_hook_Bearing_between_svec=bearing;ft_hook_camera_hold=camera;
    for(k=0;k<4096;k++) {
        fm_load(&start);rec=0x140000+(k&1)*0x10004;
        put32(ps1ram,0xB5334,((1u << 31)|rec)^((k%4)==0?0x20000000u:0));
        first=(s32)(0x5A000000u|(u16)(k*337));second=(s32)(0xC1000000u|(u16)(k*131));
        bearing_value=(s32)(0xD31298B1u+k*777u);
        put16(ps1ram,rec+0x56,(u16)(k*97));put16(ps1ram,rec+0x180,(u16)(k*191));
        put16(ps1ram,rec+0x182,(u16)(k*11));put16(ps1ram,rec+0x184,(u16)(k*29));
        ps1ram[0xB51B0]=(u8)(k*71);ps1ram[0xB526D]=(u8)(k*109);
        fm_save(&expected);result=model();next=turn_count=0;
        FT_CHECK(subject((StgRec *)(ps1ram+rec))==result);
        FT_CHECK(next==ncall && turn_count==(result?2u:0u));fm_save(&actual);FT_CHECK(fm_cmp("NPC selection","C",&expected,&actual)==0);
    }
    fm_copy(&at_call[0],&actual);FT_CHECK(fm_far_controls(&expected,&actual,&at_call[0],&controls)==2 && controls==2);
    ft_hook_Bearing_step_yaw=NULL;ft_hook_Bearing_between_svec=NULL;ft_hook_camera_hold=NULL;
    fm_load(&saved);fm_save(&actual);FT_CHECK(fm_equal(&saved,&actual));
}

s32 st06__Stg_talk_npc_wait_select(StgRec *);
static s32 call_st06_Stg_talk_npc_wait_select(StgRec *r) {return st06__Stg_talk_npc_wait_select((StgRec *)r);}
void functest_st06_Stg_talk_npc_wait_select(void) {run(call_st06_Stg_talk_npc_wait_select, 0x12ba10, 0x40);}

s32 st06__Stg_talk_npc_wait_select_b(StgRec *);
static s32 call_st06_Stg_talk_npc_wait_select_b(StgRec *r) {return st06__Stg_talk_npc_wait_select_b((StgRec *)r);}
void functest_st06_Stg_talk_npc_wait_select_b(void) {run(call_st06_Stg_talk_npc_wait_select_b, 0x12ba20, 0x40);}

s32 st06__St06_talk_npc_14_wait_select(StgRec *);
static s32 call_st06_St06_talk_npc_14_wait_select(StgRec *r) {return st06__St06_talk_npc_14_wait_select((StgRec *)r);}
void functest_st06_St06_talk_npc_14_wait_select(void) {run(call_st06_St06_talk_npc_14_wait_select, 0x12ba40, 0x80);}

s32 st06__Stg_talk_npc_wait_select_c(StgRec *);
static s32 call_st06_Stg_talk_npc_wait_select_c(StgRec *r) {return st06__Stg_talk_npc_wait_select_c((StgRec *)r);}
void functest_st06_Stg_talk_npc_wait_select_c(void) {run(call_st06_Stg_talk_npc_wait_select_c, 0x12ba60, 0x40);}

s32 st06__St06_talk_npc_13_wait_select(StgRec *);
static s32 call_st06_St06_talk_npc_13_wait_select(StgRec *r) {return st06__St06_talk_npc_13_wait_select((StgRec *)r);}
void functest_st06_St06_talk_npc_13_wait_select(void) {run(call_st06_St06_talk_npc_13_wait_select, 0x12ba78, 0x80);}

s32 st08__Stg_talk_npc_wait_select(StgRec *);
static s32 call_st08_Stg_talk_npc_wait_select(StgRec *r) {return st08__Stg_talk_npc_wait_select((StgRec *)r);}
void functest_st08_Stg_talk_npc_wait_select(void) {run(call_st08_Stg_talk_npc_wait_select, 0x118518, 0x40);}

s32 st0a__Stg_talk_npc_wait_select(StgRec *);
static s32 call_st0a_Stg_talk_npc_wait_select(StgRec *r) {return st0a__Stg_talk_npc_wait_select((StgRec *)r);}
void functest_st0a_Stg_talk_npc_wait_select(void) {run(call_st0a_Stg_talk_npc_wait_select, 0x11b608, 0x40);}

s32 st0c__Stg_talk_npc_wait_select(StgRec *);
static s32 call_st0c_Stg_talk_npc_wait_select(StgRec *r) {return st0c__Stg_talk_npc_wait_select((StgRec *)r);}
void functest_st0c_Stg_talk_npc_wait_select(void) {run(call_st0c_Stg_talk_npc_wait_select, 0x1129b0, 0x40);}

s32 st0f__Stg_talk_npc_wait_select(StgRec *);
static s32 call_st0f_Stg_talk_npc_wait_select(StgRec *r) {return st0f__Stg_talk_npc_wait_select((StgRec *)r);}
void functest_st0f_Stg_talk_npc_wait_select(void) {run(call_st0f_Stg_talk_npc_wait_select, 0x1061a0, 0x40);}

s32 st0f__Stg_talk_npc_wait_select_b(StgRec *);
static s32 call_st0f_Stg_talk_npc_wait_select_b(StgRec *r) {return st0f__Stg_talk_npc_wait_select_b((StgRec *)r);}
void functest_st0f_Stg_talk_npc_wait_select_b(void) {run(call_st0f_Stg_talk_npc_wait_select_b, 0x1061b0, 0x40);}

s32 st10__Stg_talk_npc_wait_select(u8 *);
static s32 call_st10_Stg_talk_npc_wait_select(StgRec *r) {return st10__Stg_talk_npc_wait_select((u8 *)r);}
void functest_st10_Stg_talk_npc_wait_select(void) {run(call_st10_Stg_talk_npc_wait_select, 0x114a94, 0x40);}

s32 st11__Stg_talk_npc_wait_select(StgRec *);
static s32 call_st11_Stg_talk_npc_wait_select(StgRec *r) {return st11__Stg_talk_npc_wait_select((StgRec *)r);}
void functest_st11_Stg_talk_npc_wait_select(void) {run(call_st11_Stg_talk_npc_wait_select, 0x10e274, 0x40);}

s32 st12__Stg_talk_npc_wait_select(u8 *);
static s32 call_st12_Stg_talk_npc_wait_select(StgRec *r) {return st12__Stg_talk_npc_wait_select((u8 *)r);}
void functest_st12_Stg_talk_npc_wait_select(void) {run(call_st12_Stg_talk_npc_wait_select, 0x10e55c, 0x40);}

s32 st1b__Stg_talk_npc_wait_select(StgRec *);
static s32 call_st1b_Stg_talk_npc_wait_select(StgRec *r) {return st1b__Stg_talk_npc_wait_select((StgRec *)r);}
void functest_st1b_Stg_talk_npc_wait_select(void) {run(call_st1b_Stg_talk_npc_wait_select, 0x113e64, 0x40);}

s32 st1b__Stg_talk_npc_wait_select_b(StgRec *);
static s32 call_st1b_Stg_talk_npc_wait_select_b(StgRec *r) {return st1b__Stg_talk_npc_wait_select_b((StgRec *)r);}
void functest_st1b_Stg_talk_npc_wait_select_b(void) {run(call_st1b_Stg_talk_npc_wait_select_b, 0x113e74, 0x40);}
