/* DATA-OK: synthetic records and callback values, independently modeled from the 256-byte asm.
 * Covers signed angle comparisons and byte neighborhoods; registration and sound callbacks
 * change fields whose later reads must stay after the calls. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0e__Stg_reset_cardon_spinning_object(StgRec *);
static u8 *object;
static u8 expected[sizeof(StgRec)];
static unsigned phase;
static s16 sound_heading;
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static long long register_object(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_F9C4 && (u8 *)(intptr_t)a==object && (u8 *)(intptr_t)b==object+3 && c==0);
    FT_CHECK(phase==0 && memcmp(object,expected,sizeof expected)==0);
    /* Registration may change adjacent bytes; the two byte clears must remain narrow. */
    object[8]^=0x65; expected[8]^=0x65;
    object[0xFA]^=0xA7; expected[0xFA]^=0xA7;
    phase=1; return 0;
}
static void sound(s16 id,void *pos) {
    FT_CHECK(phase==1 && id==0x107 && pos==object+0x14);
    expected[9]=0; expected[0xFB]=0;
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    put16(object+0x56,sound_heading); put16(expected+0x56,sound_heading);
    phase=2;
}
static s32 map_value(s32 n,s16 *pos) {
    FT_CHECK(phase==2 && n==1);
    FT_CHECK(pos[0]==(sound_heading==0?-0xB00:-0x1B00));
    FT_CHECK(pos[1]==-0x181 && pos[2]==(sound_heading==0?-0xD00:-0x1100));
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    phase=3; return -123;
}
static s32 spawn(s32 slot,s32 key) {
    FT_CHECK(phase==3 && slot==-123 && key==(sound_heading==0?0x30802:0x30702));
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    object[0xFC]^=0x3D; expected[0xFC]^=0x3D;
    phase=4; return 777;
}
void functest_st0e_Stg_reset_cardon_spinning_object(void) {
    static const s16 angles[]={-32768,-1,0,1,0xBFF,0xC00,0xC01,0xFFF,0x1000,32767};
    static const s16 speeds[]={-32768,-11,-10,-1,0,9,10,11,32767};
    static const s16 headings[]={0,1,-1};
    u8 saved[sizeof(StgRec)]; unsigned flag,a,v,h,i; s16 angle; u16 velocity; int calls;
    FtGenHook *oldgen=ft_gen_hook; FtSound *oldsound=ft_hook_Sound_queue_command_at;
    FtMapValue *oldmap=ft_hook_Map_tile_in_stage_rect; FtSwap *oldspawn=ft_hook_Stage_idx_swap_node;
    object=ps1ram+0x180000; memcpy(saved,object,sizeof saved);
    ft_gen_hook=register_object; ft_hook_Sound_queue_command_at=sound;
    ft_hook_Map_tile_in_stage_rect=map_value; ft_hook_Stage_idx_swap_node=spawn;
    for(flag=0;flag<256;flag++) for(a=0;a<10;a++) for(v=0;v<9;v++) for(h=0;h<3;h++) {
        for(i=0;i<sizeof expected;i++) expected[i]=(u8)(i*29+flag*17+v);
        put16(expected+0x54,angles[a]); put16(expected+0x4C,speeds[v]);
        put16(expected+0x56,headings[(h+1)%3]); expected[0xFB]=flag;
        memcpy(object,expected,sizeof expected); angle=angles[a];
        if(angle!=0xC00) {
            velocity=(u16)(speeds[v]-10); put16(expected+0x4C,velocity);
            angle=(u16)((u16)angle+velocity)%4096; put16(expected+0x54,angle);
        }
        calls=angle<0xC00;
        if(calls) { put16(expected+0x54,0); expected[3]=8; }
        sound_heading=headings[h]; phase=0; st0e__Stg_reset_cardon_spinning_object((StgRec *)object);
        FT_CHECK(phase==(calls?4u:0u) && memcmp(object,expected,sizeof expected)==0);
    }
    ft_gen_hook=oldgen; ft_hook_Sound_queue_command_at=oldsound;
    ft_hook_Map_tile_in_stage_rect=oldmap; ft_hook_Stage_idx_swap_node=oldspawn;
    memcpy(object,saved,sizeof saved);
}
