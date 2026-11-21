/* The asm model separately computes slot bytes, native access allocation,
 * stop/close/open/play calls and their arguments. Real lookup helpers and
 * library state run. Only the four caller-owned player slots are exercised. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "snd.h"
#include "psyq/libsnd.h"
#include <string.h>
void Sound_command_start_sequence(u8*);
#define ARG 0x120000u
#define SLOTS 0x98AF8u
#define CMDS 0x8241Cu
#define BANKS 0xC1CC8u
#define SEQS 0x98AD0u
#define FADE 0xAD152u
static PcSndRecord expected[PC_SND_COUNT];
static u8 want[PS1_RAM_SIZE];
static const unsigned regions[][2]={{ARG,16},{CMDS,64},{SLOTS,32},{FADE,2},{BANKS,40},{SEQS,40}};
static u32 rd(const void*p){u32 x;memcpy(&x,p,4);return x;}
static s16 rh(const void*p){s16 x;memcpy(&x,p,2);return x;}
static void wh(void*p,s16 x){memcpy(p,&x,2);}
static void ww(void*p,u32 x){memcpy(p,&x,4);}
static void note(PcSndFn fn,s32 a,s32 b,s32 c){PcSndRecord*p=&expected[fn];p->calls++;p->arg[0]=a;p->arg[1]=b;p->arg[2]=c;p->arg[3]=0;}
static int opened[4],playing[4],table_max;
/* PS1-layout: 8-byte command argument (signed id +2, force word +4),
 * 4-byte sound command, 8-byte player slot (access +0, mode/priority +2/+3,
 * sequence/played +4/+5, command +6), 8-byte bank and sequence entries. */
