/* DATA-OK: invented records, tables, callback addresses and results.
 * Adapted from the st00 literal fixture after reading the st09 expected
 * .text +2E98..33A0: every branch, call, width and scratch reload agrees.
 * Byte oracle from st09 801144E8..801149F0 (not the C record layout):
 * copy +14/1C/54 to +2C/34/5C; select colour, rand -> BE;
 * optional signed-index parent position/matrix; take-hit, unsigned handler;
 * reset state on BC bit 1, decrement C6; rotated XYZ order Z/X/Y at
 * 11E988/98A/98C and unit scale 11E990/994/998. For BC bit 40, save the
 * position/fix, move and probe, then restore FROM POST-CALL scratch.
 * For object bit 1 and BC bit 8, save, move, copy post-move position
 * to C8, restore post-call scratch and append the pair. All calls record
 * arguments and complete RAM/scratchpad; callbacks mutate flags, positions
 * and scratch, so cached alias reads or changed call order are observable.
 * Controls are synthetic only. No game inputs or expected game data.
 */
#include "fullmem.h"
#include "wraps.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
void st09__Stg_child_actor_step(StgRec *);
#define ROT 0x11E988u
#define SCALE 0x11E990u
#define TAB 0x11E2E4u
enum { K_RAND, K_HIT, K_HANDLER, K_ROT, K_SCALE, K_MOVE, K_PROBE, K_PAIR };
static FmImg saved, start, expected, actual, at_call[9];
static unsigned rec, parent, flags_after, ncall, next, kinds[9], move_count;
static s32 random_result;
static u16 get16(const u8 *p, u32 a) { u16 v; memcpy(&v,p+a,2); return v; }
static void put16(u8 *p,u32 a,u16 v) { memcpy(p+a,&v,2); }
static void put32(u8 *p,u32 a,u32 v) { memcpy(p+a,&v,4); }
static void change(u8 *p, unsigned k) {
    unsigned i;
    if (k == K_HIT) { p[rec+9] ^= 0x80; p[rec+0xC4] ^= 0x5A; }
    if (k == K_HANDLER) {
        for(i=0;i<8;i++) p[rec+0x14+i]=(u8)(0x91+i*13);
        put16(p,rec+0xBC,(u16)flags_after);
        p[rec] ^= 3;
        p[rec+1]=0xE5;
    }
    if (k == K_ROT) for(i=0;i<32;i++) p[rec+0x8C+i]=(u8)(0x35+i*3);
    if (k == K_SCALE) { put16(p,rec+0x8C,0x4321); p[rec] ^= 1; }
    if (k == K_MOVE || k == K_PROBE) {
        for(i=0;i<8;i++) { p[rec+0x14+i]^=(u8)(0xA1+i); p[ROT+i]^=(u8)(0x51+i); }
        for(i=0;i<16;i++) { p[rec+0x1C+i]^=(u8)(0xB2+i); p[SCALE+i]^=(u8)(0x62+i); }
        if(k==K_PROBE) p[rec]^=1;
    }
    if (k==K_PAIR) p[rec+0xD0]^=0x5A;
}
static void expect_call(unsigned k) {
    FT_CHECK(ncall<9);
    kinds[ncall]=k; fm_copy(&at_call[ncall++],&expected); change(expected.ram,k);
}
static void observe(unsigned k) {
    FT_CHECK(next<ncall);
    if(next>=ncall) return;
    FT_CHECK(kinds[next]==k);
    fm_save(&actual); FT_CHECK(fm_equal(&actual,&at_call[next])); next++;
    change(ps1ram,k);
}
static long long generic(int k,long long a,long long b,long long c) {
    if(k==FTG_RAND) { observe(K_RAND); return random_result; }
    FT_CHECK(k==FTG_C8CC);
    FT_CHECK((u8 *)(uintptr_t)a==ps1ram+rec && b==0x30 && c==0x200);
    observe(K_PROBE); return 0;
}
static s32 hit(StgRec *p) { FT_CHECK((u8 *)p==ps1ram+rec); observe(K_HIT); return -123; }
static void handler(StgRec *p) { FT_CHECK((u8 *)p==ps1ram+rec); observe(K_HANDLER); }
static const Ps1FnEntry entries[]={{PS1_KSEG0_BASE|0x26710u,(void (*)(void))handler}};
static const char *const names[]={"child_handler"};
static const Ps1FnTable table={entries,names,1,NULL,0};
static MATRIX *rotate(SVECTOR *v,MATRIX *m) {
    FT_CHECK((u8 *)v==ps1ram+ROT && (u8 *)m==ps1ram+rec+0x8C);
    observe(K_ROT); return m;
}
static MATRIX *scale(MATRIX *m,VECTOR *v) {
    FT_CHECK((u8 *)m==ps1ram+rec+0x8C && (u8 *)v==ps1ram+SCALE);
    FT_CHECK(v->vx==0x200 && v->vy==0x200 && v->vz==0x200);
    observe(K_SCALE); return m;
}
static void move(u8 *p,s32 a,s32 b,s32 c) {
    FT_CHECK(p==ps1ram+rec && a==0x1800 && b==0 && c==0);
    move_count++; observe(K_MOVE);
}
static s32 pair(u8 *a,s32 b,u8 *a2,s32 b2,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    FT_CHECK(a==ps1ram+rec+0xC8 && b==0x50 && a2==ps1ram+rec+0x14 && b2==0x40);
    FT_CHECK(c==0x200 && d==0xA000 && e==0xE5 && f==ps1ram+rec+0xD0);
    FT_CHECK((u32)g==(0x09880000u|ps1ram[rec+0xC4]) && h==0x800000 && i==0);
    observe(K_PAIR); return -7;
}
static void model(void) {
    u8 *p=expected.ram;
    unsigned idx;
    u16 v;
    memcpy(p+rec+0x2C,p+rec+0x14,8); memcpy(p+rec+0x34,p+rec+0x1C,16); memcpy(p+rec+0x5C,p+rec+0x54,8);
    if(p[rec+0xE]&0x20) { p[rec+0xE]&=0xDF; put32(p,rec+0xB4,0x00FFFFffu); }
    else put32(p,rec+0xB4,0x808080);
    ncall=0; expect_call(K_RAND); put16(p,rec+0xBE,(u16)random_result);
    if((p[rec]&2)&&(get16(p,rec+0xBC)&0x10)) {
        idx=p[rec+0xD]; /* this branch uses valid 0..10 synthetic parent indices */
        memcpy(p+rec+0x14,p+parent+0x180+idx*8,8);
        put32(p,rec+0x1C,(u32)get16(p,rec+0x14)<<16);
        put32(p,rec+0x20,(u32)get16(p,rec+0x16)<<16);
        put32(p,rec+0x24,(u32)get16(p,rec+0x18)<<16);
        memcpy(p+rec+0xAC,p+rec+0x14,8); memcpy(p+rec+0x8C,p+parent+0x240+idx*32,32);
        put16(p,rec+0xB2,(u16)(s16)(s8)p[rec+0xD]);
    }
    if(get16(p,rec+0xBC)&2) expect_call(K_HIT);
    expect_call(K_HANDLER);
    v=get16(p,rec+0xBC);
    if(v&1) { p[rec+9]=0; put16(p,rec+0xA,0); put16(p,rec+0xBC,v&0xFFFE); }
    v=get16(p,rec+0xC6); if(v) put16(p,rec+0xC6,(u16)(v-1));
    if(!(get16(p,rec+0xBC)&0x10)) {
        memcpy(p+rec+0xAC,p+rec+0x14,8); put16(p,rec+0xB2,(u16)(s16)(s8)p[rec+0xD]);
        put16(p,ROT,get16(p,rec+0x58)); put16(p,ROT+2,get16(p,rec+0x54)); put16(p,ROT+4,get16(p,rec+0x56));
        expect_call(K_ROT); put32(p,SCALE,0x200); put32(p,SCALE+4,0x200); put32(p,SCALE+8,0x200); expect_call(K_SCALE);
    }
    if(get16(p,rec+0xBC)&0x40) {
        memcpy(p+ROT,p+rec+0x14,8); memcpy(p+SCALE,p+rec+0x1C,16);
        expect_call(K_MOVE); expect_call(K_PROBE);
        memcpy(p+rec+0x14,p+ROT,8); memcpy(p+rec+0x1C,p+SCALE,16);
    }
    if((p[rec]&1)&&(get16(p,rec+0xBC)&8)) {
        memcpy(p+ROT,p+rec+0x14,8); memcpy(p+SCALE,p+rec+0x1C,16); expect_call(K_MOVE);
        memcpy(p+rec+0xC8,p+rec+0x14,8); memcpy(p+rec+0x14,p+ROT,8); memcpy(p+rec+0x1C,p+SCALE,16);
        expect_call(K_PAIR);
    }
}
void functest_st09_Stg_child_actor_step(void) {
    static const u16 timers[]={0,1,0x7FFF,0x8000,0xFFFF};
    unsigned initial,post,obj,place,count=0,controls=0;
    fm_save(&saved); pc_r4_install(&table); ft_gen_hook=generic;
    ft_hook_st09_Stg_child_take_hit=hit; ft_hook_RotMatrix=rotate; ft_hook_ScaleMatrix=scale;
    ft_hook_Actor_move_by_heading=move; ft_hook_Nearobj_append_pair=pair;
    fm_pattern(); fm_save(&start);
    for(place=0;place<2;place++) for(initial=0;initial<32;initial++)
    for(post=0;post<32;post++) for(obj=0;obj<4;obj++) {
        fm_load(&start); rec=0x140000u+place*0x10004u; parent=0x160000u;
        /* Map five independent bits to 1,2,8,10,40; leave unrelated bits set. */
        flags_after=0xA584u|(post&3)|((post&4)<<1)|((post&8)<<1)|((post&16)<<2);
        put16(ps1ram,rec+0xBC,(u16)(0xA584u|(initial&3)|((initial&4)<<1)|((initial&8)<<1)|((initial&16)<<2)));
        ps1ram[rec]=(u8)obj; ps1ram[rec+9]=(u8)count;
        ps1ram[rec+0xD]=(u8)(count%11); ps1ram[rec+0xE]=(u8)count;
        put16(ps1ram,rec+0xC6,timers[count%5]); put32(ps1ram,rec+0xF0,PS1_KSEG0_BASE|parent);
        put32(ps1ram,TAB+ps1ram[rec+9]*4u,entries[0].addr);
        put32(ps1ram,TAB+(ps1ram[rec+9]^0x80)*4u,entries[0].addr);
        random_result=(s32)(0x8123B456u+count*70001u);
        fm_save(&expected); model(); next=0; move_count=0;
        st09__Stg_child_actor_step((StgRec *)(ps1ram+rec));
        FT_CHECK(next==ncall); fm_save(&actual);
        FT_CHECK(fm_cmp("st09_Stg_child_actor_step","C",&expected,&actual)==0); count++;
    }
    FT_CHECK(count==8192); fm_copy(&at_call[0],&actual);
    FT_CHECK(fm_far_controls(&expected,&actual,&at_call[0],&controls)==2 && controls==2);
    ft_gen_hook=NULL; ft_hook_st09_Stg_child_take_hit=NULL; ft_hook_RotMatrix=NULL; ft_hook_ScaleMatrix=NULL;
    ft_hook_Actor_move_by_heading=NULL; ft_hook_Nearobj_append_pair=NULL; pc_r4_install(NULL);
    fm_load(&saved); fm_save(&actual); FT_CHECK(fm_equal(&saved,&actual));
}
