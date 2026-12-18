/* DATA-OK: invented records, player bytes and callback mutations.
 * Literal oracle: expected st0e 8010A798..8010AA38, all 169 instructions;
 * st13 80106408 and st14 801028D8 have identical normalized instructions.
 * Signed stage byte E/14 or halfword stage+area 13 selects the first arm.
 * Add signed byte +E to halfword +3A and player +43A, then shift the
 * latter sum into +42C. Other arms use the same player addresses under
 * separate names. Compare signed +3A against word +2C, or absolute
 * difference against 460. Calls snapshot full RAM and scratchpad, then
 * mutate every subsequently reloaded field, including the player's BD.
 * Whole-image comparisons reject stray writes; synthetic far controls
 * exercise only the oracle. Entry RAM and scratchpad are restored exactly.
 */
#include "fullmem.h"
#include <stdint.h>
#include "wraps.h"
#include "ovl/stgrec.h"

void st0e__Stg_lift_carry_player(StgRec *);
void st13__Stg_lift_carry_player(StgRec *);
void st14__Stg_lift_carry_player(StgRec *);
enum { PLAYER=0xB51B0, STAGE=0xC1B60, K_RELEASE, K_SOUND };
static FmImg saved, base, want, got, calls[2];
static unsigned rec, ncall, seen, kinds[2], mutate;
static u16 g16(const u8 *p,unsigned a) { u16 v;memcpy(&v,p+a,2);return v; }
static u32 g32(const u8 *p,unsigned a) { u32 v;memcpy(&v,p+a,4);return v; }
static void p16(u8 *p,unsigned a,u16 v) { memcpy(p+a,&v,2); }
static void p32(u8 *p,unsigned a,u32 v) { memcpy(p+a,&v,4); }
static void change(u8 *p,unsigned k) {
    if(!mutate)return;
    if(k==K_RELEASE) {
        p[PLAYER+0xBD]^=0xA5; p[rec+5]^=0xF0;
        p32(p,rec+0x2C,g32(p,rec+0x2C)^0x1234);
        p16(p,rec+0x3A,g16(p,rec+0x3A)^0x5678);
    } else p[rec+0xB]^=1;
}
static void plan(unsigned k) {
    FT_CHECK(ncall<2); kinds[ncall]=k; fm_copy(&calls[ncall++],&want);
    change(want.ram,k);
}
static void observe(unsigned k) {
    FT_CHECK(seen<ncall);
    if(seen>=ncall)return;
    FT_CHECK(kinds[seen]==k); fm_save(&got); FT_CHECK(fm_equal(&got,&calls[seen++]));
    change(ps1ram,k);
}
static long long generic(int k,long long a,long long b,long long c) {
    FT_CHECK(k==FTG_42314 && (u8 *)(uintptr_t)a==ps1ram+PLAYER && b==0 && c==0);
    observe(K_RELEASE);return 0;
}
static void sound(s16 id,void *pos) {
    FT_CHECK(id==0x177 && (u8 *)pos==ps1ram+rec+0x38);observe(K_SOUND);
}
static void add_positions(u8 *p) {
    s32 step=(s8)p[rec+0xE];
    u32 sum=(u32)g16(p,PLAYER+0x43A)+(u32)step;
    p16(p,rec+0x3A,(u16)(g16(p,rec+0x3A)+step));
    p16(p,PLAYER+0x43A,(u16)sum);p32(p,PLAYER+0x42C,sum<<16);
}
static void model(void) {
    u8 *p=want.ram;
    int first=(s8)p[STAGE]==0xE || (s8)p[STAGE]==0x14 || g16(p,STAGE)==0x13;
    int low=(p[rec+5]&0xF0)==0;
    s32 d;
    ncall=0;
    if(first || low || (s16)g16(p,PLAYER+0x56)==0x7FF)add_positions(p);
    if(first || low) {
        if((s16)g16(p,rec+0x3A)<(s32)g32(p,rec+0x2C))return;
    } else {
        /* Test limits keep the signed sub/absolute value defined in C. */
        d=(s16)g16(p,rec+0x3A)-(s32)g32(p,rec+0x2C);
        if((d<0?-d:d)<0x460)return;
    }
    plan(K_RELEASE);
    if(first) {
        p[PLAYER+0xBD]&=0xBF;p16(p,rec+0x3A,(u16)g32(p,rec+0x2C));
        p[rec+9]=0;p[rec+0xA]=0;plan(K_SOUND);
    } else {
        p[rec+9]=0;p[PLAYER+0xBD]&=0xBF;p[rec+0xA]=0;
        if(!low)p16(p,0xC1CAA,g16(p,rec+0x3A));
        p[rec+5]=(p[rec+5]&0xF0)|1;plan(K_SOUND);
        if(low)p16(p,p[rec+0xB]?0xC1CA8:0xC1CA6,0);
    }
}
static void fixture(void (*step)(StgRec *)) {
    static const u16 stages[]={0x000E,0xAB14,0x0013,0x0113,0x0005,0x80FF};
    static const u16 ys[]={0,0x7FFF,0x8000,0xFFFF,0x45F,0x460,0x461};
    static const s32 limits[]={-32768,-1120,-1,0,1120,32767};
    static const u8 increments[]={0,1,0x7F,0x80,0xFF};
    unsigned st,y,t,inc,hi,heading,count=0,controls=0;
    fm_save(&saved);fm_pattern();fm_save(&base);
    ft_gen_hook=generic;ft_hook_Sound_queue_command_at=sound;
    for(mutate=0;mutate<2;mutate++)for(st=0;st<6;st++)for(y=0;y<7;y++)
    for(t=0;t<6;t++)for(inc=0;inc<5;inc++)for(hi=0;hi<2;hi++)for(heading=0;heading<2;heading++) {
        fm_load(&base);rec=0x140000+(count&1)*0x10004;
        p16(ps1ram,STAGE,stages[st]);p16(ps1ram,rec+0x3A,ys[y]);
        p32(ps1ram,rec+0x2C,(u32)limits[t]);ps1ram[rec+0xE]=increments[inc];
        ps1ram[rec+5]=(u8)(hi*0xE0+7);ps1ram[rec+0xB]=(u8)(count&1);
        p16(ps1ram,PLAYER+0x56,heading?0x7FF:0x800);
        p16(ps1ram,PLAYER+0x43A,(u16)(0xFFF0+count*137));
        fm_save(&want);model();seen=0;step((StgRec *)(ps1ram+rec));
        FT_CHECK(seen==ncall);fm_save(&got);FT_CHECK(fm_equal(&want,&got));count++;
    }
    FT_CHECK(count==10080);fm_copy(&calls[0],&got);
    FT_CHECK(fm_far_controls(&want,&got,&calls[0],&controls)==2 && controls==2);
    ft_gen_hook=NULL;ft_hook_Sound_queue_command_at=NULL;
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
    (void)fm_cmp;
}
void functest_st0e_Stg_lift_carry_player(void) {fixture(st0e__Stg_lift_carry_player);}
void functest_st13_Stg_lift_carry_player(void) {fixture(st13__Stg_lift_carry_player);}
void functest_st14_Stg_lift_carry_player(void) {fixture(st14__Stg_lift_carry_player);}
