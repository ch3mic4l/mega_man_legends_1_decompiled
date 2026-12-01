/* DATA-OK: synthetic title, player and callback records. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include <stdint.h>
#include <string.h>
void st05__St05_finish_title_player_handoff(StgRec *);
#define REC 0x1a0000u
#define PW 0xb51b0u
#define TABLE 0x1b0000u
#define CALLBACK (PS1_KSEG0_BASE + 0x1b0100u)
#define RESTORE 10001
#define CALLBACK_EVENT 10002
#define FREE_A 10003
#define FREE_B 10004
static const unsigned globals[] = {0x137da0,0xbc7f0,0x138088,0x13808c,0x98a58,0x98788,0xa395c,0xad144};
typedef struct { u8 rec[sizeof(StgRec)], player[sizeof(PL_WORK)]; u32 g[8]; } Image;
typedef struct { int kind; unsigned a,b,c; Image image; } Event;
static Image wanted;
static Event events[16];
static unsigned nevent, cursor, mutation, ready, cd_ready, flag, stage, camera_values[6];
static u16 get16(const u8 *p, unsigned off) { u16 v; memcpy(&v,p+off,2); return v; }
static u32 get32(const u8 *p, unsigned off) { u32 v; memcpy(&v,p+off,4); return v; }
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p+off,&v,2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p+off,&v,4); }
static int sext(unsigned v) { return v >= 32768 ? (int)v-65536 : (int)v; }
static void snapshot(Image *w) {
    unsigned i; memcpy(w->rec,ps1ram+REC,sizeof w->rec); memcpy(w->player,ps1ram+PW,sizeof w->player);
    for(i=0;i<8;i++) w->g[i]=get32(ps1ram,globals[i]);
}
static unsigned offset(long long p) { return (unsigned)((uintptr_t)p-(uintptr_t)ps1ram); }
static void effects(Image *w, int kind) {
    if (mutation && stage < 5 && kind != FTG_30150) w->rec[4] = 254;
    if (kind == FTG_30150) {
        unsigned src = cursor == 0 ? 0x428 : 0x1c;
        unsigned dest = cursor == 0 ? 0x438 : 0x14;
        unsigned i; for (i=0;i<3;i++) put16(w->player,dest+2*i,get32(w->player,src+4*i)>>16);
    }
    if (mutation && kind == RESTORE) {
        put16(w->player,0x14,0x8000); put16(w->player,0x16,0x7fff);
        put16(w->player,0x18,0xffff); put16(w->player,0x56,0xfedc);
    }
}
static void emit(Image *w,int kind,unsigned a,unsigned b,unsigned c) {
    Event *e=&events[nevent++]; e->kind=kind;e->a=a;e->b=b;e->c=c;e->image=*w;
    cursor=nevent-1;effects(w,kind);
}
static void observe(int kind,unsigned a,unsigned b,unsigned c) {
    Image now; Event *e;
    FT_CHECK(cursor<nevent); if(cursor>=nevent)return;
    e=&events[cursor];snapshot(&now);
    FT_CHECK(kind==e->kind && a==e->a && b==e->b && c==e->c);
    FT_CHECK(memcmp(&now,&e->image,sizeof now)==0);
    effects(&now,kind);
    memcpy(ps1ram+REC,now.rec,sizeof now.rec);memcpy(ps1ram+PW,now.player,sizeof now.player);
    cursor++;
}
static long long generic(int kind,long long a,long long b,long long c) {
    if(kind==FTG_42238||kind==FTG_42314) a=offset(a);
    if(kind==FTG_30150) {a=offset(a);b=offset(b);}
    observe(kind,(unsigned)a,(unsigned)b,(unsigned)c);
    return kind==FTG_42238?ready:kind==FTG_DE84?cd_ready:0;
}
static s32 query(u32 n) { FT_CHECK(n==0x641); return flag; }
static void restore(void) { observe(RESTORE,0,0,0); }
static void callback(TitleCtl *p) { observe(CALLBACK_EVENT,offset((intptr_t)p),0,0); }
static TitleFn *const callback_fn=callback;
static const Ps1FnEntry entry[]={{CALLBACK,(void (*)(void))callback_fn}};
static const char *const names[]={"title_callback"};
static const Ps1FnTable table={entry,names,1,NULL,0};
static void free_pool(int kind,long long p) { FT_CHECK(kind==FTP_187C);observe(FREE_A,offset(p),0,0); }
static void free_object(u8 *p) { observe(FREE_B,offset((intptr_t)p),0,0); }
/* The asm model records each call boundary and whole record, including reloads
 * after calls. The camera's fourth stack word is residue and is not compared.
 * The real camera setter runs; only the three defined vector words are checked. */
