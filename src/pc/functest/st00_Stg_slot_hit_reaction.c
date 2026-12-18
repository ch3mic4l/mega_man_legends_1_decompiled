/* DATA-OK: synthetic damage modes, descriptor limits, record guards and bearings.
 * Asm: low-24-bit damage; mode mask 0x38000000 selects health subtraction,
 * signed halfword health/counter checks and sounds. Flag 8 can turn toward
 * the target (or away by 0x800), reset state/counter, then set f15E=0x7FFF. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <string.h>
s32 st00__Stg_slot_hit_reaction(StgRec *);
#define REC 0x140000u
#define TABLE 0x160000u
#define DESC 0x162000u
#define DESCSIZE (256u*16u)
#define SLOT 0x98844u
#define WIN 0x600u
static u8 expected[WIN];
static struct Event { unsigned kind,id,from_record;u8 image[WIN]; } events[2];
static unsigned count,seen,effect;
static s32 bearing_return;
static unsigned paths[10][2];
static const u16 turn_edges[]={0xfff,0,1,0x7ff,0x800,0x801};
static unsigned edge_hits[6];
static int branch(unsigned slot,int yes) { paths[slot][!!yes]++;return yes; }
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static u32 get32(const u8 *p) { u32 v;memcpy(&v,p,4);return v; }
static s32 signed16(u16 v) { return v<32768?v:(s32)v-65536; }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void callee_effect(u8 *p,unsigned kind) {
    /* PS1-layout: full test record, halfword flags +0x36A and yaw +0x56. */
    if(effect && kind==0) { put16(p+0x36a,get16(p+0x36a)^1);put16(p+0x56,0xbff); }
}
static void event(unsigned kind,unsigned id,unsigned from_record) {
    events[count].kind=kind;events[count].id=id;events[count].from_record=from_record;
    memcpy(events[count++].image,expected,WIN);callee_effect(expected,kind);
}
static void sound(s16 id,void *pos) {
    FT_CHECK(seen<count);
    if(seen>=count) return;
    struct Event *e=&events[seen++];
    FT_CHECK(e->kind==0 && id==(s16)e->id && pos==ps1ram+REC+0x14);
    FT_CHECK(memcmp(ps1ram+REC,e->image,WIN)==0);callee_effect(ps1ram+REC,0);
}
static s32 bearing(SVECTOR *a,SVECTOR *b) {
    FT_CHECK(seen<count);
    if(seen>=count) return bearing_return;
    struct Event *e=&events[seen++];
    FT_CHECK(e->kind==1 && (u8 *)b==ps1ram+REC+0x364);
    if(e->from_record) FT_CHECK((u8 *)a==ps1ram+REC+0x14);
    else { static const u8 zero[8]={0};FT_CHECK(memcmp(a,zero,8)==0); }
    FT_CHECK(memcmp(ps1ram+REC,e->image,WIN)==0);callee_effect(ps1ram+REC,1);
    return bearing_return;
}
static void model(unsigned length) {
    u32 hit=get32(expected+0x35c),damage=hit&((1u<<24)-1);
    if(branch(0,!damage)) return;
    if(branch(1,!(hit&0x38000000u))) { event(0,0xa3,1);return; }
    put16(expected+0xb2,get16(expected+0x6e));
    put16(expected+0x6e,(u16)(get16(expected+0x6e)-damage));
    if(branch(2,signed16(get16(expected+0x6e))<=0)) {
        put16(expected+0x348,(get16(expected+0x348)&0xfffd)|0x88);damage=length;
    }
    if(branch(3,(get16(expected+0x348)&8)!=0)) {
        put16(expected+0x352,(u16)(get16(expected+0x352)+damage));
        if(!branch(4,(hit&0x20000000u)!=0) && branch(5,signed16(get16(expected+0x352))<(s32)length)) event(0,0xa0,1);
        else {
            event(0,0xa2,1);
            unsigned from_record=branch(6,(get16(expected+0x36a)&1)!=0);
            event(1,0,from_record);
            s32 target=signed16((u16)bearing_return);
            unsigned delta=(get16(expected+0x56)-target+0x400)&0xfff;
            if(from_record) for(unsigned i=0;i<6;i++) if(delta==turn_edges[i]) edge_hits[i]++;
            if(!from_record || branch(7,delta<0x800)) put16(expected+0x56,(u16)target);
            else put16(expected+0x56,(u16)((target+0x800)&0xfff));
            expected[9]=4;put16(expected+0xa,0);put16(expected+0x352,0);
        }
    } else event(0,(branch(8,(hit&0x20000000u)!=0) || !branch(9,signed16(get16(expected+0x352))<(s32)length))?0xa2:0xa0,1);
    put16(expected+0x15e,0x7fff);
}
static void exercise(unsigned length,const u8 *table,u8 *descriptors,const u8 *slot) {
    /* Every index has a different length, so an off-by-one lookup cannot
     * borrow the selected descriptor's expected result. */
    for(unsigned i=0;i<256;i++) descriptors[i*16+9]=(u8)(length+i-expected[2]);
    memcpy(ps1ram+DESC,descriptors,DESCSIZE);memcpy(ps1ram+REC,expected,WIN);
    count=seen=0;model(length);
    FT_CHECK(st00__Stg_slot_hit_reaction((StgRec *)(ps1ram+REC))==1);
    FT_CHECK(seen==count && memcmp(ps1ram+REC,expected,WIN)==0);
    FT_CHECK(memcmp(ps1ram+TABLE,table,1024)==0);
    FT_CHECK(memcmp(ps1ram+DESC,descriptors,DESCSIZE)==0);
    FT_CHECK(memcmp(ps1ram+SLOT,slot,4)==0);
}
void functest_st00_Stg_slot_hit_reaction(void) {
    static const u32 damage[]={0,1,2,0xffff,0x10000,((1u<<24)-1)};
    static const u32 modes[]={0,0x08000000u,0x10000000u,0x20000000u,0x38000000u,0x40000000u};
    static const u16 health[]={0,1,2,0x7fff,0x8000,0xffff};
    static const u16 counters[]={0,1,127,255,0x7fff,0xffff};
    static const u16 flags[]={0,2,8,10,0xfffd};
    static const u8 lengths[]={0,1,127,255};
    static const s32 bearings[]={0,1,0x3ff,0x400,0x7ff,0x800,0xbff,0xc00,0xfff,-32768,-1,0x12345678};
    static const s32 offsets[]={-0x401,-0x400,-0x3ff,0x3ff,0x400,0x401};
    u8 saved[WIN],savedtab[1024],saveddesc[DESCSIZE],savedslot[4];
    u8 descriptors[DESCSIZE],table[1024],slot[4];
    FtSound *oldsound=ft_hook_Sound_queue_command_at;FtBearing *oldbearing=ft_hook_Bearing_between_svec;
    unsigned a,b,c,d,f,l,k,i,serial=0;
    memcpy(saved,ps1ram+REC,WIN);memcpy(savedtab,ps1ram+TABLE,sizeof savedtab);
    memcpy(saveddesc,ps1ram+DESC,sizeof saveddesc);memcpy(savedslot,ps1ram+SLOT,4);
    put32(slot,PS1_KSEG0_BASE+TABLE);memcpy(ps1ram+SLOT,slot,sizeof slot);
    for(i=0;i<256;i++) put32(table+i*4,PS1_KSEG0_BASE+DESC+i*16);
    memcpy(ps1ram+TABLE,table,sizeof table);
    for(i=0;i<DESCSIZE;i++) descriptors[i]=(u8)(i*73+19);
    memset(paths,0,sizeof paths);memset(edge_hits,0,sizeof edge_hits);
    ft_hook_Sound_queue_command_at=sound;ft_hook_Bearing_between_svec=bearing;
    for(a=0;a<6;a++) for(b=0;b<6;b++) for(c=0;c<6;c++) for(d=0;d<6;d++)
    for(f=0;f<5;f++) for(l=0;l<4;l++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        expected[2]=(u8)serial;put32(expected+0x35c,damage[a]|modes[b]);
        put16(expected+0x6e,health[c]);put16(expected+0x352,counters[d]);put16(expected+0x348,flags[f]);
        put16(expected+0x36a,(serial/2)&1);put16(expected+0x56,(u16)bearings[(serial/2)%12]);
        bearing_return=bearings[serial%12];
        effect=k;exercise(lengths[l],table,descriptors,slot);serial++;
    }
    /* Independent yaw/bearing pairs exercise just below, at and above the
     * quarter-turn cutoff, plus the 12-bit wrap edge. */
    for(a=0;a<12;a++) for(b=0;b<6;b++) for(c=0;c<2;c++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        expected[2]=(u8)serial;put32(expected+0x35c,0x20000001u);
        put16(expected+0x6e,0x7fff);put16(expected+0x352,0x1234);put16(expected+0x348,8);
        put16(expected+0x36a,(u16)c);put16(expected+0x56,(u16)(bearings[a]+offsets[b]));
        bearing_return=bearings[a];effect=k;exercise(lengths[serial%4],table,descriptors,slot);serial++;
    }
    /* Isolate every damage bit, then add nonzero damage to every high mode
     * bit. Halfword truncation otherwise hides dropped damage bits 17..23. */
    for(a=0;a<32;a++) for(b=0;b<2;b++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        expected[2]=(u8)serial;put32(expected+0x35c,(1u<<a)|b);
        put16(expected+0x6e,0x7fff);put16(expected+0x352,0);put16(expected+0x348,8);
        put16(expected+0x36a,0);put16(expected+0x56,0x1234);
        bearing_return=0x400;effect=k;exercise(127,table,descriptors,slot);serial++;
    }
    /* With positive health, only group flag 8 may increment the counter. */
    for(a=0;a<16;a++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        expected[2]=(u8)serial;put32(expected+0x35c,0x10000001u);
        put16(expected+0x6e,0x7fff);put16(expected+0x352,0);put16(expected+0x348,(u16)(1u<<a));
        put16(expected+0x36a,1);put16(expected+0x56,0xc00);
        bearing_return=0x400;effect=k;exercise(127,table,descriptors,slot);serial++;
    }
    /* Force a bearing call: only bit 0 selects record position over origin. */
    for(a=0;a<16;a++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        expected[2]=(u8)serial;put32(expected+0x35c,0x20000001u);
        put16(expected+0x6e,0x7fff);put16(expected+0x352,0);put16(expected+0x348,8);
        put16(expected+0x36a,(u16)(1u<<a));put16(expected+0x56,0xc00);
        bearing_return=0x400;effect=k;exercise(127,table,descriptors,slot);serial++;
    }
    for(i=0;i<10;i++) FT_CHECK(paths[i][0] && paths[i][1]);
    for(i=0;i<6;i++) FT_CHECK(edge_hits[i]);
    FT_CHECK(serial==52320);
    ft_hook_Sound_queue_command_at=oldsound;ft_hook_Bearing_between_svec=oldbearing;
    memcpy(ps1ram+REC,saved,WIN);memcpy(ps1ram+TABLE,savedtab,sizeof savedtab);
    memcpy(ps1ram+DESC,saveddesc,sizeof saveddesc);memcpy(ps1ram+SLOT,savedslot,4);
}
