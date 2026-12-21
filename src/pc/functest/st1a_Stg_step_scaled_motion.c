/* DATA-OK: synthetic records, tables and an instruction-order motion model. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_step_scaled_motion(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__Stg_step_scaled_motion),StgFn),"handler type");
#define BASE 0x1a0000u
#define SIZE 0x600u
#define REC 0x100u
#define TABLE 0x133000u
#define TSIZE 0x400u
enum { SOUND=1, ALLOCATE, ROTATE, SCALE, END };
extern u8 Player_work[];
extern s8 Game_stage_mode;
typedef struct { unsigned kind; s32 a,b,c; u8 actor[SIZE],table[TSIZE],player[0x600]; s8 difficulty; } Event;
typedef struct { unsigned count; Event event[5]; } Log;
static Log wanted,actual,*logp;
static u8 initial[SIZE],tables[TSIZE],expect[SIZE],expect_tables[TSIZE],*actor,*table;
static unsigned seed;
static u8 initial_player[0x600],expect_player[0x600],*player;
static s8 expect_difficulty;
static unsigned mode(void) { return seed>>8; }
static unsigned allocation(void) {
    static const unsigned offsets[]={0,REC,REC-0x20,REC-0x24,REC-0x28,0x300};
    return offsets[mode()%6];
}
static u32 word(const u8 *p) { return p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24; } /* PS1-layout */
static unsigned half(const u8 *p) { return p[0]|(unsigned)p[1]<<8; } /* PS1-layout */
static void put16(u8 *p,unsigned v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout */
static void put32(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(8*i)); }
static s32 signed16(unsigned v) { return v<32768?(s32)v:(s32)v-65536; }
static void boundary(unsigned kind,s32 a,s32 b,s32 c) {
    Event *event=&logp->event[logp->count++]; unsigned i;
    event->kind=kind; event->a=a; event->b=b; event->c=c;
    memcpy(event->actor,actor,SIZE); memcpy(event->table,table,TSIZE); memcpy(event->player,player,0x600); event->difficulty=logp==&wanted?expect_difficulty:Game_stage_mode;
    if((kind==SOUND || kind==ALLOCATE) && (mode()&1)) {
        actor[REC+3]=(u8)mode(); actor[REC+8]=255;
        put16(actor+REC+0x14,seed*123u); put16(actor+REC+0x16,seed*77u); put16(actor+REC+0x18,seed*51u);
        put16(actor+REC+0x46,seed*13u); put16(actor+REC+0x4e,seed*53u); put16(actor+REC+0x6e,seed*71u);
        table[0x100+2*actor[REC+3]]^=0x91;
        if(logp==&wanted) expect_difficulty=(s8)(seed>>4); else Game_stage_mode=(s8)(seed>>4); put16(player+0x14,seed*31u); put16(player+0x18,seed*17u);
    }
    if(kind==ROTATE) {
        for(i=0;i<18;i++) actor[REC+0x8c+i]^=(u8)(i*7+seed);
        if(mode()&4) put16(actor+REC+0x6e,0x7fff);
    }
    if(kind==SCALE) for(i=0;i<18;i++) actor[REC+0x8c+i]^=(u8)(i*11+seed);
    if(kind==END) actor[REC+0x88]^=0x5a;
}
static long long hook(int kind,long long a,long long b,long long c) {
    (void)b; (void)c;
    if(kind==FTG_ST1A_2000) boundary(END,PS1_A((u8 *)(intptr_t)a)&0x1fffff,0,0);
    else if(kind==FTG_31618) { boundary(ALLOCATE,0,0,0); return allocation()?(intptr_t)(actor+allocation()):0; }
    else FT_CHECK(0);
    return 0;
}
static void sound(s16 id,void *position) {
    boundary(SOUND,id,PS1_A(position)&0x1fffff,0);
}
static MATRIX *rotate(s32 angle,MATRIX *matrix) {
    FT_CHECK((u8 *)matrix==actor+REC+0x8c); boundary(ROTATE,angle,0,0); return matrix;
}
static MATRIX *scale(MATRIX *matrix,VECTOR *vector) {
    FT_CHECK((u8 *)matrix==actor+REC+0x8c); boundary(SCALE,vector->vx,vector->vy,vector->vz); return matrix;
}
static void model(void) {
    u8 *p=actor+REC,*effect; unsigned i,sum; s32 limit; u32 y;
    /* PS1-layout: header +3/+8/+9/+10, motion +0x14..0x43, velocity +0x46/+0x4E,
     * size +0x6E, matrix +0x8C..0x9F and saved position +0xAC..0xB1 are the actor fields.
     * The allocated effect writes +0/+2/+3/+13/+14 and position +0x38..0x3D. */
    /* PS1-layout: kind +3 selects the signed height at +0x16. */
    if(p[3]==0) {
        /* PS1-layout: state +8 and transition flag +10 change below the height limit. */
        /* 0x80121C40: signed SLTI -0x7D1, true through -2002. */
        if(signed16(half(p+0x16)) <= -2002) { p[10]=8; p[8]++; }
    } else if(signed16(half(p+0x16))>=0) {
        /* PS1-layout: impact changes state +8 and transition flag +10. */
        boundary(SOUND,0x1f9,BASE+REC+0x14,0); p[10]=8; p[8]++;
        boundary(ALLOCATE,0,0,0);
        if(allocation()) {
            /* PS1-layout: allocated effect header +0/+2/+3/+13/+14 and xyz +0x38..0x3D. */
            effect=actor+allocation(); effect[0]=5; effect[2]=0x1d; effect[13]=1; effect[14]=1; effect[3]=2;
            put16(effect+0x38,half(p+0x14)); put16(effect+0x3a,half(p+0x16)); put16(effect+0x3c,half(p+0x18));
        }
    }
    /* PS1-layout: saved position +0x2C..0x43, motion +0x14..0x27, velocity +0x46/+0x4E, scale +0x6E. */
    memcpy(p+0x34,p+0x1c,16); memcpy(p+0x2c,p+0x14,8);
    sum=(half(p+0x46)+half(p+0x4e))&65535; put16(p+0x46,sum); limit=signed16(half(table+0x100+p[3]*2));
    if((p[3]==0 && signed16(sum)<limit) || (p[3]!=0 && signed16(sum)>limit)) put16(p+0x46,(unsigned)limit);
    y=word(p+0x20)+(u32)(signed16(half(p+0x46))*1024); put32(p+0x20,y);
    put16(p+0x14,word(p+0x1c)>>16); put16(p+0x16,y>>16); put16(p+0x18,word(p+0x24)>>16);
    memcpy(p+0xac,p+0x14,6);
    sum=(half(p+0x6e)+256)&65535; if(sum>=32768) sum=0; put16(p+0x6e,sum);
    if(p[3]!=0 && sum<=(expect_difficulty<2?2048u:2304u)) {
        /* PS1-layout: follow player xyz into fixed position +0x1C/+0x20/+0x24. */
        put32(p+0x20,word(p+0x20)+0x400000); put32(p+0x1c,(u32)half(player+0x14)<<16); put32(p+0x24,(u32)half(player+0x18)<<16);
    }
    /* PS1-layout: rotation +9, scale +0x6E and initial matrix +0x8C..0x9F. */
    p[9]++; if(sum>4096) put16(p+0x6e,4096);
    for(i=0;i<5;i++) put32(p+0x8c+i*4,(i&1)?0:512);
    boundary(ROTATE,p[9]*256,0,0); sum=half(p+0x6e);
    boundary(SCALE,signed16(sum),signed16(sum),signed16(sum)); boundary(END,BASE+REC,0,0);
}
void functest_st1a_Stg_step_scaled_motion(void) {
    static const unsigned edges[]={0,1,2047,2048,2304,4096,32767,32768,65535};
    static const unsigned heights[]={32768,63535,63536,65535,0,1,32767,63534};
    u8 saved[SIZE],saved_table[TSIZE],saved_player[0x600]; s8 saved_difficulty=Game_stage_mode; unsigned i;
    FtGenHook *old=ft_gen_hook,*old_debris=ft_hook_debris; FtSound *old_sound=ft_hook_Sound_queue_command_at;
    FtRotY *old_rotate=ft_hook_RotMatrixY; FtScaleMat *old_scale=ft_hook_ScaleMatrix;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(saved_table,ps1ram+TABLE,TSIZE); memcpy(saved_player,Player_work,0x600);
    for(seed=0;seed<65536;seed++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*31u+i*47u);
        for(i=0;i<TSIZE;i++) tables[i]=(u8)(seed*29u+i*53u);
        for(i=0;i<0x600;i++) initial_player[i]=(u8)(seed*37u+i*59u);
        initial[REC+3]=(u8)seed; initial[REC+8]=(u8)mode(); initial[REC+9]=(u8)mode();
        put16(initial+REC+0x16,heights[mode()&7]);
        put16(initial+REC+0x46,edges[(mode()/8)%9]); put16(initial+REC+0x4e,edges[(mode()/3)%9]); put16(initial+REC+0x6e,edges[mode()%9]);
        put16(tables+0x100+(seed&255)*2,edges[(mode()/16)%9]);
        memcpy(expect,initial,SIZE); memcpy(expect_tables,tables,TSIZE); memcpy(expect_player,initial_player,0x600); expect_difficulty=(s8)mode(); memset(&wanted,0,sizeof wanted);
        actor=expect; table=expect_tables; player=expect_player; logp=&wanted; model();
        memcpy(ps1ram+BASE,initial,SIZE); memcpy(ps1ram+TABLE,tables,TSIZE); memcpy(Player_work,initial_player,0x600); Game_stage_mode=(s8)mode(); memset(&actual,0,sizeof actual);
        actor=ps1ram+BASE; table=ps1ram+TABLE; player=Player_work; logp=&actual;
        ft_gen_hook=hook; ft_hook_debris=hook; ft_hook_Sound_queue_command_at=sound; ft_hook_RotMatrixY=rotate; ft_hook_ScaleMatrix=scale;
        st1a__Stg_step_scaled_motion((StgRec *)(actor+REC));
        ft_gen_hook=old; ft_hook_debris=old_debris; ft_hook_Sound_queue_command_at=old_sound; ft_hook_RotMatrixY=old_rotate; ft_hook_ScaleMatrix=old_scale;
        FT_CHECK(memcmp(expect,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(expect_tables,ps1ram+TABLE,TSIZE)==0);
        FT_CHECK(memcmp(expect_player,Player_work,0x600)==0); FT_CHECK(expect_difficulty==Game_stage_mode); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,saved_table,TSIZE); memcpy(Player_work,saved_player,0x600); Game_stage_mode=saved_difficulty;
}
