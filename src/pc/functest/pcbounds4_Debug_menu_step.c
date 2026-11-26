/* DATA-OK: synthetic input words, signed modes and dispatch addresses.
 * Literal main .text+454..4B0: two unsigned halfword loads/stores,
 * signed mode byte, indexed word target, call with whole menu block.
 * The callback type reproduces ChannelBlock's complete PS1 layout.
 * All call arguments and whole RAM/scratch checked; exact entry restore.
 * Installed R4 entries and callback stores are synthetic-only controls. */
#include "fullmem.h"
#include "r4.h"
typedef struct {s32 w0,w4;union{s32 word;u8 byte;}w8;s32 wC;struct{union{s32 word;u8 mode;}v;s32 pad;}ch[5];} ChannelBlock;
PS1_LAYOUT(ChannelBlock,0x38);
void Debug_menu_step(void);
static FmImg saved,base,want,got,control;
static unsigned seen,slot,effects;
static void put16(u8*p,unsigned a,u16 v){memcpy(p+a,&v,2);}
static void put32(u8*p,unsigned a,u32 v){memcpy(p+a,&v,4);}
static void change(u8*p,u8*s,unsigned k){if(effects){p[0xC4C10+k]^=0xC1;s[0x27+k]^=0xAB;}}
static s32 callback(ChannelBlock*p,unsigned k){FT_CHECK((u8*)p==ps1ram+0xC4C10&&k==slot);fm_save(&got);FT_CHECK(fm_equal(&want,&got));change(ps1ram,g_scratch,k);seen++;return (-2147483647 - 1 + (s32)k);}
static s32 call0(ChannelBlock*p){return callback(p,0);}static s32 call1(ChannelBlock*p){return callback(p,1);}static s32 call2(ChannelBlock*p){return callback(p,2);}
static const Ps1FnEntry entries[]={{(PS1_KSEG0_BASE | 0x1000u),(void(*)(void))call0},{(PS1_KSEG0_BASE | 0x1004u),(void(*)(void))call1},{(PS1_KSEG0_BASE | 0x1008u),(void(*)(void))call2}};
static const char*const names[]={"synthetic open","synthetic select","synthetic close"};
static const Ps1FnTable table={entries,names,3,NULL,0};
void functest_Debug_menu_step(void){unsigned phase,pads,controls=0;fm_save(&saved);fm_pattern();fm_save(&base);pc_r4_install(&table);
 for(effects=0;effects<2;effects++)for(phase=0;phase<256;phase++)for(pads=0;pads<4;pads++){int idx=(s8)phase;fm_load(&base);slot=(phase+pads)%3;ps1ram[0xC4C18]=phase;put16(ps1ram,0xC0C2A,(u16)(pads*0x5555));put16(ps1ram,0xC0C26,(u16)(0xFFFF-pads*0x5555));put32(ps1ram,0x8DBD4+idx*4,(PS1_KSEG0_BASE | 0x1000u)+slot*4);fm_save(&want);put16(want.ram,0xC4C14,(u16)(pads*0x5555));put16(want.ram,0xC4C16,(u16)(0xFFFF-pads*0x5555));seen=0;Debug_menu_step();change(want.ram,want.scr,slot);fm_save(&got);FT_CHECK(fm_cmp("debug dispatch","C",&want,&got)==0);FT_CHECK(seen==1);}
 fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2&&controls==2);pc_r4_install(NULL);fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));}
