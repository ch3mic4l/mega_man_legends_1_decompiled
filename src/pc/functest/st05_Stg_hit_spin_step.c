/* DATA-OK: synthetic complete PS1 RAM. Independent asm model of signed
 * branches, truncating stores, ordered calls and post-call reloads.
 * Raw offsets below are PS1-layout accesses within complete synthetic RAM. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st05__Stg_hit_spin_step(StgRec *);
#define REC 0x1D0000u
#define HBASE (PS1_KSEG0_BASE+0x12000u)
#define DISPATCH 900
#define MOVE 901
#define ROT 902
#define SCALE 903
#define SOUND 904
#define EFFECT 905
static u8 initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE],*ram;
static u32 seed=0x25880;
static u32 rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static u16 h(u32 o){u16 v;memcpy(&v,ram+o,2);return v;}
static u32 w(u32 o){u32 v;memcpy(&v,ram+o,4);return v;}
static void sh(u32 o,u32 v){u16 x=(u16)v;memcpy(ram+o,&x,2);}
static void sw(u32 o,u32 v){memcpy(ram+o,&v,4);}
static u32 off(const void *p){return (u32)((const u8 *)p-ps1ram);}
static u32 hash(void){u32 x=0,i;for(i=0;i<0x500;i++)x=x*33+ram[REC+i];return x;}
typedef struct {int kind;u32 a[12],hash;} Event;
static Event logs[2][20];
static int which,nlog,mutate;
static void ev(int kind,u32 a,u32 b,u32 c,u32 d,u32 e,u32 f,u32 g,u32 j,u32 k,u32 l,u32 m,u32 n){
    Event v={kind,{a,b,c,d,e,f,g,j,k,l,m,n},hash()};
    if(nlog<20){logs[which][nlog]=v;}
    nlog++;
    if(mutate&&kind==DISPATCH){ram[REC+11]^=1;ram[REC+3]^=1;sw(REC+0xBC,w(REC+0xBC)^0x02000000);}
    if(mutate&&kind==FTG_ST05_25FBC){ram[REC+3]=2;sh(REC+0x44,0x123);}
    if(mutate&&kind==FTG_53A08){ram[REC+14]=9;sw(REC+0xBC,w(REC+0xBC)|0x02000000);}
    if(mutate&&kind==FTG_ST05_267B0)ram[REC+14]=0;
    if(kind==MOVE){sh(REC+22,h(REC+22)+3);if(mutate)sh(REC+0x56,0x8765);}
    if(kind==ROT){sw(REC+0x8C,w(REC+0x54)^0x12345678);if(mutate)sh(REC+0x56,0x4321);}
    if(kind==SCALE){sw(REC+0x90,0x23456789);if(mutate){sh(REC+0x64,0xFFFF);sw(REC+0xCC,0xFFFFFFFE);}}
    if(mutate&&kind==FTG_51B68){sh(REC+0x56,0xFEDC);sh(REC+20,h(REC+20)+7);}
    if(mutate&&kind==FTG_RSIN){ram[REC+1]^=1;sh(REC+24,h(REC+24)+9);}
    if(kind==EFFECT)sw(REC+0xBC,0xDEADBEEF);
}
#define E(k,a,b,c,d) ev(k,a,b,c,d,0,0,0,0,0,0,0,0)
static long long hook(int k,long long a,long long b,long long c){
    if(k==FTG_53A08||k==FTG_E3F0||k==FTG_RSIN||k==FTG_RCOS)E(k,(u32)a,(u32)b,(u32)c,0);
    else if(k==FTG_51B68)E(k,off((void *)(intptr_t)a),(u32)b,(u32)c,(u32)((unsigned long long)c>>32));
    else E(k,off((void *)(intptr_t)a),(u32)b,(u32)c,0);
    return 0;
}
static void handler(StgRec *a){E(DISPATCH,off(a),0,0,0);}
static const Ps1FnEntry entries[]={{HBASE,(void (*)(void))handler}};
static const char *const names[]={"ovlbig3_st05_handler"};
static const Ps1FnTable table={entries,names,1,NULL,0};
static void move(u8 *a,s32 b,s32 c,s32 d){E(MOVE,off(a),(u32)b,(u32)c,(u32)d);}
static void rot(SVECTOR *a,MATRIX *b){E(ROT,off(a),off(b),0,0);}
static MATRIX *scale(MATRIX *a,VECTOR *b){E(SCALE,off(a),(u32)b->vx,(u32)b->vy,(u32)b->vz);return a;}
static void sound(s16 a,void *b){E(SOUND,(u32)(s32)a,off(b),0,0);}
static s32 effect(u8 *a,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 j,s32 k){
    /* PS1-layout: both words of the eight-byte position argument. */
    u32 v0,v1;memcpy(&v0,a,4);memcpy(&v1,a+4,4);
    ev(EFFECT,0,(u32)b,(u32)c,(u32)d,(u32)e,off(f),(u32)g,(u32)j,(u32)k,v0,v1,0);return 7;
}
static void model(void){
    u32 hit,spin,decay,pos0,pos1;int phase,sound_id,life,cd,dy;u16 heading;
    E(DISPATCH,REC,0,0,0);
    if(ram[REC+11]&&ram[REC+3]==0){E(FTG_ST05_25FBC,REC,0,0,0);E(FTG_ST05_25FF8,REC,0,0,0);goto moving;}
    hit=w(REC+0xBC);
    if((hit&0x28000000)==0x08000000&&(hit<<8)){
        sw(REC+0xCC,w(REC+0xCC)+256);
        if(!(w(0x98A58)&0x08000000)){
            phase=(s8)ram[REC+15];
            if(ram[REC+3]==0){
                sound_id=ram[0x1323A0+phase];life=ram[REC+12]-1;ram[REC+12]=(u8)life;
                /* Signed multiply-high sequence computes truncating remainder. */
                ram[REC+15]=(u8)((phase+1)-((phase+1)/6)*6);
                if((u8)life==0){sound_id=0;sh(REC+0x58,0);ram[REC+11]=1;}
            }else{
                sound_id=ram[0x1323A8+phase];ram[REC+15]=(u8)((phase+1)-((phase+1)/4)*4);E(FTG_E3F0,28,0,0,0);
            }
            if(sound_id)E(FTG_53A08,0,(u32)sound_id,0,0);
        }
    }
    cd=(s8)ram[REC+14];
    if(cd){
        if(cd>=9){sh(REC+0x56,h(REC+0x56)+h(0x132390+2*(cd&7)));E(FTG_ST05_267B0,REC,0,0,0);}
        ram[REC+14]--;
    }else if(w(REC+0xBC)&0x02000000){
        dy=(s16)h(0xB51C6)-(s16)h(REC+22);if(dy<0)dy=-dy;
        if(dy<16){
            if(ram[REC+3]==0){ram[REC+12]--;if(!ram[REC+12]){sh(REC+0x58,0);ram[REC+11]=1;}else ram[REC+14]=24;}
            else ram[REC+14]=24;
            E(SOUND,0x189,REC+20,0,0);
        }
    }
moving:
    E(MOVE,REC,(u32)(s32)(s16)h(REC+0x44),0,0);memcpy(ram+REC+0xAC,ram+REC+20,8);
    heading=h(REC+0x56);sh(REC+0x56,heading+(w(REC+0xCC)&4095));E(ROT,REC+0x54,REC+0x8C,0,0);E(SCALE,REC+0x8C,512,512,512);
    decay=(u32)(s32)(s16)h(REC+0x64);spin=w(REC+0xCC);sw(REC+0xCC,decay<spin?spin-decay:0);sh(REC+0x56,heading);
    E(FTG_51B68,REC,1,0xFFFFFFFF,0x01000008);heading=h(REC+0x56);
    pos0=w(REC+20);pos1=w(REC+24);pos0=(pos0&65535)|((u32)(u16)((pos0>>16)-80)<<16);
    E(FTG_RSIN,(u32)(s32)(s16)heading,0,0,0);E(FTG_RCOS,(u32)(s32)(s16)heading,0,0,0);
    ev(EFFECT,0,128,0,0x8000,ram[REC+1],REC+0xBC,0x08880000,0,128,pos0,pos1,0);sw(REC+0xBC,0);
}
void functest_st05_Stg_hit_spin_step(void){
    static const u32 hits[]={0,0x08000000,0x08000001,0x0A000001,0x28000001,0x02000000,0xFFFFFFFF};
    static const u16 halves[]={0,1,0xFF,0x100,0x7FFF,0x8000,0xFFFF};
    static const u8 bytes[]={0,1,2,8,9,24,127,128,255};
    static const s16 dy[]={-32768,-17,-16,-15,0,15,16,17,32767};
    u8 *save=malloc(PS1_RAM_SIZE);u32 i,j;int want;
    FtGenHook *old_gen=ft_gen_hook;int old_fade_wrap=ft_st05_fade_wrap;
    FT_CHECK(save!=NULL);if(!save)return;memcpy(save,ps1ram,PS1_RAM_SIZE);
    pc_r4_install(&table);ft_gen_hook=hook;ft_st05_fade_wrap=1;ft_hook_debris=hook;ft_hook_Actor_move_by_heading=move;ft_hook_RotMatrixYXZ=rot;ft_hook_ScaleMatrix=scale;ft_hook_Sound_queue_command_at=sound;ft_hook_Nearobj_append_single=effect;
    for(i=0;i<3024;i++){
        ram=initial;memset(ram,0xA6,PS1_RAM_SIZE);for(j=0;j<0x500;j++)ram[REC+j]=(u8)rnd();
        sw(0x1323C0+(i%3)*4,HBASE);ram[REC+9]=(u8)(i%3);ram[REC+3]=(u8)(i%3);ram[REC+11]=(u8)(i%5==0);
        ram[REC+12]=bytes[(i/3)%9];ram[REC+14]=bytes[(i/7)%9];ram[REC+15]=bytes[(i/11)%9];
        for(j=0;j<0x110;j++)ram[0x132320+j]=(u8)(j%5?j:0);
        for(j=0;j<8;j++){sh(0x132390+2*j,rnd());}
        sw(0x1323C0+(i%3)*4,HBASE);
        sw(REC+0xBC,hits[(i/2)%7]);sw(0x98A58,i&4?0x08000000:0);sh(REC+22,0);sh(0xB51C6,(u32)(s32)dy[(i/13)%9]);
        sh(REC+0x44,halves[(i/5)%7]);sh(REC+0x64,halves[(i/17)%7]);sw(REC+0xCC,i%3?rnd():0xFFFFFF80);mutate=i%4==0;
        memcpy(expected,initial,PS1_RAM_SIZE);ram=expected;which=0;nlog=0;memset(logs,0,sizeof logs);model();want=nlog;
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;which=1;nlog=0;st05__Stg_hit_spin_step((StgRec *)(ps1ram+REC));
        FT_CHECK(nlog==want);FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);FT_CHECK(memcmp(expected,ps1ram,PS1_RAM_SIZE)==0);
    }
    ft_gen_hook=old_gen;ft_st05_fade_wrap=old_fade_wrap;ft_hook_debris=NULL;ft_hook_Actor_move_by_heading=NULL;ft_hook_RotMatrixYXZ=NULL;ft_hook_ScaleMatrix=NULL;ft_hook_Sound_queue_command_at=NULL;ft_hook_Nearobj_append_single=NULL;pc_r4_install(NULL);memcpy(ps1ram,save,PS1_RAM_SIZE);free(save);
}
