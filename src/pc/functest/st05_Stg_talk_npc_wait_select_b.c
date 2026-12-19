/* DATA-OK: invented records and callback effects, no game data.
 * Oracle: st05 801171D0..801172FC, instruction-order byte model.
 * The selected address comparison is exact. Two distinct signed-halfword
 * turn results select a repeated call, reload yaw, and compute f64 with
 * logical negated shift or arithmetic shift. After the second call: clear
 * player+184, clear f00 bit 1, set fBD bit 6; reload object+180/182/184
 * into three camera words. Bearing does not mutate pitch: C argument evaluation order is unspecified.
 * Every call and return compares full RAM/scratch. Far-store controls are
 * synthetic-only. Varied halfword patterns and both branch signs run.
 */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
s32 st05__Stg_talk_npc_wait_select_b(StgRec *);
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
    if(k==K_BEARING) { put32(p,0x137F6C,word(p,0x137F6C)^0x23817AB1u); }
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
    FT_CHECK((u8 *)p==ps1ram+0x137F68);observe(K_CAMERA,dist,yaw,pitch);
}
static s32 model(void) {
    u8 *p=expected.ram;s32 sign,value;
    ncall=0;
    if(word(p,0xB5334)!=((1u << 31)|rec))return 0;
    sign=(s16)expect(K_TURN,half(p,rec+0x56),0x800,0,first);
    value=(s16)expect(K_TURN,half(p,rec+0x56),0x800,0,second);
    put16(p,rec+0x64,(u16)(sign<0?((u32)-value>>3):((u32)(value>>3))));
    put32(p,0xB5334,0);p[0xB51B0]&=0xFD;p[0xB526D]|=0x40; /* PS1-layout: absolute RAM offsets in the asm oracle or invented callback stores. */
    put32(p,0x137F68,(u32)(s32)half(p,rec+0x180));
    put32(p,0x137F6C,(u32)(half(p,rec+0x182)-0x20));
    put32(p,0x137F70,(u32)(s32)half(p,rec+0x184));
    expect(K_BEARING,0,0,0,bearing_value);
    expect(K_CAMERA,0x100,(s32)((u32)bearing_value+0x800), (s32)word(p,0xA396C),0);
    return 1;
}
void functest_st05_Stg_talk_npc_wait_select_b(void) {
    unsigned k,controls=0; s32 result;
    fm_save(&saved);fm_pattern();fm_save(&start);
    ft_hook_Bearing_step_yaw=turn;ft_hook_Bearing_between_svec=bearing;ft_hook_camera_hold=camera;
    for(k=0;k<16384;k++) {
        fm_load(&start);rec=0x140000+(k&1)*0x10004;
        put32(ps1ram,0xB5334,((1u << 31)|rec)^((k%4)==0?0x20000000u:0));
        first=(s32)(0x5A000000u|(u16)(k*337));second=(s32)(0xC1000000u|(u16)(k*131));
        bearing_value=(s32)(0xD31298B1u+k*777u);
        put16(ps1ram,rec+0x56,(u16)(k*97));put16(ps1ram,rec+0x180,(u16)(k*191));
        put16(ps1ram,rec+0x182,(u16)(k*11));put16(ps1ram,rec+0x184,(u16)(k*29));
        ps1ram[0xB51B0]=(u8)(k*71);ps1ram[0xB526D]=(u8)(k*109);
        fm_save(&expected);result=model();next=turn_count=0;
        FT_CHECK(st05__Stg_talk_npc_wait_select_b((StgRec *)(ps1ram+rec))==result);
        FT_CHECK(next==ncall && turn_count==(result?2u:0u));fm_save(&actual);FT_CHECK(fm_cmp("st05 talk","C",&expected,&actual)==0);
    }
    fm_copy(&at_call[0],&actual);FT_CHECK(fm_far_controls(&expected,&actual,&at_call[0],&controls)==2 && controls==2);
    ft_hook_Bearing_step_yaw=NULL;ft_hook_Bearing_between_svec=NULL;ft_hook_camera_hold=NULL;
    fm_load(&saved);fm_save(&actual);FT_CHECK(fm_equal(&saved,&actual));
}
