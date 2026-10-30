/* Asm oracle keeps halfword counter wrap, unsigned base loads and signed
 * additions when packing coordinates. Random-call snapshots also check
 * allocation order and untouched packet words. Real gate and allocator run. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "wraps.h"
#include "psyq/libgte.h"
#include <stdint.h>
#include <string.h>
void func_80047EC8(u8 *);
extern s16 D_80092348[];
#define REC 0x120000u
#define PRIM 0x124000u
#define PLAYER 0xB51B0u
#define scratchpad ((u8 *)MEMMAP_PTR(SCRATCHPAD(0)))
#define COUNT 0x988FCu
#define LIST 0xBE6D8u
#define SPACE (0x100*32+32)
typedef struct Image {u8 rec[0x60],prim[SPACE],list[0x420],count[16],cursor[16],player[0x430];} Image;
typedef struct Event {Image image;int value;} Event;
static Image model;
static Event events[145];
static unsigned event_count,event_at,sounds;
static u32 seed;
static void wh(u8*p,s16 x){memcpy(p,&x,2);}
static void ww(u8*p,u32 x){memcpy(p,&x,4);}
static s16 rh(const u8*p){s16 x;memcpy(&x,p,2);return x;}
static u32 rw(const u8*p){u32 x;memcpy(&x,p,4);return x;}
static void load(const Image*p) {
 memcpy(ps1ram+REC,p->rec,sizeof(p->rec));memcpy(ps1ram+PRIM-16,p->prim,sizeof(p->prim));
 memcpy(ps1ram+LIST-16,p->list,sizeof(p->list));memcpy(ps1ram+COUNT-4,p->count,16);
 memcpy(scratchpad+0x6C,p->cursor,16);memcpy(ps1ram+PLAYER,p->player,sizeof(p->player));
}
static int same(const Image*p) {
 return memcmp(ps1ram+REC,p->rec,sizeof(p->rec))==0 && memcmp(ps1ram+PRIM-16,p->prim,sizeof(p->prim))==0 &&
 memcmp(ps1ram+LIST-16,p->list,sizeof(p->list))==0 && memcmp(ps1ram+COUNT-4,p->count,16)==0 &&
 memcmp(scratchpad+0x6C,p->cursor,16)==0 && memcmp(ps1ram+PLAYER,p->player,sizeof(p->player))==0;
}
static int random_value(void) {
 Event*e=&events[event_count++];
 seed=seed*1664525u+1013904223u;e->value=(int)((seed>>12)&32767);e->image=model;return e->value;
}
static long long hook(int kind,long long a,long long b,long long c) {
 if(kind==FTG_RAND){FT_CHECK(event_at<event_count);if(event_at>=event_count)return 0;
  FT_CHECK(same(&events[event_at].image));return events[event_at++].value;}
 FT_CHECK(kind==FTG_A008);FT_CHECK(a==0x8D&&b==0&&c==0);FT_CHECK(same(&model));sounds++;return 0;
}
static u32 packed(s16 low,s16 high){return (u32)((int64_t)high*65536+low);}
static void oracle(void) {
 unsigned arm,j;u8*r=model.rec;
 /* Real gate: B51B9 must be 3 and the selected primary mask must overlap. */
 u32 mask=rw(model.player+0x11C);
 /* PS1-layout: 48-byte effect; mode +3, state +8, base XYZ +1C..21, eight angles +28 and counters +38. */
 u16 primary=(u16)rh(model.player+(r[3]?0x12A:0x128));
 u16 secondary=(u16)rh(model.player+(r[3]?0x128:0x12A));
 if(model.player[9]!=3 || !(mask&primary)){r[8]=2;return;}
 if(mask&secondary)return;
 for(j=0;j<3;j++)wh(r+0x1C+j*2,rh(model.player+(r[3]?0x400:0x418)+j*2));
 for(arm=0;arm<8;arm++){
  int step=(random_value()&7)|16,amp=(random_value()&63)+40;
  /* PS1-layout: 48-byte effect; mode +3, state +8, base XYZ +1C..21, eight angles +28 and counters +38. */
  int counter=(s16)((u16)rh(r+0x38+arm*2)+1),last=0;
  int phase=0,radius=5;u16 angle;
  wh(r+0x38+arm*2,(s16)counter);
  if(counter>=8){counter=0;wh(r+0x38+arm*2,0);}
  j=(unsigned)(random_value()&255);
  angle=((u16)rh(model.player+0x56)+(r[3]?128:-256)+j)&4095;
  wh(r+0x28+arm*2,(s16)angle);
  for(j=0;j<(unsigned)(counter>0?counter*2:0);j++){
   s16 x0,z0,y0,x1,z1,y1;u32 offset,n,address;
   /* PS1-layout: 48-byte effect; mode +3, state +8, base XYZ +1C..21, eight angles +28 and counters +38. */
   x0=(s16)((u16)rh(r+0x1C)+(rsin(angle)*radius>>12));
   z0=(s16)((u16)rh(r+0x20)+(rcos(angle)*radius>>12));
   y0=(s16)((u16)rh(r+0x1E)-((rsin(phase)*amp>>12)-16));
   radius+=step;phase=((int)j+1)*64;
   x1=(s16)((u16)rh(r+0x1C)+(rsin(angle)*radius>>12));
   z1=(s16)((u16)rh(r+0x20)+(rcos(angle)*radius>>12));
   y1=(s16)((u16)rh(r+0x1E)-((rsin(phase)*amp>>12)-16));
   if(!(random_value()&1)){last=0;continue;}
   n=rw(model.count+4);address=rw(model.cursor+4);offset=16+(address&PS1_RAM_MASK)-PRIM;
   /* At most 112 lines; start below 0x100, so no allocator exhaustion. */
   ww(model.count+4,n+1);ww(model.list+16+n*4,address);ww(model.cursor+4,address+32);
   ww(model.prim+offset+4,0x52104080);ww(model.prim+offset,packed(x0,y0));
   ww(model.prim+offset+8,packed(x1,y1));ww(model.prim+offset+12,last?0x104080:0x10101);
   ww(model.prim+offset+24,0xE1000020);ww(model.prim+offset+16,packed(z1,z0));last=1;
  }
 }
}
static void run(unsigned mode,unsigned variant,unsigned gate) {
 static const s16 counters[]={-32768,-2,-1,0,1,6,7,32767};
 Image initial;unsigned i;u32 start=PS1_KSEG0_BASE|PRIM;
 for(i=0;i<sizeof(initial);i++)((u8*)&initial)[i]=(u8)(i*37+variant);
 initial.rec[3]=(u8)mode;initial.player[9]=gate==2?2:3;
 ww(initial.player+0x11C,1);wh(initial.player+0x128,mode?0:1);wh(initial.player+0x12A,mode?1:0);
 if(gate==1){wh(initial.player+0x128,1);wh(initial.player+0x12A,1);}
 for(i=0;i<8;i++)wh(initial.rec+0x38+2*i,counters[(variant+i)%8]);
 for(i=0;i<3;i++){wh(initial.player+0x400+i*2,(s16)(variant*17331+i*32767));wh(initial.player+0x418+i*2,(s16)(-variant*7919-i*32767));}
 wh(initial.player+0x56,(s16)(variant*997));ww(initial.count+4,variant);ww(initial.cursor+4,start);
 model=initial;event_count=event_at=sounds=0;seed=mode*7321+variant*237+1;oracle();
 load(&initial);ft_gen_hook=hook;func_80047EC8(ps1ram+REC);ft_gen_hook=0;
 FT_CHECK(same(&model));FT_CHECK(event_at==event_count);FT_CHECK(sounds==(gate==0));
}
void functest_func_80047EC8(void) {
 unsigned mode,i,gate;
 for(i=0;i<=1024;i++)D_80092348[i]=(s16)(i*4);
 for(mode=0;mode<256;mode++)for(i=0;i<8;i++)for(gate=0;gate<3;gate++)run(mode,i,gate);
}
