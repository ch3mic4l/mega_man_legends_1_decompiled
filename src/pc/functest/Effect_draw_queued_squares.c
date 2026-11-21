/* Instruction oracle preserves GTE loads/commands and RAM write order. A
 * literal identity projection anchors the model; random queues compare all
 * RAM, scratchpad and canonical GTE registers, including culled records. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "wraps.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "../gte/gte_state.h"
#include <stdint.h>
#include <string.h>
void Effect_draw_queued_squares(void);
#define scratchpad ((u8 *)MEMMAP_PTR(SCRATCHPAD(0)))
#define COUNT 0x988FCu
#define LIST 0xBE6D8u
#define FOG 0xC0DC0u
#define MATRIX 0x97CD4u
#define REC 0x120000u
#define OT 0x130000u
static u8 before[PS1_RAM_SIZE],want[PS1_RAM_SIZE],sp_before[0x400],sp_want[0x400];
static u32 seed=0x2D9A0u;
static u32 random_word(void){seed=seed*1664525u+1013904223u;return seed;}
static u32 rd(const void*p){u32 x;memcpy(&x,p,4);return x;}
static void wr(void*p,u32 x){memcpy(p,&x,4);}
static void wh(void*p,u16 x){memcpy(p,&x,2);}
static u32 mr(u32 a){return rd(ps1ram+(a&PS1_RAM_MASK));}
static void mw(u32 a,u32 x){wr(ps1ram+(a&PS1_RAM_MASK),x);}
static u32 xy(u32 x,u32 y){return (x&65535)|(y*65536);}
static void oracle(void) {
 u32 n=mr(COUNT),i,k;mw(COUNT,0);
 for(i=0;i<n;i++){
  u32 address,radius,slot,first,second,centre_x,centre_y,depth_word,fog,colour;
  s32 depth;
  for(k=0;k<8;k++)pc_gte_ctc2(k,rd(scratchpad+8+k*4));
  address=mr(LIST+i*4);pc_gte_mtc2(0,mr(address+8));pc_gte_mtc2(1,mr(address+16));
  pc_gte_cmd(0x480012);centre_x=pc_gte_mfc2(25);centre_y=pc_gte_mfc2(26);depth_word=pc_gte_mfc2(27);depth=(s32)depth_word;
  if(depth>(int)((unsigned)scratchpad[6]|((unsigned)scratchpad[7]<<8))*4 || depth<192)continue;
  for(k=0;k<8;k++)pc_gte_ctc2(k,mr(MATRIX+k*4));
  address=mr(LIST+i*4);radius=mr(address+24);
  pc_gte_mtc2(0,xy(centre_x-radius,centre_y-radius));pc_gte_mtc2(1,depth_word&65535);
  pc_gte_mtc2(2,xy(centre_x+radius,centre_y+radius));pc_gte_mtc2(3,depth_word&65535);
  pc_gte_mtc2(4,xy(centre_x,centre_y));pc_gte_mtc2(5,depth_word&65535);
  pc_gte_cmd(0x280030);slot=rd(scratchpad+0x3C)+(depth_word/8)*4;
  if(mr(mr(LIST+i*4)+32)&8){mw(address,mr(slot)|0x09000000);mw(slot,address&PSX_TAG_ADDR_MASK);}
  else {
   fog=(u32)ps1ram[FOG+((depth_word/512)&31)]*65536;wr(scratchpad+0xE0,fog);
   pc_gte_mtc2(6,mr(mr(LIST+i*4)+4));pc_gte_cmd(0x780010);
   mw(address,mr(slot)|0x09000000);mw(slot,address&PSX_TAG_ADDR_MASK);
   colour=pc_gte_mfc2(22);mw(address+4,colour);mw(address+12,mr(address+12)|rd(scratchpad+0xE0));
  }
  first=pc_gte_mfc2(12);mw(address+8,first);
  second=pc_gte_mfc2(13);mw(address+32,second);
  mw(address+16,(first&0xFFFF0000)|(second&65535));mw(address+24,(second&0xFFFF0000)|(first&65535));
 }
}
static void compare(void) {
 PcGte original=pc_gte,expected;
 memcpy(before,ps1ram,sizeof(before));memcpy(sp_before,scratchpad,sizeof(sp_before));
 oracle();expected=pc_gte;memcpy(want,ps1ram,sizeof(want));memcpy(sp_want,scratchpad,sizeof(sp_want));
 memcpy(ps1ram,before,sizeof(before));memcpy(scratchpad,sp_before,sizeof(sp_before));pc_gte=original;
 Effect_draw_queued_squares();
 FT_CHECK(memcmp(ps1ram,want,sizeof(want))==0);FT_CHECK(memcmp(scratchpad,sp_want,sizeof(sp_want))==0);
 FT_CHECK(memcmp(&pc_gte,&expected,sizeof(expected))==0);
}
static void identity(void*p){static const u32 words[]={4096,0,4096,0,4096,0,0,0};memcpy(p,words,sizeof(words));}
static void setup(unsigned n,unsigned variant) {
 unsigned i;u32 regs[64];
 for(i=0;i<64;i++){regs[i]=random_word();}pc_gte_set_regs(regs);
 pc_gte_ctc2(24,256);pc_gte_ctc2(26,256);pc_gte_ctc2(27,0x400000);
 memset(ps1ram+REC,0xA7,0x300);memset(ps1ram+OT,0xBC,0x20000);memset(scratchpad,0x7D,0x400);
 identity(scratchpad+8);identity(ps1ram+MATRIX);wh(scratchpad+6,8191);wr(scratchpad+0x3C,PS1_KSEG0_BASE|OT);
 for(i=0;i<32;i++)ps1ram[FOG+i]=(u8)(i*7+variant);
 mw(COUNT,n);
 for(i=0;i<n;i++){
  u32 rec=REC+i*0x40;mw(LIST+i*4,PS1_KSEG0_BASE|rec);
  mw(rec+4,random_word());mw(rec+8,random_word());mw(rec+12,random_word());
  mw(rec+16,(random_word()&0xFFFF0000)|((i*512+variant*97)&32767));
  mw(rec+24,random_word());mw(rec+32,variant&1?8:0);
 }
 if(variant&2){wr(scratchpad+8+20,17);wr(scratchpad+8+24,(u32)-19);wr(scratchpad+8+28,192);}
 if(variant&4){wr(ps1ram+MATRIX,0x10000000);wr(ps1ram+MATRIX+8,0xF0000000);wr(ps1ram+MATRIX+16,4096);}
}
void functest_Effect_draw_queued_squares(void) {
 unsigned i,n;static const u32 depths[]={0,191,192,193,511,512,32763,32764,32765,65535};
 setup(1,1);pc_gte_reset();pc_gte_ctc2(26,256);mw(REC+8,xy(10,(u32)-10));mw(REC+16,256);mw(REC+24,4);mw(REC+32,8);
 compare();FT_CHECK(mr(REC+8)==0xFFF20006);FT_CHECK(mr(REC+32)==0xFFFA000E);
 FT_CHECK(mr(REC+16)==0xFFF2000E);FT_CHECK(mr(REC+24)==0xFFFA0006);
 for(i=0;i<10;i++){setup(1,i);mw(REC+16,depths[i]);compare();}
 for(n=0;n<=8;n++)for(i=0;i<32;i++){setup(n,i);compare();}
 for(i=0;i<1000;i++){setup(i%9,random_word());compare();}
 /* Duplicate queued records and a slot overlapping its own packet. */
 setup(2,1);mw(LIST+4,PS1_KSEG0_BASE|REC);compare();
 setup(1,1);mw(REC+16,192);wr(scratchpad+0x3C,(PS1_KSEG0_BASE|REC)-96);compare();
}
