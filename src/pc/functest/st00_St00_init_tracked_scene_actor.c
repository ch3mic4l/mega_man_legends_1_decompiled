/* DATA-OK: synthetic PS1-layout records, no game data.
 * ASM: mask f00 before F9C4; initialize the draw words before
 * 22A8(r,0,0); set both global table addresses; increment reloaded f08. No branches.
 * Compare the whole record and guards at both call boundaries and return. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st00__St00_init_tracked_scene_actor(StgRec *);
extern u32 D_801224A0, D_801224A4;
extern u32 D_8011C798[], D_8011C7B0[];
static u32 table_a, table_b;
#define REC 0x140010u
#define WIN 0x420u
static u8 expected[WIN];
static unsigned phase, mode;
static void word(unsigned off, u32 value) { memcpy(expected + 16 + off, &value, 4); }
static int image_ok(void) { return memcmp(ps1ram + REC - 16, expected, WIN) == 0; }
static void poke(unsigned off, u8 value) { expected[16 + off] = ps1ram[REC + off] = value; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(D_801224A0 == table_a && D_801224A4 == table_b);
    FT_CHECK(image_ok() && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(kind == (phase == 0 ? FTG_F9C4 : FTG_22A8) && phase < 2);
    if (phase++ == 0) {
        /* Deliberately dirty every later store and preserve unrelated callback writes. */
        for (unsigned i = 0x158; i < 0x160; i++) poke(i, (u8)(i ^ 0xA5));
        poke(0x00, 0x81);
        word(0x78, 0); word(0x158, 0x02000200); word(0x15C, 0x42100200);
    } else {
        poke(8, (u8)mode); poke(0x78, 0x43); poke(0x103, 0x63);
        D_801224A0 = table_a = 0x5A443322;
        D_801224A4 = table_b = 0x64332211;
        expected[16 + 8]++;
    }
    return 0;
}
void functest_st00_St00_init_tracked_scene_actor(void) {
    static const u8 next[] = {0, 1, 0x7F, 0xFE, 0xFF};
    u32 saved_a = D_801224A0, saved_b = D_801224A4;
    ft_gen_hook = call;
    for (unsigned f = 0; f < 256; f++) for (unsigned m = 0; m < sizeof(next); m++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + f * 13 + m);
        expected[16] = (u8)f;
        memcpy(ps1ram + REC - 16, expected, WIN);
        D_801224A0 = table_a = 0x11223344;
        D_801224A4 = table_b = 0x22334455;
        expected[16] |= 2; phase = 0; mode = next[m];
        st00__St00_init_tracked_scene_actor((StgRec *)(ps1ram + REC));
        FT_CHECK(D_801224A0 == PS1_A(D_8011C798));
        FT_CHECK(D_801224A4 == PS1_A(D_8011C7B0));
        FT_CHECK(phase == 2 && image_ok());
    }
    ft_gen_hook = NULL;
    D_801224A0 = saved_a; D_801224A4 = saved_b;
}
