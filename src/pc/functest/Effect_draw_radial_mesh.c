/* Instruction oracle checks all 176 allocated packets, early UV failures,
 * tag masks, cursor segment and untouched bytes. Products use wider signed
 * arithmetic followed by explicit low-word reduction, as MIPS mult/mflo. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "../gte/gte_state.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>
void Effect_draw_radial_mesh(s32,s32,s32,s32);
extern s16 D_80092348[];
#define PRIM 0x120000u
#define DB 0x130000u
#define CX 0xBAEB8u
#define CY 0xBBD00u
#define SIZE (176*40+32)
#define SP ((u8*)MEMMAP_PTR(SCRATCHPAD(0)))
static u8 want[SIZE],initial[SIZE];
static u32 seed=272;
static u32 next(void){seed=seed*1664525u+1013904223u;return seed;}
static u32 rw(const void*p){u32 x;memcpy(&x,p,4);return x;}
static s16 rh(const void*p){s16 x;memcpy(&x,p,2);return x;}
static void ww(void*p,u32 x){memcpy(p,&x,4);}
static void wh(void*p,u16 x){memcpy(p,&x,2);}
static s32 product(s32 a,s32 b,unsigned shift){return (s32)(u32)((int64_t)a*b)>>shift;}
static u32 oracle(s32 x,s32 y,s32 w,s32 h,u32 tag) {
 int dirx=4096,diry=0,oldradius=0,oldlinear=0;
 unsigned n=0,ring,j;static const int phases[]={0,32,80,144,224,320,432,560,704,864,1040};
 s32 delta=(s32)((u32)h-(u32)w);
 for(ring=0;ring<11;ring++){
  s32 radius=(s32)((u32)product(rsin(phases[ring]),delta,12)+(u32)w);
  s32 linear=(s32)((u32)product(phases[ring],delta,10)+(u32)w);
  for(j=0;j<16;j++,n++){
   int px=dirx,py=diry;unsigned k,offset;u32 uvs[8];u8*p=want+16+n*40;
   /* PS1-layout: 40-byte quad; tag +0, command +4, XY +8/+10/+18/+20, UV +C/+14/+1C/+24, tpage +16. */
   ww(p,0x09000000);ww(p+4,0x2C808080);
   dirx=rh(ps1ram+CX+j*8);diry=rh(ps1ram+CY+j*8);
   wh(p+8,(u32)product(px,oldradius,12)+(u32)x);wh(p+10,(u32)product(py,oldradius,12)+(u32)y);
   wh(p+24,(u32)product(px,radius,12)+(u32)x);wh(p+26,(u32)product(py,radius,12)+(u32)y);
   wh(p+16,(u32)product(dirx,oldradius,12)+(u32)x);wh(p+18,(u32)product(diry,oldradius,12)+(u32)y);
   wh(p+32,(u32)product(dirx,radius,12)+(u32)x);wh(p+34,(u32)product(diry,radius,12)+(u32)y);
   offset=rh(p+8)<160?0:64;wh(p+22,(SP[0]*16)|(offset?0x101:0x100));
   for(k=0;k<4;k++){
    int dx=(k&1)?dirx:px,dy=(k&1)?diry:py,rr=(k&2)?linear:oldlinear;
    uvs[k*2]=(u32)product(dx,rr,12)+(u32)x-offset;
    uvs[k*2+1]=(u32)product(dy,rr,12)+(u32)y;
   }
   for(k=0;k<8;k++){if(uvs[k]>255)break;p[12+(k/2)*8+(k%2)]=(u8)uvs[k];}
   if(k==8){ww(p,0x09000000|(tag&PSX_TAG_ADDR_MASK));tag=(tag&~(u32)PSX_TAG_ADDR_MASK)|(PRIM+n*40);}
  }
  oldradius=radius;oldlinear=linear;
 }
 return tag;
}
static void run(s32 x,s32 y,s32 w,s32 h,unsigned variant,int literal) {
 PcGte original=pc_gte;u8 before_sp[0x400];u32 tag=next(),expected;unsigned j;u32 segment=variant&1?PS1_KSEG0_BASE:PS1_KSEG1_BASE;
 for(j=0;j<SIZE;j++)initial[j]=(u8)next();
 memcpy(want,initial,SIZE);memcpy(ps1ram+PRIM-16,initial,SIZE);
 for(j=0;j<16;j++){
  wh(ps1ram+CX+j*8,literal?4096:(s16)next());wh(ps1ram+CY+j*8,literal?0:(s16)next());
 }
 ww(ps1ram+0x98934,PS1_KSEG0_BASE|DB);ww(ps1ram+DB+0x78,tag);SP[0]=(u8)variant;
 ww(SP+0x70,segment|PRIM);memcpy(before_sp,SP,0x400);expected=oracle(x,y,w,h,tag);
 Effect_draw_radial_mesh(x,y,w,h);
 FT_CHECK(memcmp(want,ps1ram+PRIM-16,SIZE)==0);FT_CHECK(rw(ps1ram+DB+0x78)==expected);
 ww(before_sp+0x70,(segment|PRIM)+176*40);FT_CHECK(memcmp(before_sp,SP,0x400)==0);
 FT_CHECK(memcmp(&original,&pc_gte,sizeof(original))==0);
 if(literal){FT_CHECK(rw(ps1ram+PRIM)==(0x09000000|(tag&PSX_TAG_ADDR_MASK)));FT_CHECK(rh(ps1ram+PRIM+8)==100);FT_CHECK(rh(ps1ram+PRIM+10)==100);FT_CHECK(ps1ram[PRIM+12]==100&&ps1ram[PRIM+13]==100);FT_CHECK((expected&PSX_TAG_ADDR_MASK)==PRIM+175*40);}
}
void functest_Effect_draw_radial_mesh(void) {
 static const s32 edges[]={INT_MIN,INT_MIN+1,-65536,-256,-1,0,1,159,160,255,256,65535,INT_MAX};unsigned a,b;
 for(a=0;a<=1024;a++)D_80092348[a]=(s16)(a*4);
 run(100,100,0,0,1,1);
 for(a=0;a<13;a++)for(b=0;b<13;b++)run(edges[a],edges[b],edges[(a+b)%13],edges[(a*3+b)%13],a+b,0);
 for(a=0;a<2000;a++){s32 x=(s32)next(),y=(s32)next(),w=(s32)next(),h=(s32)next();if(a&1){x=x%512;y=y%512;w=w%256;h=h%256;}run(x,y,w,h,a,0);}
}
