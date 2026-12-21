/* DATA-OK: synthetic effect/object records. Model of 800433FC..800434EC:
 * latch the selector, lookup, clear object word, clear signed near mask,
 * initialize effect fields, copy the selected eight bytes twice, update, sound.
 * The clear hook changes the selector/state; the update changes the position.
 * Equal source/destination positions and overlapping records are included. */
#include "fullmem.h"
#include "wraps.h"
void Weapon_kick_init(u8 *);
void __real_Weapon_kick_queue_contact(u8 *);
static FmImg saved,want,got,control;
static u32 rec,obj;
static unsigned at;
static u8 selector,state;
static int active;
static void w32(u8 *p,u32 a,u32 v) {memcpy(p+a,&v,4);}
static void check(unsigned n) {FT_CHECK(at++==n);fm_save(&got);FT_CHECK(fm_equal(&want,&got));}
static u8 *lookup(s32 id) {FT_CHECK(id==217);check(0);return ps1ram+obj;}
static long long clear_mask(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_NEARCLEAR && a==(s8)ps1ram[rec+13] && b==0 && c==0);
    w32(want.ram,obj+0x198,0);check(1);
    ps1ram[rec+14]=want.ram[rec+14]=selector;ps1ram[rec+8]=want.ram[rec+8]=state;return 0;
}
void Weapon_kick_queue_contact(u8 *p) {
    u8 temp[8];if(!active) {__real_Weapon_kick_queue_contact(p);return;}
    FT_CHECK(p==ps1ram+rec);want.ram[rec+11]=11;
    w32(want.ram,rec+0xC4,0);w32(want.ram,rec+0xC8,0);w32(want.ram,rec+0x78,0);want.ram[rec+8]=(u8)(state+1);
    memcpy(temp,want.ram+obj+(selector?0x400:0x418),8);memcpy(want.ram+rec+0x2C,temp,8);memcpy(want.ram+rec+0x14,temp,8);check(2);
    w32(ps1ram,rec+0x14,0x87654321);w32(want.ram,rec+0x14,0x87654321);
}
static void sound(s16 id,void *p) {FT_CHECK(id==150 && p==ps1ram+rec+0x14);check(3);}
void functest_Weapon_kick_init(void) {
    unsigned layout,v,killed=0;fm_save(&saved);fm_pattern();rec=0x150000;
    for(layout=0;layout<4;++layout)for(v=0;v<256;++v) {
        u16 side=(u16)(0xA500|v);
        obj=layout==0?0x152000:layout==1?rec:layout==2?rec-0x3D4:rec-0x3EC;
        memcpy(ps1ram+rec+0x1A,&side,2);ps1ram[rec+12]=217;ps1ram[rec+13]=(u8)v;
        state=(u8)v;selector=(u8)(255-v);at=0;fm_save(&want);want.ram[rec+14]=(u8)side;
        active=1;ft_hook_Nearobj_lookup_id=lookup;ft_gen_hook=clear_mask;ft_hook_Sound_queue_command_at=sound;
        Weapon_kick_init(ps1ram+rec);active=0;ft_hook_Nearobj_lookup_id=NULL;ft_gen_hook=NULL;ft_hook_Sound_queue_command_at=NULL;
        FT_CHECK(at==4);fm_save(&got);FT_CHECK(fm_equal(&want,&got));
        /* No-state-increment mutant preserves the hook's state byte. */
        fm_copy(&control,&want);control.ram[rec+8]=state;killed+=!fm_equal(&want,&control);
    }
    FT_CHECK(killed==1024);fm_copy(&control,&got);
    {unsigned runs=0;FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2);}
    FT_CHECK(fm_cmp("Weapon_kick_init","C",&want,&got)==0);fm_load(&saved);
}
