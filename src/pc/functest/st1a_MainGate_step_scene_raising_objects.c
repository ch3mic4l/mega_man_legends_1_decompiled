/* DATA-OK: synthetic state and an instruction-derived model, no game data.
 * Cases follow the assembly's +6 switch, +10 frame tests, ordered pointer
 * reloads, halfword wrapping and final byte reload after the external call. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <string.h>

void st1a__MainGate_step_scene_raising_objects(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__MainGate_step_scene_raising_objects), StgFn), "handler signature");
extern s16 St1a_area_1_intro_tile;
extern u16 St1a_area_1_intro_saved_tile_b;
#define REC 0x1de080u
#define LO 0x1de000u
#define SIZE 0x2000u
#define TLO ((STAGE_IDX & 0x1fffffffu) - 24u)
#define TSIZE 0x800u
static u8 initial[SIZE], expected[SIZE], call_expected[SIZE], table_initial[TSIZE], table_expected[TSIZE];
static u8 *image, *tiles;
static unsigned calls, wanted_calls, clobber;
static s32 slot_seen, key_seen;
static u16 restore;
static s16 slot;
/* PS1-layout: little-endian byte helpers operate on complete synthetic buffers. */
static u32 get(const u8 *p, unsigned n) { u32 v=0; unsigned i; for(i=0;i<n;i++) v |= (u32)p[i] << (i*8); return v; }
static void put(u8 *p, u32 v, unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(v>>(i*8)); }
static u8 *at(u32 address) { return image + (address & 0x1fffffffu) - LO; }
static s32 swap(s32 index, s32 key) {
    slot_seen=index; key_seen=key; calls++;
    FT_CHECK(memcmp(ps1ram+LO,call_expected,SIZE)==0);
    FT_CHECK(memcmp(ps1ram+TLO,table_expected,TSIZE)==0);
    if(clobber) ps1ram[REC+6]=0xff;
    return -713;
}
static void model(unsigned mutant) {
    u8 *r=at(REC), *obj, *half;
    unsigned state;
    if(get(r+0x10,4)==0) { /* PS1-layout: frame +0x10 */
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        obj=at(get(r+0x50,4));
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        put(obj+0x16,0xffff,2); put(obj+0x18,0xff40,2);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        put(obj+0x20,0xffff0000,4); put(obj+0x14,0,2); put(obj+0x1c,0,4);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        put(obj+0x24,0xff400000,4); put(obj+0x58,0,2); put(obj+0x54,0,2); put(obj+0x56,0,2);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        r[6]=0;
    }
    /* PS1-layout: literal instruction offsets in the synthetic record below. */
    state=r[6]; wanted_calls=0;
    half=tiles+24+(s32)slot*12+2;
    switch(state) {
    /* PS1-layout: literal instruction offsets in the synthetic record below. */
    case 0: if(get(r+0x10,4)==0x96) r[6]++; break;
    case 1:
        put(half,get(half,2)+4,2);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        obj=at(get(r+0x28,4)); put(obj+0x3a,get(obj+0x3a,2)+4,2);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        obj=at(get(r+0x2c,4)); put(obj+0x3a,get(obj+0x3a,2)+4,2);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        obj=at(get(r+0x4c,4)); put(obj+0x3a,get(obj+0x3a,2)+4,2);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        if(get(r+0x10,4)==0x116) r[6]++;
        break;
    case 2:
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        obj=at(get(r+0x28,4)); obj[0]&=mutant?0xfb:0xfd;
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        obj=at(get(r+0x2c,4)); obj[0]&=0xfd;
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        obj=at(get(r+0x4c,4)); obj[0]&=0xfd;
        put(half,restore,2); wanted_calls=1;
        memcpy(call_expected,image,SIZE);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        if(clobber) r[6]=0xff;
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        r[6]++;
        break;
    }
}
void functest_st1a_MainGate_step_scene_raising_objects(void) {
    static const u32 frames[]={0,1,0x95,0x96,0x97,0x115,0x116,0x117,0xffffffffu};
    static const u8 states[]={0,1,2,3,0xff};
    u8 saved[SIZE], saved_tiles[TSIZE], altered[SIZE];
    s16 saved_slot=St1a_area_1_intro_tile; u16 saved_restore=St1a_area_1_intro_saved_tile_b;
    unsigned n,i,killed=0;
    memcpy(saved,ps1ram+LO,SIZE); memcpy(saved_tiles,ps1ram+TLO,TSIZE);
    for(n=0;n<4320;n++) {
        u8 *r=initial+REC-LO;
        for(i=0;i<SIZE;i++) initial[i]=(u8)(i*73u+n*37u);
        for(i=0;i<TSIZE;i++) table_initial[i]=(u8)(i*29u+n*19u);
        slot=(s16)((int)(n%163)-2); restore=(u16)(n*197u); clobber=(n/45)%2;
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        r[6]=states[n%5]; put(r+0x10,frames[(n/5)%9],4);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        put(r+0x50,PS1_A(ps1ram+((n%3)?LO+0x1800:REC)),4);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        put(r+0x28,PS1_A(ps1ram+LO+0x800),4); put(r+0x2c,PS1_A(ps1ram+((n%4)?LO+0xc00:LO+0x800)),4);
        /* PS1-layout: literal instruction offsets in the synthetic record below. */
        put(r+0x4c,PS1_A(ps1ram+((n%7)?LO+0x1000:REC-0x34)),4);
        memcpy(expected,initial,SIZE); memcpy(table_expected,table_initial,TSIZE);
        image=expected; tiles=table_expected; model(0);
        memcpy(ps1ram+LO,initial,SIZE); memcpy(ps1ram+TLO,table_initial,TSIZE);
        St1a_area_1_intro_tile=slot; St1a_area_1_intro_saved_tile_b=restore; calls=0; slot_seen=key_seen=0;
        ft_hook_Stage_idx_swap_node=swap;
        st1a__MainGate_step_scene_raising_objects((StgRec *)(ps1ram+REC));
        ft_hook_Stage_idx_swap_node=NULL;
        FT_CHECK(memcmp(expected,ps1ram+LO,SIZE)==0);
        FT_CHECK(memcmp(table_expected,ps1ram+TLO,TSIZE)==0);
        FT_CHECK(calls==wanted_calls);
        if(calls) FT_CHECK(slot_seen==slot && key_seen==0x31500);
        memcpy(altered,initial,SIZE); memcpy(table_expected,table_initial,TSIZE);
        image=altered; model(1); if(memcmp(altered,expected,SIZE)) killed++;
    }
    FT_CHECK(killed>300);
    memcpy(ps1ram+LO,saved,SIZE); memcpy(ps1ram+TLO,saved_tiles,TSIZE);
    St1a_area_1_intro_tile=saved_slot; St1a_area_1_intro_saved_tile_b=saved_restore;
}
