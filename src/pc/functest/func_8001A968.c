/* DATA-OK: synthetic RAM. The asm selects the first matching bank, snapshots
 * the tone address and bank halfword, then considers up to four voices below
 * 24. The byte-addressed oracle models those loops before calling production.
 * The predicate changes command/bank bytes to test the assembly's snapshots.
 * Both same-object doubles forward to the real functions when inactive. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <string.h>
void func_8001A968(u8 *arg);
s32 __real_func_8001A834(u8 *cmd, u8 *arg);
void __real_func_8001A744(u16 bank, u8 *cmd, u8 *tone, u8 *arg);
#define ARG 0x120000u
#define COMMANDS 0x8241Cu
#define BANKS 0xC1CC8u
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u32 cmd_address, tone_address, bank_address;
static unsigned total, checked, started, mask, expected_starts;
static u16 bank_value;
static int active;
static u32 seed=0x1A968;
static u32 random_word(void) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed;
}
static void word16(u8 *p, u16 value) { memcpy(p, &value, 2); }
static u16 read16(const u8 *p) { u16 value; memcpy(&value,p,2); return value; }
static void check_memory(void) { FT_CHECK(memcmp(ps1ram,expected,PS1_RAM_SIZE)==0); }
s32 func_8001A834(u8 *cmd, u8 *arg) {
    unsigned index;
    if (!active) return __real_func_8001A834(cmd,arg);
    index=checked++;
    FT_CHECK(index<total);
    FT_CHECK(PS1_A(cmd)==(PS1_KSEG0_BASE|cmd_address));
    FT_CHECK(PS1_A(arg)==(PS1_KSEG0_BASE|ARG));
    check_memory();
    if(index==0) {
        /* PS1-layout: byte 3 controls the initial count and voice; bank +0
         * is a halfword. The asm has already cached both before this call. */
        expected[cmd_address+3]^=0x7F;
        expected[cmd_address+1]^=0x7F;
        word16(expected+bank_address, (u16)(bank_value^0xABCD));
        memcpy(ps1ram+cmd_address, expected+cmd_address,4);
        memcpy(ps1ram+bank_address, expected+bank_address,2);
    }
    return (mask&(1u<<index)) ? (index&1 ? -7 : 1) : 0;
}
void func_8001A744(u16 bank, u8 *cmd, u8 *tone, u8 *arg) {
    unsigned index=checked-1;
    if(!active) { __real_func_8001A744(bank,cmd,tone,arg); return; }
    FT_CHECK(checked>0 && index<total && (mask&(1u<<index)));
    FT_CHECK(bank==bank_value);
    FT_CHECK(PS1_A(cmd)==(PS1_KSEG0_BASE|cmd_address));
    FT_CHECK(PS1_A(arg)==(PS1_KSEG0_BASE|ARG));
    FT_CHECK(PS1_A(tone)==tone_address+index*32);
    started++;check_memory();
}
static void run(int slot, unsigned control, unsigned tone, unsigned pattern, s16 id) {
    unsigned i,voice=control&31,count=(control>>5)&3;
    u8 *cmd;
    /* PS1-layout: signed command id +2, four-byte sound commands, five
     * eight-byte bank entries (halfword +0 and lookup id +2). */
    word16(ps1ram+ARG+2,(u16)id);
    cmd_address=COMMANDS+(s32)id*4;cmd=ps1ram+cmd_address;
    cmd[0]=(u8)(0xC0|17);cmd[1]=(u8)((tone/16)|0x80);
    cmd[2]=(u8)((tone%16)*16|11);cmd[3]=(u8)control;
    for(i=0;i<5;i++) { word16(ps1ram+BANKS+i*8,(u16)random_word()); ps1ram[BANKS+i*8+2]=(u8)(30+i); }
    if(slot>=0)ps1ram[BANKS+(unsigned)slot*8+2]=17;
    if(slot>=0 && slot<4)ps1ram[BANKS+((unsigned)slot+1)*8+2]=17; /* first match wins */
    bank_address=BANKS+(slot>=0 ? (unsigned)slot : 0)*8;
    bank_value=read16(ps1ram+bank_address);
    tone_address=(PS1_KSEG0_BASE | 0x14B820u)+(slot>=0 ? (unsigned)slot : 0)*0x1820u+tone*32;
    total=expected_starts=checked=started=0;mask=pattern;
    if(slot>=0)for(i=0;i<=count && voice+i<24;i++) {total++;if(mask&(1u<<i))expected_starts++;}
    memcpy(expected,ps1ram,PS1_RAM_SIZE);
    active=1;func_8001A968(ps1ram+ARG);active=0;
    FT_CHECK(checked==total);FT_CHECK(started==expected_starts);check_memory();
}
void functest_func_8001A968(void) {
    static const unsigned tones[]={0,1,15,16,127,128,2047};
    unsigned i,c,p;int slot;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(i=0;i<PS1_RAM_SIZE;i++)ps1ram[i]=(u8)random_word();
    for(slot=-1;slot<5;slot++)for(c=0;c<256;c++)for(p=0;p<4;p++)
        run(slot,c,tones[(c+p)%7],p==0?0:p==1?15:p==2?5:10,(s16)((int)(c%3)-2));
    for(i=0;i<1000;i++)run((int)(random_word()%6)-1,random_word()%256,random_word()%2048,random_word()%16,(s16)(random_word()%16));
    memcpy(ps1ram,saved,PS1_RAM_SIZE);
}
