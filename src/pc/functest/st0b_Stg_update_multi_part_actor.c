/* DATA-OK: synthetic RAM, fields and dispatch tables, no game bytes.
 * Independent asm model: lbu/lh/lhu/lw, ordered block copies, jal argument
 * records and callback mutations. All raw offsets are PS1-layout accesses
 * into complete synthetic RAM and complete records. */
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
void __real_st0b__Stg_update_multi_part_actor(StgRec *); /* the production function (a FUNCTEST_OVL_DOUBLES entry: st0b__Stg_update_multi_part_actor is the hook double) */
#define REC 0x1D0000u
#define CHILD 0x1D1000u
#define HBASE (PS1_KSEG0_BASE+0x12000u)
#define KH 1000
#define KCONE 1004
#define KMOVE 1005
#define KFX 1006
static u8 initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE];
static u8 scratch_expected[PS1_SCRATCH_SIZE],*ram,*scratch;
static u32 seed=0x48FC;
static u32 rnd(void) {seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static u16 h(u32 o){u16 v;memcpy(&v,ram+o,2);return v;}
static u32 w(u32 o){u32 v;memcpy(&v,ram+o,4);return v;}
static void sh(u32 o,u32 v){u16 a=(u16)v;memcpy(ram+o,&a,2);}
static void sw(u32 o,u32 v){memcpy(ram+o,&v,4);}
static u32 off(const void *p){return (u32)((const u8 *)p-ps1ram);}
static u32 child(void){return w(REC+0x450)&(PS1_RAM_SIZE-1);}
static u32 hash(void){u32 a=0,i;for(i=0;i<0x500;i++)a=a*33+ram[REC+i];for(i=0;i<0x500;i++)a=a*33+ram[CHILD+i];return a;}
typedef struct {int kind;u32 args[9],hash;} Event;
static Event logs[2][40];
static int which,nlog,mutate,cone_result;
static u32 random_result;
static void event(int kind,u32 a,u32 b,u32 c,u32 d,u32 e,u32 f,u32 g,u32 j,u32 k){
    Event ev={kind,{a,b,c,d,e,f,g,j,k},hash()};
    if(nlog<40)logs[which][nlog]=ev;
    nlog++;
    if(mutate && kind==FTG_ST0B_6550){ram[REC+0xAC]++;sh(REC+0x380,h(REC+0x380)^0x22);}
    if(mutate && kind>=KH && kind<KH+3){sh(REC+0x380,h(REC+0x380)^0x435);ram[REC+9]^=2;ram[REC+0xAC]++;}
    if(kind==KMOVE){sh(a+2,h(a+2)-2);sw(b,w(b)^0x87654321u);if(mutate)sw(REC+0x450,PS1_KSEG0_BASE+CHILD+0x1000);}
    if(kind==KFX)ram[f]^=(u8)k;
    if(mutate && kind==FTG_53A08){ram[REC+13]=(u8)(b==16?3:b==14?1:0);sh(REC+0x458,h(REC+0x458)&~7);}
}
#define EV(k,a,b,c) event(k,a,b,c,0,0,0,0,0,0)
static long long hook(int kind,long long a,long long b,long long c){
    if(kind==FTG_RAND||kind==FTG_D4C0)EV(kind,0,0,0);
    else if(kind==FTG_53A08)EV(kind,(u32)a,(u32)b,(u32)c);
    else EV(kind,off((void *)(intptr_t)a),(u32)b,(u32)c);
    return kind==FTG_RAND?random_result:1;
}
static s32 cone(SVECTOR *a,s32 b,s32 c,SVECTOR *d,s32 e,s32 f){event(KCONE,off(a),(u32)b,(u32)c,off(d),(u32)e,(u32)f,0,0,0);return cone_result;}
static void move(s16 *a,s32 *b,s32 c,s32 d,s32 e,s32 f){event(KMOVE,off(a),off(b),(u32)c,(u32)d,(u32)e,(u32)f,0,0,0);}
static s32 fx(u8 *a,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 j,s32 k){event(KFX,off(a),(u32)b,(u32)c,(u32)d,(u32)e,off(f),(u32)g,(u32)j,(u32)k);return 0;}
static void handler0(StgRec *a){EV(KH,off(a),0,0);}
static void handler1(StgRec *a){EV(KH+1,off(a),0,0);}
static void handler2(StgRec *a){EV(KH+2,off(a),0,0);}
static const Ps1FnEntry entries[]={{HBASE,(void (*)(void))handler0},{HBASE+4,(void (*)(void))handler1},{HBASE+8,(void (*)(void))handler2}};
static const char *const names[]={"ovlbig2_h0","ovlbig2_h1","ovlbig2_h2"};
static const Ps1FnTable table={entries,names,3,NULL,0};
static void dispatch(u32 slot){EV(KH+(w(slot)-HBASE)/4,REC,0,0);}
static void cp(u32 dst,u32 src,u32 bytes){u8 temp[16];memcpy(temp,ram+src,bytes);memcpy(ram+dst,temp,bytes);}
static void emit(u32 dst,u32 src,u32 width,int lower,int last){cp(REC+dst,REC+src,8);if(lower)sh(REC+dst+2,h(REC+dst+2)-64);event(KFX,REC+dst,width,0,0x8000,ram[REC+1],REC+dst+8,0x04080000,0,(u32)last);}
static void model(void){
    u32 i,p,index; s32 y;
    ram[REC+0xAD]=ram[REC+0xAC];cp(REC+44,REC+20,8);cp(REC+52,REC+28,16);cp(REC+92,REC+84,8);
    if(h(REC+0x380)&0x4000)for(i=0;i<9;i++)sh(REC+0x186+8*i,0x4210);else sh(REC+0x15E,0x4210);
    sh(child()+0x15E,0x4210);EV(FTG_RAND,0,0,0);sh(REC+0x382,random_result);EV(FTG_D4C0,0,0,0);
    if(h(REC+0x380)&64)EV(FTG_ST0B_6550,REC,0,0);
    if(h(REC+0x380)&0x1000){event(KCONE,REC+20,(u32)(s32)(s16)h(REC+0x56),32,0xB51C4,(u32)(s32)(s16)h(0xB5206),0x800,0,0,0);if(cone_result)sh(REC+0x380,(h(REC+0x380)&0xEFFF)|2);}
    sh(REC+0x56,(h(REC+0x56)-2)&4095);index=w(REC+0x44C);sw(REC+0x44C,index+1);
    y=(s8)(h(0xBBCF8+2*index)>>8)-1;sh(REC+22,(u32)y);sw(REC+32,(u32)y*65536u);sw(REC+0x44C,w(REC+0x44C)&63);
    dispatch(0x11AB08+4*ram[REC+9]);
    for(i=0;i<2;i++){ram[REC+0x38E]=(u8)i;if(h(REC+0x380)&(16u<<i))dispatch(0x11AB30+4*ram[REC+0x424+8*i]);}
    if(h(REC+0x380)&2)dispatch(0x11AB40+4*ram[REC+0x43C]);
    if(h(REC+0x380)&1024)dispatch(0x11AB38+4*ram[REC+0x434]);
    if(h(REC+0x380)&1){ram[REC+9]=ram[REC+9]?0:2;sh(REC+10,0);sh(REC+0x380,h(REC+0x380)&~1);}
    if(h(REC+0x38C))sh(REC+0x38C,h(REC+0x38C)-1);
    if(h(REC+0x38A))sh(REC+0x38A,h(REC+0x38A)-1);
    if(h(REC+0x380)&512){if(ram[REC+0xAD]!=ram[REC+0xAC])EV(FTG_2304,REC,ram[REC+0xAC],0);else EV(FTG_2538,REC,0,0);{u16 a=h(REC+0x428),b=h(REC+0x430);memcpy(scratch+0x16A,&a,2);memcpy(scratch+0x162,&b,2);}}
    else EV(FTG_33A28,REC,0,0);
    EV(FTG_346C,REC,0,0);EV(FTG_51B68,REC,1,0);
    if(ram[REC]&1){
        p=child();if(h(REC+0x380)&2)ram[p]|=2;else ram[p]&=~2;
        cp(child()+20,REC+20,8);cp(child()+28,REC+28,16);
        if(h(REC+0x380)&2){sh(child()+0x56,h(REC+0x56));p=child();event(KMOVE,p+20,p+28,(u32)(s32)(s16)h(REC+0x56),(u32)((s16)h(0x11AB54)*16),(u32)((s16)h(0x11AB56)*16),(u32)((s16)h(0x11AB58)*16),0,0,0);cp(REC+0x410,child()+20,8);sh(REC+0x412,h(child()+22)-64);event(KFX,REC+0x410,96,0,0x8000,ram[REC+1],REC+0x418,0x04080000,0,128);}
        if(h(REC+0x380)&4)emit(0x390,0x1A0,160,0,0);
        if(h(REC+0x380)&8)emit(0x3A4,0x1B0,160,0,0);
        if(h(REC+0x380)&16)emit(0x3E8,0x1C0,96,1,0);
        if(h(REC+0x380)&32)emit(0x3FC,0x1B8,96,1,0);
    }
    if((s8)ram[REC+14] && (s32)w(0x98A58)>=0){
        if(!(h(REC+0x458)&8)&&(s8)ram[REC+13]>=4){sh(REC+0x458,h(REC+0x458)|15);EV(FTG_53A08,4,16,0);sh(REC+0x380,h(REC+0x380)&~0x2000);}
        if(!(h(REC+0x458)&4)&&(s8)ram[REC+13]==3){sh(REC+0x458,h(REC+0x458)|7);EV(FTG_53A08,4,14,0);}
        if(!(h(REC+0x458)&2)&&(s8)ram[REC+13]==1){sh(REC+0x458,h(REC+0x458)|3);EV(FTG_53A08,4,10,0);}
        if(!(h(REC+0x458)&1)&&(s8)ram[REC+13]==0){sh(REC+0x458,h(REC+0x458)|1);EV(FTG_53A08,4,13,0);}
    }
    EV(FTG_ST0B_6E4C,REC,0,0);
}
void functest_st0b_Stg_update_multi_part_actor(void){
    u8 *save=malloc(PS1_RAM_SIZE),saved_scratch[PS1_SCRATCH_SIZE];u32 i,j,k;int want;
    FT_CHECK(save!=NULL);if(!save)return;memcpy(save,ps1ram,PS1_RAM_SIZE);memcpy(saved_scratch,g_scratch,sizeof saved_scratch);
    ft_gen_hook=hook;ft_hook_Bearing_in_opposed_windows_svec=cone;ft_hook_Position_add_rotated_offset=move;ft_hook_Nearobj_append_single=fx;pc_r4_install(&table);
    for(i=0;i<1600;i++){
        ram=initial;for(j=0;j<PS1_RAM_SIZE;j++)ram[j]=(u8)(j*13u+i);
        sw(REC+0x450,PS1_KSEG0_BASE+(i%13==0?REC:CHILD));sw(REC+0x44C,i%64);ram[REC+9]=(u8)(i%8);
        sh(REC+0x380,i<32?1u<<(i%16):rnd());sh(REC+0x38A,i%7==0?0:i%7==1?0x8000:rnd());sh(REC+0x38C,i%5==0?0:rnd());
        sh(REC+0x458,i%3?0:rnd());ram[REC+13]=(u8)(i%11==0?255:i%6);ram[REC+14]=(u8)(i%3);ram[REC]=(u8)(i&1);
        sw(0x98A58,i%5==0?PS1_KSEG0_BASE:rnd()&0x7FFFFFFFu);
        for(j=0;j<8;j++)sw(0x11AB08+j*4,HBASE+4*(j%3));
        for(j=0;j<2;j++){sw(0x11AB30+4*j,HBASE+4*j);sw(0x11AB38+4*j,HBASE+4*((j+1)%3));}
        for(j=0;j<5;j++)sw(0x11AB40+j*4,HBASE+4*(j%3));
        ram[REC+0x424]=(u8)(i&1);ram[REC+0x42C]=(u8)((i>>1)&1);ram[REC+0x434]=(u8)((i>>2)&1);ram[REC+0x43C]=(u8)(i%5);
        mutate=(int)(i%3==0);cone_result=(int)(i&1);random_result=rnd();
        memcpy(expected,initial,PS1_RAM_SIZE);memset(logs,0,sizeof logs);memset(scratch_expected,0xA6,sizeof scratch_expected);ram=expected;scratch=scratch_expected;which=0;nlog=0;model();want=nlog;
        memcpy(ps1ram,initial,PS1_RAM_SIZE);memset(g_scratch,0xA6,PS1_SCRATCH_SIZE);ram=ps1ram;scratch=g_scratch;which=1;nlog=0;
        __real_st0b__Stg_update_multi_part_actor((StgRec *)(ps1ram+REC));
        FT_CHECK(nlog==want);FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
        k=0;while(k<PS1_RAM_SIZE&&expected[k]==ps1ram[k])k++;FT_CHECK(k==PS1_RAM_SIZE);FT_CHECK(memcmp(scratch_expected,g_scratch,PS1_SCRATCH_SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_Bearing_in_opposed_windows_svec=NULL;ft_hook_Position_add_rotated_offset=NULL;ft_hook_Nearobj_append_single=NULL;pc_r4_install(NULL);
    memcpy(ps1ram,save,PS1_RAM_SIZE);memcpy(g_scratch,saved_scratch,sizeof saved_scratch);free(save);
}
