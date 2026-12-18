/* DATA-OK: invented records. Oracle: st06 0x80111DF0, 184 B.
 * sh old HP; low-24-bit damage gated by 0x18000000; sh new HP before
 * sound; reload signed HP and flags after sound; then the death stores. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdlib.h>
#include <string.h>
s32 st06__St06_apply_hit_damage_mode_3(StgRec *);
#define OBJ 0x1c0000u
static u8 *want;
static unsigned calls, mutation;
static u16 half(const u8 *p,unsigned o) { u16 v;memcpy(&v,p+o,2);return v; }
static void put16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void put32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static void mutate(u8 *p) {
    if(mutation) {
        put16(p,OBJ+0x6e,mutation==1?1:0xffff);
        put16(p,OBJ+0x32c,mutation==1?0x8002:0x1232);
        put16(p,OBJ+0x14,0x5aa5);
        p[OBJ+8]=0x81;p[OBJ+9]=0x82;p[OBJ+10]=0x83;p[OBJ+11]=0x84;
    }
}
static void sound(s32 id,void *pos) {
    FT_CHECK(id==0xa0);FT_CHECK(pos==ps1ram+OBJ+0x14);
    FT_CHECK(calls++==0);FT_CHECK(!memcmp(ps1ram,want,PS1_RAM_SIZE));
    mutate(ps1ram);mutate(want);
}
void functest_st06_St06_apply_hit_damage_mode_3(void) {
    static const u16 health[]={0,1,2,0x7fff,0x8000,0xfffe,0xffff,0x1234};
    static const u32 amounts[]={0,1,2,0x7fff,0xffff,0x10000,0x800000,((1u<<24)-1)};
    static const u32 masks[]={0,0x08000000,0x10000000,0x18000000,(1u<<31),0x98000000};
    static const u16 flags[]={0,2,4,6,0x7fff,0x8000,0xffff,0x1234};
    u8 *saved=malloc(PS1_RAM_SIZE);
    FtSoundWord *old=ft_hook_Sound_queue_command_at_word;
    unsigned h,a,m,f,i,expected;u32 hit;
    want=malloc(PS1_RAM_SIZE);FT_CHECK(saved&&want);
    if(!saved||!want){free(saved);free(want);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_hook_Sound_queue_command_at_word=sound;
    for(h=0;h<8;h++) for(a=0;a<8;a++) for(m=0;m<6;m++)
    for(f=0;f<8;f++) for(mutation=0;mutation<3;mutation++) {
        for(i=OBJ;i<OBJ+0x600;i++)ps1ram[i]=(u8)(i*37+f);
        hit=masks[m]|amounts[a];put32(ps1ram,OBJ+0x340,hit);
        put16(ps1ram,OBJ+0x6e,health[h]);put16(ps1ram,OBJ+0x32c,flags[f]);
        memcpy(want,ps1ram,PS1_RAM_SIZE);calls=0;
        put16(want,OBJ+0xb2,health[h]);
        expected=amounts[a]!=0&&(masks[m]&0x18000000)!=0;
        if(expected){put16(want,OBJ+0x15e,0x7fff);put16(want,OBJ+0x6e,(u16)(health[h]-amounts[a]));}
        /* The sound observer checks this intermediate snapshot and applies its
         * controlled mutation. Finish the independent branch oracle afterward. */
        FT_CHECK(st06__St06_apply_hit_damage_mode_3((StgRec *)(ps1ram+OBJ))==1);
        if((s16)half(want,OBJ+0x6e)<=0) {
            put16(want,OBJ+0x32c,(half(want,OBJ+0x32c)&0xfffd)|4);
            want[OBJ+9]=3;put16(want,OBJ+10,0);want[OBJ+12]|=4;
        }
        FT_CHECK(calls==expected);FT_CHECK(!memcmp(ps1ram,want,PS1_RAM_SIZE));
    }
    FT_CHECK(ft_hook_Sound_queue_command_at_word==sound);
    ft_hook_Sound_queue_command_at_word=old;memcpy(ps1ram,saved,PS1_RAM_SIZE);
    free(want);free(saved);want=NULL;
}
