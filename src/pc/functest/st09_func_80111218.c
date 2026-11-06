/* DATA-OK: synthetic actor/player and box coordinates. Assembly model covers
 * states 0/1/default, both heading/cone arms, signed half-box coordinates,
 * division by 12, sound bit and wrapped signed countdown expiry. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__func_80111218(StgRec *);
extern u16 D_8011E1CC[],D_8011E1F0[];
#define REC 0x140000u
#define PW 0xB51B0u
#define SIZE 0x620u
static u8 expected[SIZE];
static unsigned phase, state, mode, soundbit, far_box;
static s32 cone_result,turn_result;
static void p16(unsigned o,u16 v) { memcpy(expected+16+o,&v,2); }
static u16 g16(unsigned o) { u16 v;memcpy(&v,expected+16+o,2);return v; }
static void poke(unsigned o,u8 v) { expected[16+o]=ps1ram[REC+o]=v; }
static void image(void) { FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0); }
static s32 cone(VECTOR *a,s32 h,s32 lim,VECTOR *p,s32 yaw,s32 radius) {
    image();FT_CHECK(phase==0 && a==(VECTOR *)(ps1ram+REC+0x1C) && h==(s16)g16(0x56) && lim==0x400 && p==(VECTOR *)(ps1ram+PW+0x1C) && yaw==-32767 && radius==0x800);
    far_box=(h>0x800)?cone_result==0:cone_result!=0;
    if(mode) { poke(0x56,0xFF);poke(0x57,0xF7);poke(0xA4,(u8)soundbit); }
    phase++;return cone_result;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 h,s32 lim) {
    u16 *box=far_box?D_8011E1F0:D_8011E1CC;
    image();FT_CHECK(phase==1 && a==(SVECTOR *)(ps1ram+REC+0x14) && h==(s16)g16(0x56) && lim==0x800);
    FT_CHECK((u16)b->vx==(u16)(box[0]+((s16)box[2]>>1)) && b->vy==0 && (u16)b->vz==(u16)(box[1]+((s16)box[3]>>1)));
    if(mode) { poke(0x56,0xFD);poke(0x57,0x07);poke(0xA4,(u8)soundbit);poke(0x66,0x55);poke(0x4E4,0x77);poke(0x4E8,0x66); }
    p16(0x66,(u16)(turn_result/12));p16(0x4E4,12);p16(0x4E8,0);phase++;
    p16(0x56,(g16(0x56)+g16(0x66))&0xFFF);
    return turn_result;
}
static void sound(s16 n,void *p) {
    image();FT_CHECK((phase==2 || (phase==0&&state==1)) && n==0xC8 && p==ps1ram+REC+0x14);
    if(mode) { poke(0x4E4,1);poke(0x4E5,0);poke(0x56,1);poke(0x57,8); }
    phase=3;
}
static void finish(void) {
    u16 t=(u16)(g16(0x4E4)-1);p16(0x4E4,t);
    if((s16)t<=0) { p16(0x56,(s16)g16(0x56)>0x800?0xC00:0x400);p16(0x4E0,g16(0x4E0)|1); }
}
void functest_st09_func_80111218(void) {
    static const u8 states[]={0,1,2,255};
    static const u16 hs[]={0,0x7FF,0x800,0x801,0xFFF,0x8000,0xFFFF};
    static const u16 ts[]={0,1,2,12,0x7FFF,0x8000,0x8001,0xFFFF};
    static const s32 turns[]={-32768,-25,-12,-11,-1,0,1,11,12,25,32767,0x12345678};
    u8 saved[SIZE],player_saved[0x60];u16 boxes_saved[8];unsigned s,h,t,b,m,i;u16 y=0x8001;
    memcpy(saved,ps1ram+REC-16,SIZE);memcpy(player_saved,ps1ram+PW,sizeof(player_saved));
    memcpy(boxes_saved,D_8011E1CC,8);memcpy(boxes_saved+4,D_8011E1F0,8);
    ft_hook_func_80031DCC=cone;ft_hook_func_80031BEC=turn;ft_hook_func_8001A050=sound;
    for(i=0;i<4;i++) { D_8011E1CC[i]=(u16)(0xFFF1+i*0x2337);D_8011E1F0[i]=(u16)(0x8001+i*0x3571); }
    D_8011E1F0[3]=0x8001; /* Negative, odd Z extent: arithmetic half rounds down. */
    memcpy(ps1ram+PW+0x56,&y,2);
    for(s=0;s<4;s++)for(h=0;h<7;h++)for(t=0;t<12;t++)for(b=0;b<4;b++)for(m=0;m<2;m++) {
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*43+s*17+h*23+t*31);
        state=states[s];mode=m;cone_result=(b&2)?-1:0;turn_result=turns[t];soundbit=(b&1)?0x81:0x80;phase=0;
        expected[16+10]=(u8)state;expected[16+0xA4]=(u8)soundbit;p16(0x56,hs[h]);p16(0x66,(u16)turn_result);p16(0x4E4,ts[t%8]);
        memcpy(ps1ram+REC-16,expected,SIZE);
        if(state==0) { expected[16+10]=1;expected[16+0xAC]=3; }
        else if(state==1) p16(0x56,(g16(0x56)+g16(0x66))&0xFFF);
        st09__func_80111218((StgRec *)(ps1ram+REC));
        if(state<=1) { FT_CHECK(phase==((soundbit&1)?3u:state==0?2u:0u));finish(); }
        else FT_CHECK(phase==0);
        image();
    }
    ft_hook_func_80031DCC=NULL;ft_hook_func_80031BEC=NULL;ft_hook_func_8001A050=NULL;
    memcpy(ps1ram+REC-16,saved,SIZE);memcpy(ps1ram+PW,player_saved,sizeof(player_saved));
    memcpy(D_8011E1CC,boxes_saved,8);memcpy(D_8011E1F0,boxes_saved+4,8);
}
