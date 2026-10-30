/* DATA-OK: synthetic packets and an instruction-derived model, no game data. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include <string.h>
void st1a__func_801022DC(s32, s32);
extern u8 D_8012F710[];
extern u32 D_80098934[];
#define REC 0x1e0000u
#define SIZE 0x800u
#define TILE_OFF 0x180u
static u8 initial[SIZE], expected[SIZE];
static unsigned draws, column, selected, replacement;
static u32 cursor, display;
static u32 get(const u8 *p) { return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24; } /* PS1-layout: little-endian synthetic packet/record bytes. */
static void put(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(8*i)); }
static void half(u8 *p,u16 v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout: little-endian synthetic packet/record bytes. */
/* Link stores are sequenced: the OT can alias either packet or its colour word. */
static void link_packet(u8 *ram,unsigned ot,unsigned packet) {
    put(ram+packet,(get(ram+packet)&~(u32)PSX_TAG_ADDR_MASK)|(get(ram+ot)&PSX_TAG_ADDR_MASK));
    put(ram+ot,(get(ram+ot)&~(u32)PSX_TAG_ADDR_MASK)|(REC+packet));
}
static long long random_hook(int kind,long long a,long long b,long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind==FTG_RAND); draws++;
    /* rand precedes the table, cursor and display loads in the instructions. */
    D_8012F710[selected]=(u8)replacement;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))=cursor;
    D_80098934[0]=display;
    return 0x7ffffff8u|column;
}
static void model(unsigned entry,unsigned ot) {
    unsigned tile=TILE_OFF, dm=tile+0x28, shade=entry&127;
    if(!entry) return;
    expected[tile+3]=3; expected[tile+7]=0x60;
    half(expected+tile+12,320); half(expected+tile+10,0);
    half(expected+tile+8,0); half(expected+tile+14,240);
    expected[tile+6]=(u8)shade; expected[tile+5]=(u8)shade;
    expected[tile+4]=(u8)shade; expected[tile+7]|=2;
    expected[dm+3]=2;
    put(expected+dm+4,0xe1000000u|((((entry>>7)+1)<<5)|15));
    put(expected+dm+8,0);
    link_packet(expected,ot,tile); link_packet(expected,ot,dm);
}
void functest_st1a_func_801022DC(void) {
    static const unsigned ot_offsets[]={0x374,TILE_OFF,TILE_OFF+0x28,TILE_OFF+4};
    u8 saved[SIZE], saved_table[24], table[24];
    u32 *write_pointer=(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 saved_cursor=*write_pointer, saved_display=D_80098934[0];
    FtGenHook *saved_hook=ft_gen_hook;
    unsigned value,bank,alias,i;
    memcpy(saved,ps1ram+REC,SIZE); memcpy(saved_table,D_8012F710,24);
    for(value=0;value<256;value++) for(bank=0;bank<3;bank++)
    for(column=0;column<8;column++) for(alias=0;alias<4;alias++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(i*37u+value*71u+column);
        for(i=0;i<24;i++) table[i]=(u8)(i*19u+value+1);
        selected=bank*7+column; replacement=value;
        table[selected]=(u8)(value+1); /* must be loaded after rand's write */
        memcpy(D_8012F710,table,24);
        memcpy(expected,initial,SIZE); model(value,ot_offsets[alias]);
        memcpy(ps1ram+REC,initial,SIZE);
        cursor=PS1_A(ps1ram+REC+TILE_OFF);
        display=PS1_A(ps1ram+REC+ot_offsets[alias]-0x74);
        *write_pointer=PS1_A(ps1ram+REC+0x500); D_80098934[0]=0;
        draws=0; ft_gen_hook=random_hook;
        st1a__func_801022DC((s32)(value*0x10203u),bank);
        ft_gen_hook=saved_hook;
        FT_CHECK(draws==1); FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0);
        FT_CHECK(*write_pointer==cursor+(value?0x50:0));
        FT_CHECK(D_80098934[0]==display);
        table[selected]=(u8)value;
        FT_CHECK(memcmp(table,D_8012F710,24)==0);
    }
    memcpy(ps1ram+REC,saved,SIZE); memcpy(D_8012F710,saved_table,24);
    *write_pointer=saved_cursor; D_80098934[0]=saved_display;
}
