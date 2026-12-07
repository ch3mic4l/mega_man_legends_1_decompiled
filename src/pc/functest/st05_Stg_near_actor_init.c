/* DATA-OK: synthetic PS1-layout bytes, no game data.
 * ASM: optional f03 bank pointer; eight kind equalities select draw sizes;
 * f0D bit 0x10 selects range and its low three bits select mode. Copies all
 * eight position bytes and f56; initializes the sub-record before animation
 * and the overlay step. Exhaust all kind/flag bytes, both bank branches,
 * call order and full images including guards. F9C4 changes the read inputs. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st05__Stg_near_actor_init(StgRec *);
extern u8 St05_near_actor_reach_box[];
#define REC 0x140010u
#define WIN 0x420u
static u8 expected[WIN];
static unsigned phase, kind_byte, flags_byte;
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static int image_ok(void) { return memcmp(ps1ram + REC - 16, expected, WIN) == 0; }
static void poke(unsigned off, u8 v) { expected[16 + off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    static const int order[] = {FTG_F9C4, FTG_22A8, FTG_ST05_NEAR_STEP};
    FT_CHECK(phase < 3 && kind == order[phase] && image_ok());
    FT_CHECK((void *)(intptr_t)a == ps1ram + REC && c == 0);
    FT_CHECK(b == (phase == 0 && expected[19] ? (long long)(intptr_t)(ps1ram + REC + 3) : 0));
    if (phase++ == 0) {
        u32 draw = 0x02000200, size = 0x200;
        /* Overwrite the input and output fields to check reloads and store placement. */
        for (unsigned i = 0; i < 0x400; i++) poke(i, (u8)(i * 43 + kind_byte + flags_byte));
        poke(2, (u8)kind_byte); poke(0x0D, (u8)flags_byte);
        switch (kind_byte) {
        case 0x26: draw = 0x01D701D7; size = 0x1D7; break;
        case 0x24: case 0x30: case 0x42: case 0x53: case 0x5C: case 0x44:
            draw = 0x021A021A; size = 0x21A; break;
        case 0x5E: draw = 0x020001C0; size = 0x180; break;
        }
        word(0x158, draw); word(0x15C, size); half(0x15E, 0x4210);
        half(0x348, 2); half(0x350, 0); half(0x368, (flags_byte & 0x10) ? 0x2710 : 0x1388);
        memcpy(expected + 16 + 0x354, expected + 16 + 0x14, 8);
        memcpy(expected + 16 + 0x352, expected + 16 + 0x56, 2);
        word(0x10, PS1_A(St05_near_actor_reach_box)); word(0x78, 0);
        half(0x54, 0); half(0x58, 0); half(0x44, 0); half(0x48, 0);
        half(0x6E, 0); half(0xB0, 0); half(0xB2, 0);
        expected[16 + 8] = 1; expected[16 + 9] = flags_byte & 7;
        expected[16 + 0xA] = expected[16 + 0xB] = 0;
    } else {
        /* There are no stores after animation or the final step. */
        poke(8, (u8)(0x90 + phase)); poke(0x158, (u8)(0xA0 + phase));
        poke(0x348, (u8)(0xB0 + phase));
    }
    return 0;
}
void functest_st05_Stg_near_actor_init(void) {
    static const u8 banks[] = {0, 1, 0x80, 0xFF};
    ft_gen_hook = call; ft_hook_solsw118 = call;
    for (kind_byte = 0; kind_byte < 256; kind_byte++) for (flags_byte = 0; flags_byte < 256; flags_byte++)
    for (unsigned b = 0; b < sizeof(banks); b++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + kind_byte * 13 + flags_byte);
        expected[19] = banks[b]; expected[18] = (u8)(kind_byte ^ 0xA5);
        expected[16 + 0x0D] = (u8)(flags_byte ^ 0x1F);
        memcpy(ps1ram + REC - 16, expected, WIN);
        expected[16] |= 2; phase = 0;
        st05__Stg_near_actor_init((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 3 && image_ok());
    }
    ft_gen_hook = NULL; ft_hook_solsw118 = NULL;
}