static void model(Image *w) {
    w->g[0]=(PS1_KSEG0_BASE + 0x0b51b0u);nevent=0;cursor=0;
    switch(stage) {
    case 0:
        emit(w,FTG_E6C0,0,0,0);
        w->g[1]=flag?(PS1_KSEG0_BASE + 0x12e4dcu):(PS1_KSEG0_BASE + 0x12e60cu);
        put32(w->rec,0xa4,flag?(PS1_KSEG0_BASE + 0x12e740u):(PS1_KSEG0_BASE + 0x12e790u));
        put32(w->rec,0x24,w->g[2]);put32(w->rec,0x28,w->g[3]);
        w->rec[11]=0;put32(w->rec,12,0);w->rec[10]=1;w->rec[4]++;break;
    case 1:
        emit(w,FTG_42238,PW,0,0);if(!ready)break;
        w->player[8]=3;w->player[9]=0;w->player[0x448]=0x30;w->rec[4]++;break;
    case 2:
        if(w->rec[8]!=255) {
            emit(w,FTG_DE84,0,0,0);
            if(cd_ready && (w->rec[10]&1)) {emit(w,FTG_53AA4,0,0,0);emit(w,FTG_ENQ2,0,1,0);}
            else {emit(w,CALLBACK_EVENT,REC,0,0);emit(w,FTG_EC0C,0,0,0);emit(w,FTG_F070,0,0,0);break;}
        }
        w->rec[4]++;break;
    case 3:
        if(w->g[4]&0x08000000)break;
        emit(w,FTG_D854,16,0,0);w->rec[4]++;break;
    case 4:
        if(w->g[5]&255)break;
        emit(w,FTG_A008,7,0,0);w->rec[4]++;break;
    case 5: {
        unsigned i;static const u32 xyz[]={0x07380000,0xffff0000,0x12e30000};
        w->g[6]=(w->g[6]&0xffffff00)|1;
        for(i=0;i<3;i++){put32(w->player,0x428+4*i,xyz[i]);put32(w->player,0x1c+4*i,xyz[i]);}
        put16(w->player,0x442,100);put16(w->player,0x56,100);
        emit(w,FTG_30150,PW+0x428,PW+0x438,0);emit(w,FTG_30150,PW+0x1c,PW+0x14,0);
        w->player[9]++;w->player[0]|=2;
        camera_values[0]=sext(get16(w->player,0x14));camera_values[1]=sext(get16(w->player,0x16))-150;camera_values[2]=sext(get16(w->player,0x18));
        emit(w,RESTORE,0,0,0);
        camera_values[3]=600;camera_values[4]=(sext(get16(w->player,0x56))-0x824)&4095;camera_values[5]=0;
        w->rec[0]=0;
        if(!(w->rec[10]&16))emit(w,FREE_A,(get32(w->rec,0x24)&0x1fffff),0,0);
        if(!(w->rec[10]&32))emit(w,FREE_B,(get32(w->rec,0x28)&0x1fffff),0,0);
        w->g[7]=(w->g[7]&65535)|0x007f0000;emit(w,FTG_42314,PW,0,0);break;
    }
    }
}
void functest_st05_St05_finish_title_player_handoff(void) {
    Image saved,now;u8 saved_table[8],camera[0x80];unsigned i,variant;
    FtGenHook *old_gen=ft_gen_hook;FtFlagQuery *old_query=ft_hook_Sce_flag_test;
    FtVoidHook *old_restore=ft_hook_camera_end_restore;FtPoolHook *old_pool=ft_hook_pool;FtFree *old_free=ft_hook_Pool_defer_class20_free;
    int old_st1a=ft_st1a_wrap,old_st08=ft_st08_wrap;
    snapshot(&saved);memcpy(saved_table,ps1ram+TABLE,8);memcpy(camera,ps1ram+0xa3970,sizeof camera);
    put32(ps1ram,TABLE+4,CALLBACK);pc_r4_install(&table);
    ft_gen_hook=generic;ft_hook_Sce_flag_test=query;ft_hook_camera_end_restore=restore;
    ft_hook_pool=free_pool;ft_hook_Pool_defer_class20_free=free_object;ft_st1a_wrap=1;ft_st08_wrap=1;
    for(stage=0;stage<256;stage++)for(variant=0;variant<256;variant++) {
        memset(ps1ram+REC,0xa5,sizeof(StgRec));memset(ps1ram+PW,0x69,sizeof(PL_WORK));
        ps1ram[REC+4]=stage;ps1ram[REC+8]=(variant&1)?255:0; /* PS1-layout */
        ps1ram[REC+10]=((variant&2)?1:0)|((variant&64)?16:0)|((variant&128)?32:0); /* PS1-layout */
        put32(ps1ram,REC+0xa4,(PS1_KSEG0_BASE + 0x1b0000u));put32(ps1ram,REC+0x24,(PS1_KSEG0_BASE + 0x1c0000u));put32(ps1ram,REC+0x28,(PS1_KSEG0_BASE + 0x1c0100u));
        ps1ram[PW+9]=(variant&4)?255:0; /* PS1-layout */
        for(i=0;i<8;i++)put32(ps1ram,globals[i],0);
        put32(ps1ram,globals[2],(PS1_KSEG0_BASE + 0x1c0200u));put32(ps1ram,globals[3],(PS1_KSEG0_BASE + 0x1c0300u));
        put32(ps1ram,globals[4],(variant&8)?0x08000000:0);ps1ram[globals[5]]=(variant&16)?1:0;
        flag=(variant>>2)&1;ready=(variant>>3)&1;cd_ready=(variant>>4)&1;mutation=(variant>>5)&1;
        snapshot(&wanted);model(&wanted);cursor=0;
        st05__St05_finish_title_player_handoff((StgRec *)(ps1ram+REC));snapshot(&now);
        FT_CHECK(cursor==nevent);FT_CHECK(memcmp(&now,&wanted,sizeof now)==0);
        if(stage==5) {for(i=0;i<3;i++)FT_CHECK(get32(ps1ram,0xa39c0+4*i)==camera_values[i]);
            for(i=0;i<3;i++)FT_CHECK(get32(ps1ram,0xa397c+4*i)==camera_values[i+3]);}
    }
    ft_gen_hook=old_gen;ft_hook_Sce_flag_test=old_query;ft_hook_camera_end_restore=old_restore;
    ft_hook_pool=old_pool;ft_hook_Pool_defer_class20_free=old_free;ft_st1a_wrap=old_st1a;ft_st08_wrap=old_st08;pc_r4_install(NULL);
    memcpy(ps1ram+REC,saved.rec,sizeof saved.rec);memcpy(ps1ram+PW,saved.player,sizeof saved.player);
    for(i=0;i<8;i++)put32(ps1ram,globals[i],saved.g[i]);
    memcpy(ps1ram+TABLE,saved_table,8);memcpy(ps1ram+0xa3970,camera,sizeof camera);
}
