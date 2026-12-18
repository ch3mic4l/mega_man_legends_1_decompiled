/* DATA-OK: synthetic stage records, offsets and constants. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* Family 491 (264 B), all three copies: st09 Stg_ground_obj_mode6_walk, st13 Stg_ground_obj_mode6_walk, st1a Stg_ground_obj_mode6_walk. */
void st09__Stg_ground_obj_mode6_walk(StgRec *);
void st13__Stg_ground_obj_mode6_walk(StgRec *);
void st1a__Stg_ground_obj_mode6_walk(StgRec *);
s32 rcos(s32);s32 rsin(s32);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */
#define REC 0x1a0000u
static u8 want_mid[sizeof(StgRec)];
static unsigned sounds;
static void put16(u8 *p,unsigned n,u16 v){memcpy(p+n,&v,2);}
static u16 get16(const u8 *p,unsigned n){u16 v;memcpy(&v,p+n,2);return v;}
static void sound(s16 id,void *pos){
    sounds++;FT_CHECK(id==0x1b6&&pos==ps1ram+REC+0x14);
    /* The call comes after the moves and the 0x34C decrement, before the 0xAC/0x09 writes. */
    FT_CHECK(memcmp(ps1ram+REC,want_mid,sizeof want_mid)==0);
}
/* Instruction-derived model: move when byte 0x03 is 0 or halfword 0x34C is nonzero: halfword
 * 0x14 += (rsin((s16)h56 + 0x800) * 6) >> 12, then halfword 0x18 += the same with rcos, then a
 * nonzero 0x34C is decremented. Sound 0x1B6 at r + 0x14 when byte 0xA4 is 5 or 0x14. When the
 * signed byte 0xA7 is negative and 0x34C is 0: byte 0xAC = 7, byte 0x09 += 1. The real rsin/rcos run on a filled sine table. */
static void test_copy(void (*copy)(StgRec *)){
    static const u8 f03s[]={0,1,0x80};
    static const s16 subs[]={0,1,2,-1,0x7fff,-0x8000};
    static const s16 headings[]={0,0x800,-0x800,0x400,0x123,-0x7ff3,0x7fff};
    static const u8 a4s[]={5,0x14,0,4,6,0x13,0x15,0xff,0x85};
    static const u8 a7s[]={0,0x7f,0x80,0xff};
    static const u16 xs[]={0,0xffff,0x8000,0x1234};
    u8 *saved=malloc(PS1_RAM_SIZE),*r=ps1ram+REC,want[sizeof(StgRec)];
    FtSound *old_sound=ft_hook_Sound_queue_command_at;
    unsigned a,b,h,k,m,x;
    int i;
    FT_CHECK(saved!=NULL);if(!saved)return;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_hook_Sound_queue_command_at=sound;
    for(i=0;i<=1024;i++)D_80092348[i]=(s16)lround(4096.0*sin((double)i*2.0*M_PI/4096.0));
    FT_CHECK(rsin(0x400)==4096&&rcos(0x923)!=0);
    for(a=0;a<3;a++)for(b=0;b<6;b++)for(h=0;h<7;h++)for(k=0;k<9;k++)for(m=0;m<4;m++)for(x=0;x<4;x++){
        s16 sub;int move,snd;
        memset(r,0x5a+(int)(x*7),sizeof want);
        r[0x03]=f03s[a];put16(r,0x34c,(u16)subs[b]);put16(r,0x56,(u16)headings[h]); /* PS1-layout */
        r[0xa4]=a4s[k];r[0xa7]=a7s[m];r[0x09]=(u8)(0xfe + x);put16(r,0x14,xs[x]);put16(r,0x18,xs[3-x]); /* PS1-layout */
        memcpy(want,r,sizeof want);
        move=want[0x03]==0||(s16)get16(want,0x34c)!=0;
        if(move){
            s32 arg=(s32)(s16)get16(want,0x56)+0x800;
            put16(want,0x14,(u16)(get16(want,0x14)+((rsin(arg)*6)>>12)));
            put16(want,0x18,(u16)(get16(want,0x18)+((rcos(arg)*6)>>12)));
            sub=(s16)get16(want,0x34c);
            if(sub!=0)put16(want,0x34c,(u16)(sub-1));
        }
        memcpy(want_mid,want,sizeof want);
        snd=want[0xa4]==5||want[0xa4]==0x14;
        if((s8)want[0xa7]<0&&(s16)get16(want,0x34c)==0){want[0xac]=7;want[0x09]=(u8)(want[0x09]+1);}
        sounds=0;
        copy((StgRec *)r);
        FT_CHECK(sounds==(unsigned)snd);
        FT_CHECK(memcmp(r,want,sizeof want)==0);
    }
    ft_hook_Sound_queue_command_at=old_sound;memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}

void functest_st09_Stg_ground_obj_mode6_walk(void) {
    test_copy(st09__Stg_ground_obj_mode6_walk);
}

void functest_st13_Stg_ground_obj_mode6_walk(void) {
    test_copy(st13__Stg_ground_obj_mode6_walk);
}

void functest_st1a_Stg_ground_obj_mode6_walk(void) {
    test_copy(st1a__Stg_ground_obj_mode6_walk);
}
