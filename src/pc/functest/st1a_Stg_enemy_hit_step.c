/* DATA-OK: synthetic descriptors, damage flags, life and bearing results.
 * Asm FB10 gates low-24 damage and mask 38000000, updates +35A and life,
 * clamps the signed halfword, tests limit/life, selects sound/flags, then
 * normalizes the bearing word. Snapshots cover both calls and all stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <string.h>
extern u32 D_80098844;
s32 st1a__Stg_enemy_hit_step(StgRec *);
#define REC 0x140000u
#define TABLE 0x142000u
#define DESC 0x144000u
static u8 expected[sizeof(StgRec)];
static unsigned calls, terminal;
static s32 bearing_result,after_sound;
static void half(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static s32 bearing(void *pos, u8 *sub, s16 angle, s32 zero) {
    s16 heading; memcpy(&heading, expected + 0x56, 2);
    FT_CHECK(pos == ps1ram + REC + 0x14 && sub == ps1ram + REC + 0x370);
    FT_CHECK(angle == heading && zero == 0 && calls++ == 0); snapshot(); return bearing_result;
}
static void sound(s16 id, void *pos) {
    word(0x354, (u32)bearing_result); half(0x15E, 0x7FFF);
    if (terminal) half(0x35A, 0);
    FT_CHECK(id == (terminal ? 0xA2 : 0xA0) && pos == ps1ram + REC + 0x14 && calls++ == 1); snapshot();
    /* The tail reloads the bearing word after the sound callee returns. */
    word(0x354,(u32)after_sound);memcpy(ps1ram+REC+0x354,expected+0x354,4);
}
void functest_st1a_Stg_enemy_hit_step(void) {
    static const u32 base_flags[] = {0,1,0x08000000,0x08000001,0x10000002,0x200000FF,((1u << 31) | 1u),0x38FFFFFF};
    static const u16 accs[] = {0,1,254,255,65535};
    static const u16 lives[] = {0,1,2,32767,32768,65535};
    static const u8 limits[] = {0,1,255};
    static const s32 turns[] = {0,0xFFF,0xFFFF,0x10000,-1,-1792};
    u32 flags[37];
    u8 saved[sizeof(expected)], table_saved[1024], desc_saved[64], table[1024], desc[64];
    u32 old_table = D_80098844, ptr = PS1_A(ps1ram + DESC), fallback = PS1_A(ps1ram + DESC + 32);
    unsigned f,a,l,lim,t,i;
    memcpy(saved,ps1ram+REC,sizeof(saved)); memcpy(table_saved,ps1ram+TABLE,1024); memcpy(desc_saved,ps1ram+DESC,64);
    memcpy(flags,base_flags,sizeof(base_flags));
    for(i=0;i<24;i++) flags[8+i]=0x08000000u|(1u<<i);
    for(i=0;i<5;i++) flags[32+i]=(1u<<(i<3?24+i:i==3?30:31))|1u;
    for(i=0;i<256;i++) memcpy(table+i*4,&ptr,4);
    memset(desc,0xA5,sizeof(desc)); memcpy(ps1ram+TABLE,table,1024); D_80098844=PS1_A(ps1ram+TABLE);
    ft_hook_Bearing_turn_quadrant=bearing; ft_hook_Sound_queue_command_at=sound;
    for(f=0;f<sizeof(flags)/sizeof(flags[0]);f++) for(a=0;a<5;a++) for(l=0;l<6;l++) for(lim=0;lim<3;lim++) for(t=0;t<6;t++) {
        /* Damage is the word modulo 2^24; the high bits are triggers. */
        u32 step=flags[f] % (1u << 24); int active=step && (flags[f]&0x38000000); s32 result;
        u16 life=(u16)(lives[l]-step),acc=(u16)(accs[a]+step),subflags;
        if(life&0x8000) life=0;
        for(i=0;i<sizeof(expected);i++) expected[i]=(u8)(i*37+f+a+l);
        expected[2]=(u8)(t==0?0:t==1?255:127); word(0x368,flags[f]); half(0x35A,accs[a]); half(0x6E,lives[l]);
        /* Only the selected type reaches the primary descriptor. Other rows
         * have the complementary limit, exposing a wrong table index. */
        for(i=0;i<256;i++) {u32 entry=i==expected[2]?ptr:fallback;memcpy(table+i*4,&entry,4);}
        memcpy(ps1ram+TABLE,table,1024);desc[32+9]=(u8)(limits[lim]^0xFF);
        desc[9]=limits[lim]; memcpy(ps1ram+DESC,desc,64); memcpy(ps1ram+REC,expected,sizeof(expected));
        calls=0; bearing_result=turns[t]; after_sound=turns[(f+a+l+lim+t)%6]; terminal=acc>limits[lim] || life==0;
        if(active) { half(0x35A,acc); half(0xB2,lives[l]); half(0x6E,life); }
        result=st1a__Stg_enemy_hit_step((StgRec *)(ps1ram+REC));
        if(active) {
            memcpy(&subflags,expected+0x348,2);
            if(terminal) half(0x348,subflags|(((u32)after_sound&0xFFFF0000)?0x10:8));
            word(0x354,((u32)after_sound+(((u32)after_sound&0xFFFF0000)?0x800:0))&0xFFFF);
        }
        FT_CHECK(result==(active?(terminal?-1:1):0)); FT_CHECK(calls==(active?2u:0u)); snapshot();
        FT_CHECK(memcmp(ps1ram+TABLE,table,1024)==0 && memcmp(ps1ram+DESC,desc,64)==0);
        FT_CHECK(D_80098844==PS1_A(ps1ram+TABLE));
    }
    ft_hook_Bearing_turn_quadrant=NULL; ft_hook_Sound_queue_command_at=NULL; D_80098844=old_table;
    memcpy(ps1ram+REC,saved,sizeof(saved)); memcpy(ps1ram+TABLE,table_saved,1024); memcpy(ps1ram+DESC,desc_saved,64);
}
