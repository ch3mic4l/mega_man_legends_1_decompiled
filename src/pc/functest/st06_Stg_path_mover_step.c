/* DATA-OK: synthetic path and record. Assembly model of states 0..9 and
 * default, signed path/stop comparisons, animation gates, direction and
 * flags, sounds, and final movement. Full images are checked at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st06__Stg_path_mover_step(StgRec *);
#define BASE 0x140000u
#define SIZE 0x400u
#define PATH 0x180000u
enum { BEARING, SOUND, MOVE };
typedef struct { unsigned id; s32 a,b,c; u8 image[SIZE]; } Call;
static Call calls[3]; static u8 expected[SIZE], target[8];
static unsigned count,seen,script,seed; static s32 angle;
static void p16(unsigned o,u16 v) { memcpy(expected+o,&v,2); }
static void p32(unsigned o,u32 v) { memcpy(expected+o,&v,4); }
static u16 u16at(unsigned o) { u16 v; memcpy(&v,expected+o,2); return v; }
static s16 s16at(unsigned o) { return (s16)u16at(o); }
static u32 u32at(unsigned o) { u32 v; memcpy(&v,expected+o,4); return v; }
static s16 read16(const u8 *p) { s16 v; memcpy(&v,p,2); return v; }
static void logcall(unsigned id,s32 a,s32 b,s32 c) { Call *p=&calls[count++]; FT_CHECK(count<=3); p->id=id;p->a=a;p->b=b;p->c=c;memcpy(p->image,expected,SIZE); }
static void consume(unsigned id,s32 a,s32 b,s32 c) {
    FT_CHECK(seen<count); if(seen<count) { Call *p=&calls[seen++]; FT_CHECK(id==p->id && a==p->a && b==p->b && c==p->c); FT_CHECK(memcmp(ps1ram+BASE,p->image,SIZE)==0); }
}
static void sound_effect(u8 *r) {
    /* PS1-layout: state byte +0x0B and speed halfwords +0x44 and +0x46. */
    if(script) { u16 x=(u16)(seed*73),y=(u16)(seed*59); r[0xB]=0xFF; memcpy(r+0x44,&x,2);memcpy(r+0x46,&y,2); }
}
static s32 bearing(SVECTOR *a,SVECTOR *b) {
    FT_CHECK((u8 *)a==ps1ram+BASE+0x14 && memcmp(b,target,8)==0); consume(BEARING,0,0,0); return angle;
}
static void sound(s16 id,void *p) { FT_CHECK(p==ps1ram+BASE+0x14);consume(SOUND,id,0,0);sound_effect(ps1ram+BASE); }
static void move(u8 *a,s32 b,s32 c,s32 d) { FT_CHECK(a==ps1ram+BASE && d==0);consume(MOVE,b,c,d); }
static void sound_model(s32 id) { logcall(SOUND,id,0,0);sound_effect(expected); }
static void model(void) {
    s16 x,y,stop; unsigned state=expected[0xB],dir=expected[0x36A];
    memcpy(target,ps1ram+PATH+(dir==0?8:0),8); x=read16(target); y=read16(target+2);
    p16(0x44,0);p16(0x46,0);
    switch(state) {
    case 0:
        logcall(BEARING,0,0,0);p16(0x56,(u16)angle);p16(0x44,0x180);
        if(u32at(0x328)==0) {
            if(expected[0xAC]!=3 && expected[0xAC]!=4) expected[0xAC]=12;
            expected[0xB]=6;expected[0x36B]=expected[0x32E]&7;
        } else {
            expected[0xAC]=0;expected[0xB]=1;expected[0x36B]=dir==0?7:0;p16(0x32C,u16at(0x32C)|0x200);
        }
        p16(0x32C,u16at(0x32C)|0x400);sound_model(0xE6);break;
    case 1:
        p16(0x44,0x180);
        if(u32at(0x328)==0) { expected[0xAC]=1;expected[0xB]=5; }
        else {
            stop=read16(ps1ram+PATH+16+expected[0x36B]*8);
            if((dir==0 && s16at(0x14)>=stop) || (dir!=0 && s16at(0x14)<=stop)) {
                p16(0x14,(u16)x);p16(0x44,0);expected[0xAC]=1;expected[0xB]++;
            }
        } break;
    case 2:
        expected[0xAC]=1;
        if(expected[0xA7]==255) {expected[0xC]=8;expected[0xAC]=2;expected[0xB]++;sound_model(0xE5);}break;
    case 3:
        p16(0x32C,u16at(0x32C)&0xFBFF);expected[0xAC]=2;
        if(expected[0xA7]==255) {
            unsigned n=expected[0x32E]&7;if(n==expected[0x36C]) n=7-n;
            expected[0x36B]=expected[0x36C]=(u8)n;expected[0xAC]=3;expected[0xB]++;
        }break;
    case 4:
        expected[0xAC]=3;
        if(expected[0xA7]==255) {p16(0x32C,(u16at(0x32C)&0xFDFF)|1);expected[0xB]+=2;}break;
    case 5:
        expected[0xAC]=1;
        if(expected[0xA7]==255) {expected[0xAC]=2;expected[0xB]=3;sound_model(0xE5);}break;
    case 6:
        p16(0x32C,u16at(0x32C)|0x400);p16(0x44,0x300);
        if((dir==0 && s16at(0x14)>=x) || (dir!=0 && s16at(0x14)<=x)) {p16(0x14,(u16)x);p16(0x44,0);expected[0xB]++;}break;
    case 7:
        p16(0x32C,u16at(0x32C)|0x200);p16(0x46,0x100);
        if(s16at(0x16)>=y) {
            p16(0x16,(u16)y);expected[0x36A]^=1;
            if(u32at(0x328)==0) {expected[0xAC]=0;expected[0xC]|=2;sound_model(0xE7);}
            expected[0xB]++;
        }break;
    case 8:logcall(BEARING,0,0,0);p16(0x56,(u16)angle);expected[0xB]++;break;
    case 9:p16(0x46,(u16)-0x100);if(s16at(0x16)<-1599) {p16(0x16,(u16)-1600);expected[0xB]=1;}break;
    }
    logcall(MOVE,s16at(0x44),s16at(0x46),0);
}
static void exercise(unsigned state,unsigned group,unsigned dir,s16 x,s16 y,u8 anim,u8 a7,unsigned sc,unsigned value) {
    unsigned i;script=sc;seed=value;angle=(s32)(((seed&1)?0x12348000u:0xE476F000u)|seed);
    for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43+seed*31+(i>>3));
    expected[0xB]=(u8)state;expected[0x36A]=(u8)dir;expected[0xAC]=anim;expected[0xA7]=a7;
    expected[0x36B]=(u8)(seed&7);expected[0x32E]=(u8)(seed*73);expected[0x36C]=(u8)((seed+(sc?0:1))&7);
    p32(0x328,group);p32(0x364,PS1_A(ps1ram+PATH));p16(0x14,(u16)x);p16(0x16,(u16)y);
    memcpy(ps1ram+BASE,expected,SIZE);count=seen=0;model();st06__Stg_path_mover_step((StgRec *)(ps1ram + BASE));
    FT_CHECK(seen==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
}
void functest_st06_Stg_path_mover_step(void) {
    static const u8 dirs[]={0,1,0x80,0xFF},anims[]={0,2,3,4,5,0xFF},a7s[]={0,0xFF,0xFE,0x80};
    static const s16 xs[]={-32768,-101,-100,-99,99,100,101,32767},ys[]={-32768,-1601,-1600,-1599,-51,-50,-49,49,50,51,32767};
    u8 saved[SIZE],path[80]; FtBearing *oldbear=ft_hook_Bearing_between_svec;FtSound *oldsound=ft_hook_Sound_queue_command_at;FtMove *oldmove=ft_hook_Actor_move_by_heading;
    unsigned s,g,d,x,y,a,f,sc,i;u16 v;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(path,ps1ram+PATH,80);
    for(i=0;i<80;i++) ps1ram[PATH+i]=(u8)(i*73+31);
    v=100;memcpy(ps1ram+PATH,&v,2);v=50;memcpy(ps1ram+PATH+2,&v,2);
    v=(u16)-100;memcpy(ps1ram+PATH+8,&v,2);v=(u16)-50;memcpy(ps1ram+PATH+10,&v,2);
    for(i=0;i<8;i++) {v=(u16)xs[i];memcpy(ps1ram+PATH+16+i*8,&v,2);}
    ft_hook_Bearing_between_svec=bearing;ft_hook_Sound_queue_command_at=sound;ft_hook_Actor_move_by_heading=move;
    for(s=0;s<256;s++) exercise(s,s&1,dirs[s&3],xs[s&7],ys[s%11],anims[s%6],a7s[s&3],s&1,s);
    for(s=0;s<10;s++) for(g=0;g<3;g++) for(d=0;d<4;d++) for(x=0;x<8;x++) for(y=0;y<11;y++) for(a=0;a<6;a++) for(f=0;f<4;f++) for(sc=0;sc<2;sc++)
        exercise(s,g==2?(1u<<31):g,dirs[d],xs[x],ys[y],anims[a],a7s[f],sc,s+g+d+x+y+a+f+sc);
    ft_hook_Bearing_between_svec=oldbear;ft_hook_Sound_queue_command_at=oldsound;ft_hook_Actor_move_by_heading=oldmove;
    memcpy(ps1ram+BASE,saved,SIZE);memcpy(ps1ram+PATH,path,80);
}
