/* DATA-OK: synthetic records, heights, hit masks and signed turn results.
 * Asm states 0/1 steer, move, probe hits, then probe height; other states
 * return. The read-only turn double preserves its inputs. Height gaps outside +/-16 or hit mask 0xF00 restore all saved
 * position/fixed-position bytes and half-turn. Low nine subflag bits end state. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
void st06__Stg_hopper_chase_player(StgRec *);
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN];
static unsigned case_id,diagnostic;
static unsigned phase,change,subflags;
static s32 turn_result,hit_result,height_result;
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static s32 signed16(u16 v) { return v<32768?v:(s32)v-65536; }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void check(u8 *rec,unsigned want) {
    FT_CHECK(rec==ps1ram+REC && phase==want);
    if(!diagnostic && memcmp(ps1ram+REC,expected,WIN)) { for(unsigned i=0;i<WIN;i++) if(ps1ram[REC+i]!=expected[i]) { fprintf(stderr,"first difference case=%u phase=%u offset=%x expected=%02x actual=%02x\n",case_id,phase,i,expected[i],ps1ram[REC+i]);diagnostic=1;break; } }
    FT_CHECK(memcmp(ps1ram+REC,expected,WIN)==0);phase++;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 base,s32 limit) {
    FT_CHECK((u8 *)a==ps1ram+0xb51c4 && (u8 *)b==ps1ram+REC+0x14);
    FT_CHECK(base==signed16(get16(expected+0x56)) && limit==0x18);check(ps1ram+REC,0);
    put16(expected+0x56,(get16(expected+0x56)+(u32)turn_result)&0xfff);
    return turn_result;
}
static void move(u8 *rec,s32 speed,s32 zero1,s32 zero2) {
    FT_CHECK(speed==signed16(get16(expected+0x44)) && zero1==0 && zero2==0);check(rec,1);
    expected[0x14]^=0x93;ps1ram[REC+0x14]=expected[0x14];
    put32(expected+0x1c,0x91234567u);put32(ps1ram+REC+0x1c,0x91234567u);
}
static s32 hit(u8 *rec) { check(rec,2);return hit_result; }
static s32 height(u8 *rec) {
    check(rec,3);
    if(change) { put16(expected+0x56,0x735);put16(ps1ram+REC+0x56,0x735); }
    put16(expected+0x34a,(u16)subflags);put16(ps1ram+REC+0x34a,(u16)subflags);
    return height_result;
}
static void finish(void) {
    s32 y=signed16((u16)height_result),saved=signed16(get16(expected+0x2e));
    put16(expected+0x16,(u16)y);put32(expected+0x20,(u32)height_result*65536u);
    if((hit_result&0xf00) || y-saved>16 || saved-y>16) {
        memcpy(expected+0x14,expected+0x2c,8);memcpy(expected+0x1c,expected+0x34,16);
        put16(expected+0x56,(get16(expected+0x56)+0x800)&0xfff);
    }
    if((get16(expected+0x34a)&0x1ff)==0) { expected[9]=1;put16(expected+0xa,0); }
}
typedef struct Case {
    unsigned state,seed,changes;
    u16 saved,flags;
    s32 height,hit,turn;
} Case;
static void exercise(Case c) {
    for(unsigned i=0;i<WIN;i++) expected[i]=(u8)(i*37+c.seed);
    expected[0xa]=(u8)c.state;put16(expected+0x2e,c.saved);
    put16(expected+0x56,(u16)(c.seed*173));memcpy(ps1ram+REC,expected,WIN);
    if(c.state==0) { expected[0xa]=1;put16(expected+0x44,0xc0);put16(expected+0x66,0x18);expected[0xac]=9; }
    phase=0;change=c.changes;subflags=c.flags;height_result=c.height;hit_result=c.hit;turn_result=c.turn;
    case_id=c.seed;st06__Stg_hopper_chase_player((StgRec *)(ps1ram+REC));
    if(c.state<2) { FT_CHECK(phase==4);finish(); } else FT_CHECK(phase==0);
    FT_CHECK(memcmp(ps1ram+REC,expected,WIN)==0);
}
void functest_st06_Stg_hopper_chase_player(void) {
    static const u8 states[]={0,1,2,127,255};
    static const s32 heights[]={-32768,-1,0,1,32767,0x12348000};
    static const s32 gaps[]={-17,-16,-1,0,1,16,17};
    static const s32 hits[]={0,1,0x100,0x800,0xf00,0x10000};
    static const u16 flags[]={0,1,0x1ff,0x200,0xffff};
    static const s32 turns[]={-4096,-1,0,1,4096,0x1234};
    u8 saved[WIN];FtTurn *oldturn=ft_hook_Bearing_step_yaw;FtMove *oldmove=ft_hook_Actor_move_by_heading;
    FtProbeRec *oldhit=ft_hook_Contact_move_actor,*oldheight=ft_hook_Record_height_probe;
    unsigned s,h,g,b,f,k,bit,serial=0;
    diagnostic=0;memcpy(saved,ps1ram+REC,WIN);
    ft_hook_Bearing_step_yaw=turn;ft_hook_Actor_move_by_heading=move;
    ft_hook_Contact_move_actor=hit;ft_hook_Record_height_probe=height;
    for(s=0;s<5;s++) for(h=0;h<6;h++) for(g=0;g<7;g++) for(b=0;b<6;b++) for(f=0;f<5;f++) for(k=0;k<2;k++) {
        Case c={.state=states[s],.seed=serial,.changes=k,.saved=(u16)(signed16((u16)heights[h])-gaps[g]),
                .flags=flags[f],.height=heights[h],.hit=hits[b],.turn=turns[serial%6]};
        exercise(c);serial++;
    }
    /* Keep the height gap zero so each hit bit alone decides rollback. */
    for(bit=0;bit<32;bit++) for(k=0;k<2;k++) {
        Case c={.state=1,.seed=serial,.changes=k,.flags=1,
                .hit=bit==31?(-2147483647-1):(s32)(1u<<bit)};
        exercise(c);serial++;
    }
    /* Isolate all nine accepted and all seven ignored subflag bits. */
    for(bit=0;bit<16;bit++) for(k=0;k<2;k++) {
        Case c={.state=1,.seed=serial,.changes=k,.flags=(u16)(1u<<bit)};
        exercise(c);serial++;
    }
    FT_CHECK(serial==12696);
    ft_hook_Bearing_step_yaw=oldturn;ft_hook_Actor_move_by_heading=oldmove;
    ft_hook_Contact_move_actor=oldhit;ft_hook_Record_height_probe=oldheight;
    memcpy(ps1ram+REC,saved,WIN);
}
