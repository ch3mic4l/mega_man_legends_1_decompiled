/* DATA-OK: synthetic actor, player, effect tables and instruction-order oracle. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_place_owner_orbit_sprite(u8 *);
#define BASE 0x190000u
#define SIZE 0x1000u
#define REC 0x400u
#define TABLE 0x138800u
#define TSIZE 0x1000u
#define SCENE 0xc4c48u
#define PLAYER_PTR 0xc4c6cu
static u8 initial[SIZE],expected[SIZE],tables[TSIZE],*image;
typedef struct { unsigned kind; s32 arg; u8 bytes[SIZE]; } Event;
typedef struct { unsigned count; Event events[3]; } Log;
static Log wanted,actual,*logp;
static unsigned seed,owner,player;
static u32 get(const u8 *p,unsigned n) { unsigned i; u32 v=0; for(i=0;i<n;i++) v|=(u32)p[i]<<(8*i); return v; } /* PS1-layout: synthetic little-endian data. */
static void put(u8 *p,u32 v,unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(v>>(8*i)); } /* PS1-layout: synthetic little-endian data. */
static s32 signed16(u32 v) { return v<32768?(s32)v:(s32)v-65536; }
static s32 signed8(unsigned v) { return v<128?(s32)v:(s32)v-256; }
static s32 boundary(unsigned kind,s32 arg) {
    static const s32 values[]={0,4096,-4096,1,-1,2147483647,(-2147483647-1),71582789};
    Event *e=&logp->events[logp->count++]; e->kind=kind; e->arg=arg; memcpy(e->bytes,image,SIZE);
    if(kind==1 && (seed&1)) { image[REC+14]=(u8)(seed*31u); image[REC+13]=(u8)(seed*23u); }
    if(kind==FTG_RSIN && (seed&2)) {
        put(image+REC+0x1c,seed*73u,2); put(image+REC+0x1e,seed*97u,2);
        image[REC+14]=(u8)(seed*47u);
    }
    if(kind==FTG_RCOS && (seed&4)) {
        put(image+REC+0x20,seed*211u,2); image[REC+15]=(u8)(seed*17u); image[REC+11]=(u8)(seed*53u);
        image[REC+14]=(u8)(seed*29u); image[REC+13]=(u8)(seed*43u);
    }
    return values[(seed/256+(kind==FTG_RCOS))%8];
}
static u8 *lookup(s32 id) { boundary(1,id); return ps1ram+BASE+owner; }
static long long trig(int kind,long long a,long long b,long long c) { (void)b;(void)c; FT_CHECK(kind==FTG_RSIN||kind==FTG_RCOS); return boundary((unsigned)kind,(s32)a); }
static u32 table(unsigned address,unsigned n) { return get(tables+address-TABLE,n); }
static s32 displacement(s32 trigvalue,s32 scale) {
    u32 product=(u32)trigvalue*(u32)scale;
    int64_t signed_product=product<((u32)INT32_MIN)?(int64_t)product:(int64_t)product-4294967296LL;
    return (s32)(signed_product>=0?signed_product/4096:-((-signed_product+4095)/4096));
}
static void model(void) {
    s32 angle,r,index; unsigned axis,scene; u32 shade;
    boundary(1,signed8(image[REC+12]));
    for(axis=0;axis<3;axis++) put(image+REC+0x1c+2*axis,get(image+owner+0x38+2*axis,2),2);
    angle=ratan2(signed16(get(image+player+0x14,2))-signed16(get(image+REC+0x1c,2)),signed16(get(image+player+0x18,2))-signed16(get(image+REC+0x20,2)))&4095;
    r=boundary(FTG_RSIN,angle); index=signed8(image[REC+14]);
    put(image+REC+0x1c,get(image+REC+0x1c,2)+displacement(r,signed16(table(0x138dea+index*8,2))),2);
    put(image+REC+0x1e,get(image+REC+0x1e,2)-table(0x138dec+index*8,2),2);
    r=boundary(FTG_RCOS,angle); index=signed8(image[REC+14]);
    put(image+REC+0x20,get(image+REC+0x20,2)+displacement(r,signed16(table(0x138dea+index*8,2))),2);
    index=signed8(image[REC+15]); image[REC+0x22]=(u8)table(0x138d6c+index*2,1); image[REC+0x23]=(u8)table(0x138d6d+index*2,1);
    index=signed8(image[REC+14]); put(image+REC+0x24,table(0x138de8+index*8,2),2);
    shade=image[REC+11]*6u; put(image+REC+0x18,0x2e000000u|shade|shade*256u|shade*65536u,4); put(image+REC+0x14,0x3dc0002e,4);
    index=signed8(image[REC+13]); scene=get(ps1ram+SCENE+8,2);
    put(image+REC+0x26,table((scene==0x1b00||scene==0x1c00?0x138dd8:0x138dc8)+index*4,4),2);
}
void functest_st1a_Stg_place_owner_orbit_sprite(void) {
    static const u16 scenes[]={0,0x1aff,0x1b00,0x1b01,0x1c00,0xffff};
    u8 saved[SIZE],saved_tables[TSIZE],saved_scene[40]; unsigned i;
    FtGenHook *old_trig=ft_hook_debris; FtObjectLookup *old_lookup=ft_hook_Pool_record_of_id;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(saved_tables,ps1ram+TABLE,TSIZE); memcpy(saved_scene,ps1ram+SCENE,40);
    for(seed=0;seed<65536;seed++) {
        owner=(seed&8)?REC-0x1c:0x800; player=(seed&16)?REC:0xb00;
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*37u+i*83u);
        for(i=0;i<TSIZE;i++) tables[i]=(u8)(seed*17u+i*71u);
        initial[REC+12]=(u8)seed; initial[REC+13]=(u8)(seed/256); initial[REC+14]=(u8)seed; initial[REC+15]=(u8)(seed/256);
        put(ps1ram+SCENE+8,scenes[(seed/32)%6],2); put(ps1ram+PLAYER_PTR,PS1_KSEG0_BASE+BASE+player,4); memcpy(ps1ram+TABLE,tables,TSIZE);
        memcpy(expected,initial,SIZE); memset(&wanted,0,sizeof wanted); image=expected; logp=&wanted; model();
        memcpy(ps1ram+BASE,initial,SIZE); memset(&actual,0,sizeof actual); image=ps1ram+BASE; logp=&actual;
        ft_hook_Pool_record_of_id=lookup; ft_hook_debris=trig; st1a__Stg_place_owner_orbit_sprite(ps1ram+BASE+REC); ft_hook_debris=old_trig; ft_hook_Pool_record_of_id=old_lookup;
        FT_CHECK(memcmp(expected,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,saved_tables,TSIZE); memcpy(ps1ram+SCENE,saved_scene,40);
}
