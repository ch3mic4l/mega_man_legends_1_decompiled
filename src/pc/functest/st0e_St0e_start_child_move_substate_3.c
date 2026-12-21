/* DATA-OK: synthetic records/table entries; independent raw-offset model from the 196-byte asm.
 * Covers the inactive gate, sound branch and all descriptor indices and representative bytes, preserving neighbors.
 * The sound callback changes state, velocity and the timer before the final narrow writes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st0e__St0e_start_child_move_substate_3(StgRec *);
static u8 *object;
static u8 expected[sizeof(StgRec)];
static unsigned phase;
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void sound(s16 id,void *pos) {
    FT_CHECK(phase==0 && id==0x158 && pos==object+0x14);
    FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    object[0xA]=0xA5; object[0x44]^=0x73; object[0x379]=0x5A;
    expected[0xA]=0xA5; expected[0x44]^=0x73; expected[0x379]=0x5A;
    phase=1;
}
void functest_st0e_St0e_start_child_move_substate_3(void) {
    static const s32 gates[]={0,1,-1,0x7FFFFFFF,INT32_MIN};
    static const u8 modes[]={0,1,2,255};
    u8 saved[sizeof(StgRec)], saved_table[1024], saved_desc[16], saved_word[4];
    unsigned g,m,index,value,i; FtSound *old=ft_hook_Sound_queue_command_at;
    object=ps1ram+0x180000;
    memcpy(saved,object,sizeof saved); memcpy(saved_word,ps1ram+0x98844,4);
    memcpy(saved_table,ps1ram+0x185000,1024); memcpy(saved_desc,ps1ram+0x186000,16);
    put32(ps1ram+0x98844,PS1_KSEG0_BASE + 0x185000u);
    for(i=0;i<256;i++) put32(ps1ram+0x185000+i*4,PS1_KSEG1_BASE + 0x186000u);
    ft_hook_Sound_queue_command_at=sound;
    for(g=0;g<5;g++) for(m=0;m<4;m++) for(index=0;index<256;index++) for(value=0;value<256;value+=17) {
        for(i=0;i<sizeof expected;i++) expected[i]=(u8)(i*19+index*3+value);
        expected[2]=index; expected[9]=modes[m]; put32(expected+0x358,gates[g]);
        ps1ram[0x18600A]=value; memcpy(object,expected,sizeof expected);
        if(gates[g]!=0) {
            put16(expected+0x44,0x180); put16(expected+0x4E,0);
            if(modes[m]==1) { expected[0xAC]=1; put16(expected+0x46,0xFF10); }
            else { put16(expected+0x46,0); expected[0xA]=1; put32(expected+0x370,value); }
        }
        phase=0; st0e__St0e_start_child_move_substate_3((StgRec *)object);
        if(gates[g]!=0) {
            if(modes[m]==1) expected[0xA]=0;
            put16(expected+0x378,0x3C); expected[9]=3;
        }
        FT_CHECK(phase==(gates[g]!=0 && modes[m]==1?1u:0u));
        FT_CHECK(memcmp(object,expected,sizeof expected)==0);
    }
    ft_hook_Sound_queue_command_at=old;
    memcpy(object,saved,sizeof saved); memcpy(ps1ram+0x98844,saved_word,4);
    memcpy(ps1ram+0x185000,saved_table,1024); memcpy(ps1ram+0x186000,saved_desc,16);
}
