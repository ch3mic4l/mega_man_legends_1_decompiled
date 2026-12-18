/* DATA-OK: invented records. Oracle from 944 B MIPS 80103E6C..8010421C:
 * byte state +B, signed timer +E; sh wraps each sum, lh sign extends. The
 * jump table selects accelerations, then lhu flag tests select impulses.
 * rsin/rcos and sound are recorded stand-ins; all record bytes are checked. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st17__St17_step_part_spiral(StgRec *, s32 *);
static StgRec obj;
static u32 sub[8];
static u8 want[sizeof(obj)], ws[sizeof(sub)];
static int sine, cosine, calls, sounded, expected_sound;
static s16 expected_angle;
static u16 h(const u8 *p,unsigned o){u16 v;memcpy(&v,p+o,2);return v;}
static int sh(const u8 *p,unsigned o){return (s16)h(p,o);}
static void w(u8 *p,unsigned o,unsigned v){u16 x=v;memcpy(p+o,&x,2);}
static void word(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static long long trig(int kind,long long a,long long b,long long c){
    (void)b;(void)c;
    FT_CHECK(a==expected_angle);
    FT_CHECK(kind==(calls==0?FTG_RSIN:FTG_RCOS));
    ++calls;return kind==FTG_RSIN?sine:cosine;
}
static void sound(s16 id,void *pos){
    FT_CHECK(id==0x150);FT_CHECK(pos==&obj.pos);
    FT_CHECK(memcmp(pos,want+0x14,6)==0);++sounded;
}
static void model(u32 depth){
    int timer, x,y,z, vel,radius;
    unsigned flags=h(ws,4), bits=h(ws,6);
    if(want[0xB]==0){
        w(ws,0xE,0);w(ws,0x10,0);w(ws,0x1A,0);w(ws,0x16,0);w(ws,0x18,0);
        w(ws,0x1E,bits&1?(int)((bits>>2)&7):-((int)(bits>>4)&7));++want[0xB];
    }
    if(want[0xB]==1){
        timer=sh(ws,0xE);
        if(timer<0x140){
            switch(timer){
            case 0:w(ws,0x16,-1);w(ws,0x18,20);break;
            case 0x20:case 0xC0:w(ws,0x16,0);break;
            case 0x40:case 0xE0:w(ws,0x18,0);break;
            case 0x60:w(ws,0x18,-20);break;
            case 0x80:w(ws,0x16,1);break;
            case 0xA0:flags|=0x40;break;
            case 0x100:w(ws,0x18,20);break;
            case 0x120:w(ws,0x16,-1);break;
            }
            w(ws,0x1C,h(ws,0x1C)+h(ws,0x1E));w(ws,0xE,timer+1);
        }else{
            w(ws,0x16,0);w(ws,0x18,0);flags|=0x40;
            if((s8)want[0xE]<3&&(s8)want[0xF]!=0)++want[0xA];
            want[0xB]=0;
        }
    }
    vel=(s16)(h(want,0x48)+h(ws,0x16));w(want,0x48,vel);
    z=(s16)(h(want,0x18)+vel);
    radius=(s16)(h(ws,0x1A)+h(ws,0x18));w(ws,0x1A,radius);
    expected_angle=sh(ws,0x1C);
    x=(s16)((radius*sine)>>12);y=(s16)(((radius*cosine)>>12)-0x600);
    w(want,0x44,sh(want,0x2C)<x?1:-1);
    if(flags&0x40){y=-0x600;x=0;z=h(ws,0xE)==0xA1?-0x800:0x800;flags&=~0x40u;}
    w(want,0x14,x);w(want,0x16,y);w(want,0x18,z);
    word(want,0x1C,(u32)x<<16);word(want,0x20,(u32)y<<16);word(want,0x24,(u32)z<<16);
    if(z<0x300)flags&=~8u;else if((bits&1)&&y<-0x600)flags|=8;
    expected_sound=depth<=0x8FFFFu&&!(flags&0x80);
    if(expected_sound)flags|=0x80;
    if(depth>0x240000u)flags&=~0x80u;
    w(ws,4,flags);
}
void functest_st17_St17_step_part_spiral(void){
    static const u16 timers[]={0,1,0x20,0x40,0x60,0x80,0xA0,0xA1,0xC0,0xE0,0x100,0x120,0x13F,0x140,0x141,0x7FFF,0x8000,0xFFFF};
    static const u32 depths[]={0,0x8FFFF,0x90000,0x240000,0x240001,0xFFFFFFFF};
    FtGenHook *old_trig=ft_hook_debris;
    FtSound *old_sound=ft_hook_Sound_queue_command_at;
    FtSoundWord *old_word=ft_hook_Sound_queue_command_at_word;
    unsigned t,d,k,i;
    ft_hook_debris=trig;ft_hook_Sound_queue_command_at=sound;ft_hook_Sound_queue_command_at_word=NULL;
    for(t=0;t<sizeof(timers)/sizeof(*timers);++t)for(d=0;d<6;++d)for(k=0;k<256;++k){
        for(i=0;i<sizeof(obj);++i)((u8 *)&obj)[i]=(u8)(i*17+k*13);
        for(i=0;i<sizeof(sub);++i)((u8 *)sub)[i]=(u8)(i*7+k);
        obj.f0B=k%4;obj.f0E=(k&4)?2:3;obj.f0F=(k&8)?0:0x80;
        obj.vel_z=(s16)(k*29-1500);obj.f80=depths[d];
        w((u8 *)sub,0xE,timers[t]);w((u8 *)sub,4,k);w((u8 *)sub,6,k);
        w((u8 *)sub,0x16,k%3-1);w((u8 *)sub,0x18,k%3*20-20);
        sine=k&16?2048:-2048;cosine=k&32?4096:-4096;
        memcpy(want,&obj,sizeof(obj));memcpy(ws,sub,sizeof(sub));model(depths[d]);
        calls=sounded=0;st17__St17_step_part_spiral(&obj,(s32 *)sub);
        FT_CHECK(calls==2);FT_CHECK(sounded==expected_sound);
        FT_CHECK(memcmp(&obj,want,sizeof(obj))==0);FT_CHECK(memcmp(sub,ws,sizeof(sub))==0);
    }
    ft_hook_debris=old_trig;ft_hook_Sound_queue_command_at=old_sound;ft_hook_Sound_queue_command_at_word=old_word;
    FT_CHECK(ft_hook_debris==old_trig&&ft_hook_Sound_queue_command_at==old_sound&&ft_hook_Sound_queue_command_at_word==old_word);
}
