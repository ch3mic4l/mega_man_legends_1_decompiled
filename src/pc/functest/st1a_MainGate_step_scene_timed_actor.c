/* DATA-OK: synthetic actor and scene records. The assembly model covers states
 * 0..7/default, every message case and fallthrough, state increments, the
 * fA4 equality gate, and the final unsigned animation comparison. Complete
 * images at call boundaries check the motion copies and all stores. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st1a__MainGate_step_scene_timed_actor(ObjHdr *);
extern u8 D_800C4C48[];
#define BASE 0x140000u
#define SIZE 0x560u
/* PS1-layout: inline cursor +0x4E0, signed halfword +0x4E2, scene bytes +9/+0x10. */
static u8 expected[SIZE],shots[8][SIZE],scene[0x20],scene_shots[8][0x20],saved[PS1_RAM_SIZE];
static long long args[8][3];
static int kinds[8],count,cursor;
static unsigned mode;
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static s32 g32(const u8 *p,unsigned o) { s32 v; memcpy(&v,p+o,4); return v; }
static void effect(u8 *p,u8 *s,int k) {
    if(k==FTG_ST1A_4B70) {
        p[0xAC]=(u8)(0xE0+mode); p[0xAD]=(u8)(mode&1?p[0xAC]:(p[0xAC]^0x80)); /* PS1-layout */
        p16(p,0x4E2,mode&2?0x7FFF:0x8001); return;
    }
    if(mode&2) {
        p[8]=255; p[0xAC]^=0x80; p[0xAD]^=0x4B; /* PS1-layout */
        if(k==FTG_ST1A_4B20 || k==FTG_ST1A_4B48) { s[9]=0x1D; p32(s,0x10,1); } /* PS1-layout */
    }
}
static void emit(int k,long long b,long long c) {
    kinds[count]=k; args[count][0]=(intptr_t)(ps1ram+BASE); args[count][1]=b; args[count][2]=c;
    memcpy(shots[count],expected,SIZE); memcpy(scene_shots[count],scene,sizeof(scene));
    effect(expected,scene,k); count++;
}
static long long hook(int k,long long a,long long b,long long c) {
    FT_CHECK(cursor<count); if(cursor>=count) return 0;
    FT_CHECK(k==kinds[cursor] && a==args[cursor][0] && b==args[cursor][1] && c==args[cursor][2]);
    FT_CHECK(memcmp(ps1ram+BASE,shots[cursor],SIZE)==0 && memcmp(D_800C4C48,scene_shots[cursor],sizeof(scene))==0);
    effect(ps1ram+BASE,D_800C4C48,k); cursor++; return 0;
}
static void script(int k,int row) { emit(k,(intptr_t)(ps1ram+BASE+0x4E0),row); }
static void model(void) {
    unsigned state=expected[8]; s32 message=g32(scene,0x10);
    memcpy(expected+0x2C,expected+0x14,8); memcpy(expected+0x34,expected+0x1C,16);
    memcpy(expected+0x5C,expected+0x54,8); expected[0xAD]=expected[0xAC];
    if(state==0) emit(FTG_ST1A_4A7C,(intptr_t)(ps1ram+BASE+0x4E0),0);
    else if(state==1) {
        expected[0xAD]=255;
        if(scene[9]==0x1B && message==5) { script(FTG_ST1A_4B48,2); expected[8]++; }
    } else if(state==2) {
        if(scene[9]==0x1B) {
            if(message==100) { script(FTG_ST1A_4B20,1); script(FTG_ST1A_4B48,2); }
            else if(message==30) script(FTG_ST1A_4B48,2);
            else if(message==215) { script(FTG_ST1A_4B20,0); script(FTG_ST1A_4B48,0); }
            else if(message==50 || message==20) script(FTG_ST1A_4B48,0);
            else if(message==60 || message==250) script(FTG_ST1A_4B20,3);
        }
        if(scene[9]==0x1D && g32(scene,0x10)==1) { script(FTG_ST1A_4B20,2); script(FTG_ST1A_4B48,1); expected[8]++; }
    } else if(state==3 && message==25) {
        expected[0xAC]=2; p16(expected,0x4E2,0); script(FTG_ST1A_4B48,3); expected[8]++;
    } else if(state==4 && expected[0xA4]==15) { p16(expected,0x4E2,15); expected[8]++; }
    else if(state==5) {
        expected[0xAD]=255;
        if(message==130) { script(FTG_ST1A_4B48,3); expected[8]++; }
        else if(message==95) script(FTG_ST1A_4B48,1);
        else if(message==110) script(FTG_ST1A_4B20,4);
    } else if(state==6) {
        if(message==145) script(FTG_ST1A_4B48,1);
        else if(message==160) script(FTG_ST1A_4B48,3);
        else if(message==198) { script(FTG_ST1A_4B48,1); expected[8]++; }
        else if(message==240) script(FTG_ST1A_4B20,4);
    }
    emit(FTG_ST1A_4B70,(intptr_t)(ps1ram+BASE+0x4E0),0);
    if(expected[0xAC]==expected[0xAD]) emit(FTG_2488,0,0);
    else emit(FTG_22A8,expected[0xAC],(s16)(expected[0x4E2]|((u32)expected[0x4E3]<<8)));
}
void functest_st1a_MainGate_step_scene_timed_actor(void) {
    static const u8 states[]={0,1,2,3,4,5,6,7,8,127,128,255};
    static const u8 scene9s[]={0,0x1B,0x1D,255};
    static const s32 messages[]={-2147483647,-1,0,1,4,5,6,19,20,21,24,25,26,29,30,31,49,50,51,59,60,61,94,95,96,99,100,101,109,110,111,129,130,131,144,145,146,159,160,161,197,198,199,214,215,216,239,240,241,249,250,251,2147483647};
    static const u8 frame[]={14,15,16,255};
    unsigned st,s,m,f,i;
    memcpy(saved,ps1ram,sizeof(saved)); ft_gen_hook=hook; ft_hook_solsw111_146D8=hook;
    for(st=0;st<sizeof(states);st++) for(s=0;s<sizeof(scene9s);s++) for(m=0;m<sizeof(messages)/sizeof(messages[0]);m++) for(f=0;f<4;f++) for(mode=0;mode<4;mode++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43u+(i>>3)+st*29u+m*13u);
        memset(scene,0xA6,sizeof(scene)); scene[9]=scene9s[s]; p32(scene,0x10,(u32)messages[m]);
        expected[8]=states[st]; expected[0xA4]=frame[f]; expected[0xAC]=(u8)(f*85); expected[0xAD]^=0x80;
        memcpy(ps1ram+BASE,expected,SIZE); memcpy(D_800C4C48,scene,sizeof(scene)); count=cursor=0; model();
        st1a__MainGate_step_scene_timed_actor((ObjHdr *)(ps1ram+BASE));
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0 && memcmp(D_800C4C48,scene,sizeof(scene))==0);
    }
    ft_hook_solsw111_146D8=NULL; ft_gen_hook=NULL; memcpy(ps1ram,saved,sizeof(saved));
}