static void oracle(void){
 /* PS1-layout: argument: signed command id +2, force word +4; command: bank +0, sequence +1, slot/priority +2; 8-byte player slot: access +0, mode/priority +2/+3, sequence/played +4/+5, command +6; 8-byte bank/sequence entries. */
 u8*arg=want+ARG,*cmd=want+CMDS+rh(arg+2)*4,*slot;
 int bank=-1,seq=-1,i,acc,mode,priority,vab;
 for(i=0;i<5;i++)if(want[BANKS+i*8+2]==(cmd[0]&63)){bank=i;break;}
 if(bank<0)return;
 for(i=0;i<5;i++)if(want[SEQS+i*8]==(cmd[1]&127)){seq=i;break;}
 if(seq<0)return;
 slot=want+SLOTS+(cmd[2]/16)*8;priority=(s8)slot[3];
 if(rd(arg+4)==0 && slot[5] && rh(slot+6)==rh(arg+2))return;
 if((cmd[2]&15)<priority)return;
 acc=rh(slot);mode=(s8)slot[2];
 if(acc!=-1 && mode!=-1){
  if(mode==0){note(PC_SND_func_80070114,acc,0,0);if(acc>=0&&acc<4)playing[acc]=0;note(PC_SND_SsSeqClose,acc,0,0);}
  /* PS1-layout: argument: signed command id +2, force word +4; command: bank +0, sequence +1, slot/priority +2; 8-byte player slot: access +0, mode/priority +2/+3, sequence/played +4/+5, command +6; 8-byte bank/sequence entries. */
  else{note(PC_SND__SsSndPlay_8007013c,acc,slot[4],0);if(acc>=0&&acc<4&&slot[4]<32)playing[acc]&=~(1<<slot[4]);note(PC_SND_SsSepClose,acc,0,0);}
  if(acc>=0&&acc<4){opened[acc]=0;playing[acc]=0;}
 }
 vab=rh(want+BANKS+bank*8);note(PC_SND_SsSeqOpen,(s32)rd(want+SEQS+seq*8+4),vab,0);acc=-1;
 if(vab>=0&&vab<16)for(i=0;i<table_max;i++)if(!opened[i]){acc=i;opened[i]=1;playing[i]=0;break;}
 /* PS1-layout: argument: signed command id +2, force word +4; command: bank +0, sequence +1, slot/priority +2; 8-byte player slot: access +0, mode/priority +2/+3, sequence/played +4/+5, command +6; 8-byte bank/sequence entries. */
 wh(slot,acc);slot[2]=0;slot[3]=cmd[2]&15;
 if(acc!=-1){note(PC_SND_SsSeqPlay,acc,1,cmd[1]?0:1);playing[acc]|=1;wh(want+FADE,127);wh(slot+6,rh(arg+2));}
}
/* Synthetic empty scores keep the caller oracle independent of sequence parsing/timing. */
#define FIXSEQ 0x140000u
#define FIXSEP 0x149000u
static void scores(void){
 unsigned i;u8*p;
 for(i=0;i<5;i++){
  /* PS1-layout: empty SEQ version +4, resolution +8, tempo +10, meter +13/+14, EOT +15. */
  p=ps1ram+FIXSEQ+i*0x100;memset(p,0,19);memcpy(p,"pQES",4);p[7]=1;p[9]=48;p[10]=7;p[11]=0xA1;p[12]=0x20;p[13]=4;p[14]=2;p[16]=255;p[17]=0x2F;
 }
 p=ps1ram+FIXSEP;memset(p,0,6+3*17);memcpy(p,"pQES",4);
 /* PS1-layout: SEP record +6+i*17: id +0, resolution +2, tempo +4, meter +7/+8, size +9, EOT +13. */
 for(i=0;i<3;i++){u8*r=p+6+i*17;r[1]=i;r[3]=48;r[4]=7;r[5]=0xA1;r[6]=0x20;r[7]=4;r[8]=2;r[12]=4;r[14]=255;r[15]=0x2F;}
}
static void run(unsigned id,unsigned seqbyte,unsigned variant){
 static const s8 modes[]={-1,0,1,-128};
 static const s8 priorities[]={-128,-1,0,1,15,16,127,4};
 unsigned i,slot=(variant/4)%4;u8*p;int initial_open=variant&3;
 scores();pc_snd_reset();table_max=(variant/16)%5;SsSetTableSize(0,table_max,4);
 for(i=0;i<4;i++){opened[i]=0;playing[i]=0;}
 for(i=0;i<(unsigned)initial_open;i++){int a=SsSepOpen(FIXSEP,0,3);if(a>=0){opened[a]=1;SsSepPlay(a,2,1,1);playing[a]=4;}}
 memset(ps1ram+SLOTS,0xE3,32);memset(ps1ram+ARG,0xA7,16);memset(ps1ram+CMDS,0xED,64);
 for(i=0;i<5;i++){wh(ps1ram+BANKS+i*8,(variant&32)?-1:(s16)(i+1));ps1ram[BANKS+i*8+2]=i;ps1ram[SEQS+i*8]=i;ww(ps1ram+SEQS+i*8+4,PS1_KSEG0_BASE|((0x140000u+i*0x100)));}
 /* PS1-layout: argument: signed command id +2, force word +4; command: bank +0, sequence +1, slot/priority +2; 8-byte player slot: access +0, mode/priority +2/+3, sequence/played +4/+5, command +6; 8-byte bank/sequence entries. */
 wh(ps1ram+ARG+2,id);ww(ps1ram+ARG+4,variant&1);p=ps1ram+CMDS+id*4;p[0]=(id%8)|((variant&3)*64);p[1]=seqbyte;p[2]=(slot*16)|(variant%16);
 p=ps1ram+SLOTS+slot*8;wh(p,(variant&8)?-1:(s16)(variant%4));p[2]=modes[variant%4];p[3]=priorities[(variant/4)%8];p[4]=(u8)variant;p[5]=variant&2;wh(p+6,(variant&4)?(s16)id:(s16)(id+1));wh(ps1ram+FADE,23);
 for(i=0;i<PC_SND_COUNT;i++)expected[i]=*pc_snd_record((PcSndFn)i);
 for(i=0;i<6;i++){memcpy(want+regions[i][0],ps1ram+regions[i][0],regions[i][1]);}oracle();
 Sound_command_start_sequence(ps1ram+ARG);
 for(i=0;i<6;i++)FT_CHECK(memcmp(ps1ram+regions[i][0],want+regions[i][0],regions[i][1])==0);
 for(i=0;i<PC_SND_COUNT;i++)FT_CHECK(memcmp(pc_snd_record((PcSndFn)i),&expected[i],sizeof(expected[i]))==0);
 for(i=0;i<4;i++){FT_CHECK(pc_snd_seq_open(i)==opened[i]);FT_CHECK(pc_snd_seq_playing(i,0)==(opened[i]&&((playing[i]&1)!=0)));FT_CHECK(pc_snd_seq_playing(i,2)==(opened[i]&&((playing[i]&4)!=0)));}
}
void functest_Sound_command_start_sequence(void){
 unsigned id,b,v;
 for(id=0;id<16;id++)for(b=0;b<256;b++)for(v=0;v<64;v++)run(id,b,v);
 /* New native APIs: allocation exhaustion, invalid bank, pause and close. */
 scores();pc_snd_reset();FT_CHECK(SsSeqOpen(FIXSEQ,0)==-1);SsSetTableSize(0,1,1);
 FT_CHECK(SsSeqOpen(FIXSEQ,-1)==-1);FT_CHECK(SsSeqOpen(FIXSEQ,16)==-1);FT_CHECK(SsSeqOpen(FIXSEQ,0)==0);FT_CHECK(SsSeqOpen(FIXSEQ,0)==-1);
 SsSeqPlay(0,1,0);FT_CHECK(pc_snd_seq_playing(0,0));SsSeqPlay(0,2,1);FT_CHECK(pc_snd_seq_playing(0,0));SsSeqPlay(0,0,1);FT_CHECK(!pc_snd_seq_playing(0,0));
 SsSeqClose(0);FT_CHECK(!pc_snd_seq_open(0));SsSeqPlay(0,1,0);FT_CHECK(!pc_snd_seq_playing(0,0));
}
