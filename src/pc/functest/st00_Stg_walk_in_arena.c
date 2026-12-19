/* DATA-OK: synthetic records and asm-derived branch and boundary expectations. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st00__Stg_walk_in_arena(StgRec *rec);
_Static_assert(FT_SAME_TYPE(st00__Stg_walk_in_arena, StgFn), "stage handler signature");
static u8 *record;
static int moves, probes, heights, sounds, bearings;
static s32 angle;
static void move_hook(u8 *p, s32 a, s32 b, s32 c) { FT_CHECK(p == record && a == 0x100 && b == 0 && c == 0); moves++; }
static s32 probe_hook(u8 *p) { FT_CHECK(p == record); probes++; return 0; }
static s32 height_hook(u8 *p) { FT_CHECK(p == record); heights++; return -123; }
static void sound_hook(s16 id, void *p) { FT_CHECK(id == 0xC8 && p == record + 0x14); sounds++; }
static s32 bearing_hook(VECTOR *a, VECTOR *b) { FT_CHECK((u8 *)a == record + 0x1C && (u8 *)b == ps1ram + 0xB51CC); bearings++; return angle; }
static void put16(u8 *p, u16 x) { memcpy(p, &x, 2); }
static void put32(u8 *p, u32 x) { memcpy(p, &x, 4); }

void functest_st00_Stg_walk_in_arena(void) {
    /* Rectangle table halfwords: small [100,200), broad [0,400], patrol [40,360]. */
    static const int px[] = {100,199,200,-1,400,401,50,50,50,50,50};
    static const u32 distance[] = {0,0,0,0,0,0,0xC7FFF,0xC8000,0x200000,0x200001,0x200001};
    u8 saved[0x574], player[0x100], table[0x80], expected[0x574];
    u8 *pl = ps1ram + 0xB51B0, *tab = ps1ram + 0x11C0B4;
    int state, test, hit, sub, sound;
    record = ps1ram + 0x150000;
    memcpy(saved,record,sizeof(saved)); memcpy(player,pl,sizeof(player)); memcpy(table,tab,sizeof(table));
    put16(tab+0 /* PS1-layout */,100); put16(tab+2 /* PS1-layout */,100); put16(tab+4 /* PS1-layout */,100); put16(tab+6 /* PS1-layout */,100); /* PS1-layout: synthetic rectangle or player fields */
    put16(tab+12 /* PS1-layout */,40); put16(tab+14 /* PS1-layout */,40); put16(tab+16 /* PS1-layout */,320); put16(tab+18 /* PS1-layout */,320); /* PS1-layout: synthetic rectangle or player fields */
    put16(tab+0x78 /* PS1-layout */,0); put16(tab+0x7A /* PS1-layout */,0); put16(tab+0x7C /* PS1-layout */,400); put16(tab+0x7E /* PS1-layout */,400); /* PS1-layout: synthetic rectangle or player fields */
    ft_hook_Actor_move_by_heading=move_hook; ft_hook_Contact_move_actor=probe_hook; ft_hook_Record_height_probe=height_hook;
    ft_hook_Sound_queue_command_at=sound_hook; ft_hook_Bearing_between_vec=bearing_hook;
    for(state=0;state<3;state++) for(test=0;test<11;test++) for(hit=0;hit<2;hit++)
    for(sub=0;sub<2;sub++) for(sound=0;sound<2;sound++) {
        int branch=0;
        memset(record,0x52,sizeof(saved)); memset(pl,0,sizeof(player));
        record[0x0A]=state; record[0xA4]=sound; record[0xAD]=7;
        put16(pl+0x14 /* PS1-layout */,px[test]); put16(pl+0x18 /* PS1-layout */,150); put16(pl+0x56 /* PS1-layout */,0); /* PS1-layout: synthetic rectangle or player fields */
        put16(record+0x14,20); put16(record+0x18,150); put16(record+0x56,0);
        put32(record+0x80,distance[test]); put16(record+0x51C,sub);
        memcpy(expected,record,sizeof(expected));
        moves=probes=heights=sounds=bearings=0; angle=hit ? 0 : 0x800;
        if(state==0) { expected[0x0A]=1; expected[0xAC]=1; put16(expected+0x4E8,0); }
        if(state<2) {
            if(px[test]>=100 && px[test]<200) { expected[9]=10; expected[13]=9; branch=1; }
            else if(px[test]<0 || px[test]>400) { expected[9]=0; expected[0xAC]=7; branch=1; }
            else if(distance[test]<=0xC7FFF || (!sub && distance[test]>0x200000)) {
                int mode=distance[test]<=0xC7FFF ? 13 : 12;
                if(mode==13) expected[0xAC]=7;
                expected[9]=hit ? mode : 3; if(!hit) expected[13]=mode;
                branch=1;
            } else {
                put16(expected+0x16,(u16)-123); put32(expected+0x20,(u32)-123 << 16);
                memcpy(expected+0x14,expected+0x2C,8); memcpy(expected+0x1C,expected+0x34,16);
                expected[9]=11; branch=1;
            }
            if(branch) put16(expected+0x0A,0);
        }
        st00__Stg_walk_in_arena((StgRec *)record);
        FT_CHECK(memcmp(record,expected,sizeof(expected))==0);
        if(state>=2) FT_CHECK(!moves && !probes && !heights && !sounds && !bearings);
        else if((px[test]>=100 && px[test]<200) || px[test]<0 || px[test]>400)
            FT_CHECK(!moves && !probes && !heights && !sounds && !bearings);
        else if(distance[test]<=0xC7FFF || (!sub && distance[test]>0x200000))
            FT_CHECK(!moves && !probes && !heights && !sounds && bearings==1);
        else FT_CHECK(moves==1 && probes==1 && heights==1 && sounds==!sound && !bearings);
    }
    ft_hook_Actor_move_by_heading=NULL; ft_hook_Contact_move_actor=NULL; ft_hook_Record_height_probe=NULL;
    ft_hook_Sound_queue_command_at=NULL; ft_hook_Bearing_between_vec=NULL;
    memcpy(record,saved,sizeof(saved)); memcpy(pl,player,sizeof(player)); memcpy(tab,table,sizeof(table));
}
