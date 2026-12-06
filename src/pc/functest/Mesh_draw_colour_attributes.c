/* Equivalence test of the MATCHING `Mesh_draw_colour_attributes` (FUNCTIONAL until m7-fablepass9; src/main/game_800203A8.c).
 * Instruction-level GTE and memory oracle. A hand-derived identity triangle
 * and quad anchor winding, depth slots, packet sizes and attribute words.
 * Random scenes include unaligned vertex sources and attribute/packet alias. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "../gte/gte_state.h"
#include <stdint.h>
#include <string.h>
void Mesh_draw_colour_attributes(u32,s32);
#define SP ((u8 *)MEMMAP_PTR(SCRATCHPAD(0)))
#define HDR 0x150000u
#define TRI 0x151000u
#define QUAD 0x152000u
#define VTX 0x154001u
#define ATTR 0x156000u
#define REC 0x120000u
#define OT 0x130000u
static u8 before[PS1_RAM_SIZE],want[PS1_RAM_SIZE],sp_before[0x400],sp_want[0x400];
static u32 seed=0x2AEE4u,attributes;
static u32 next(void){seed=seed*1664525u+1013904223u;return seed;}
static u32 rd(const void*p){u32 x;memcpy(&x,p,4);return x;}
static void wr(void*p,u32 x){memcpy(p,&x,4);}
static void wh(void*p,u16 x){memcpy(p,&x,2);}
static u32 mr(u32 a){return rd(ps1ram+(a&PS1_RAM_MASK));}
static void mw(u32 a,u32 x){wr(ps1ram+(a&PS1_RAM_MASK),x);}
static void oracle(void) {
 u32 table=mr(HDR+16),attr=attributes,kind;
 for(kind=0;kind<2;kind++){
  u32 n=ps1ram[HDR+kind],face=mr(HDR+4+kind*4),colour=kind?0x38000000:0x30000000,i;
  pc_gte_mtc2(6,colour);
  for(i=0;i<n;i++,face+=12,attr+=kind?16:12){
   u32 k,address,slot,a,b;
   for(k=0;k<(kind?4u:3u);k++){
    u32 src=table+ps1ram[((face&PS1_RAM_MASK)+8+k)]*8;
    a=mr(src);b=mr(src+4);wr(SP+0x100+k*8,a);wr(SP+0x104+k*8,b);
   }
   for(k=0;k<6;k++)pc_gte_mtc2(k,rd(SP+0x100+k*4));
   pc_gte_cmd(0x280030);pc_gte_cmd(0x1400006);
   if((s32)pc_gte_mfc2(24)<=0)continue;
   address=rd(SP+0x70);wr(SP+0x70,address+(kind?36:28));
   mw(address+8,pc_gte_mfc2(12));mw(address+16,pc_gte_mfc2(13));mw(address+24,pc_gte_mfc2(14));
   if(kind){pc_gte_mtc2(0,rd(SP+0x118));pc_gte_mtc2(1,rd(SP+0x11C));pc_gte_cmd(0x180001);mw(address+32,pc_gte_mfc2(14));}
   pc_gte_cmd(kind?0x168002E:0x158002D);slot=rd(SP+0x3C)+(pc_gte_mfc2(7)>>1)*4;
   mw(address,mr(slot)|(kind?0x08000000:0x06000000));mw(slot,address&PSX_TAG_ADDR_MASK);
   mw(address+4,mr(attr)|colour);mw(address+12,mr(attr+4));mw(address+20,mr(attr+8));
   if(kind)mw(address+28,mr(attr+12));
  }
 }
}
static void compare(void) {
 PcGte original=pc_gte,expected;
 memcpy(before,ps1ram,sizeof(before));memcpy(sp_before,SP,sizeof(sp_before));
 oracle();expected=pc_gte;memcpy(want,ps1ram,sizeof(want));memcpy(sp_want,SP,sizeof(sp_want));
 memcpy(ps1ram,before,sizeof(before));memcpy(SP,sp_before,sizeof(sp_before));pc_gte=original;
 Mesh_draw_colour_attributes(PS1_KSEG0_BASE|HDR,(s32)(PS1_KSEG0_BASE|attributes));
 FT_CHECK(memcmp(ps1ram,want,sizeof(want))==0);FT_CHECK(memcmp(SP,sp_want,sizeof(sp_want))==0);
 FT_CHECK(memcmp(&pc_gte,&expected,sizeof(expected))==0);
}
static void setup(unsigned n,unsigned q,unsigned variant,int literal) {
 unsigned i;u32 regs[64];
 for(i=0;i<64;i++){regs[i]=next();}pc_gte_set_regs(regs);
 for(i=0;i<8;i++)pc_gte_ctc2(i,0);
 pc_gte_ctc2(0,4096);pc_gte_ctc2(2,4096);pc_gte_ctc2(4,4096);pc_gte_ctc2(7,256);
 pc_gte_ctc2(24,0);pc_gte_ctc2(25,0);pc_gte_ctc2(26,256);pc_gte_ctc2(29,1024);pc_gte_ctc2(30,1024);
 memset(ps1ram+REC,0xA7,0x6000);memset(ps1ram+OT,0xBC,0x20000);memset(SP,0x7D,0x400);
 ps1ram[HDR]=n;ps1ram[HDR+1]=q;mw(HDR+4,PS1_KSEG0_BASE|TRI);mw(HDR+8,PS1_KSEG0_BASE|QUAD);mw(HDR+16,PS1_KSEG0_BASE|VTX);
 attributes=ATTR;
 for(i=0;i<2048;i++)ps1ram[VTX+i]=(u8)next();
 for(i=0;i<1024;i++)mw(ATTR+i*4,literal?i+1:next());
 for(i=0;i<n;i++)mw(TRI+i*12+8,literal?0x00020100:next());
 for(i=0;i<q;i++)mw(QUAD+i*12+8,literal?0x03020100:next());
 wr(SP+0x70,(variant&1?PS1_KSEG1_BASE:PS1_KSEG0_BASE)|REC);wr(SP+0x3C,PS1_KSEG0_BASE|OT);
 if(literal){
  static const s16 points[4][4]={{0,0,0,0},{100,0,0,0},{0,100,0,0},{100,100,0,0}};
  memcpy(ps1ram+VTX,points,sizeof(points));
 } else if(variant&2){
  for(i=0;i<256;i++){wh(ps1ram+VTX+i*8,next()%201-100);wh(ps1ram+VTX+i*8+2,next()%201-100);wh(ps1ram+VTX+i*8+4,next()%256);}
 }
 if(variant&4)attributes=REC;
}
void functest_Mesh_draw_colour_attributes(void) {
 unsigned n,q,i;
 setup(1,1,0,1);compare();
 FT_CHECK(rd(SP+0x70)==(PS1_KSEG0_BASE|REC)+64);
 FT_CHECK(mr(REC)==0xBEBCBCBC); /* original slot high byte survives OR */
 FT_CHECK(mr(REC+4)==0x30000001);FT_CHECK(mr(REC+8)==0);FT_CHECK(mr(REC+16)==100);
 FT_CHECK(mr(REC+24)==0x00640000);FT_CHECK(mr(REC+28+4)==0x38000004);
 FT_CHECK(mr(OT+96*4)==REC);FT_CHECK(mr(OT+128*4)==REC+28);
 for(n=0;n<9;n++)for(q=0;q<9;q++)for(i=0;i<8;i++){setup(n,q,i,0);compare();}
 for(i=0;i<1000;i++){setup(i%17,(i*7)%17,i,0);compare();}
 setup(255,255,2,0);compare();
 /* Attribute reads follow packet stores; list metadata is read at loop entry. */
 setup(4,4,6,0);attributes=REC-4;compare();
}
