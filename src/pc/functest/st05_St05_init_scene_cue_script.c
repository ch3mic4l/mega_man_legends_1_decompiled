/* DATA-OK: synthetic record bytes only. m7-d16sweep5 r1: st05 St05_init_scene_cue_script. ASM: store the address of St05_message_78_scene_cues
 * as the word at +0xA4, zero the bytes +0xB, +0xA, then the word +0xC (f0C..f0F: the D16 site, now STG_SET_BYTE_QUAD),
 * then +0x7 and +0xA again, then call Pool_apply_flags(0x56, 5) and Sce_flag_clear(0x246). The test seeds the record's
 * bytes +0..+0xFF with non-zero values, calls the function with both callees through the generic hook (FTG_EE90,
 * FTG_DCD0: the order and the arguments are checked, and the record must already hold every store at the first call),
 * and compares the whole window with a model. Negative controls: a model that clears only f0C/f0D, and one that also
 * clears +0x10, must each differ from the image the C produced. The record window is saved and put back. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st05__St05_init_scene_cue_script(StgRec *);

#define F68_REC 0x140000u /* a free area of ps1ram, saved and put back */
#define F68_WIN 0x100u
#define F68_TABLE (PS1_KSEG0_BASE + 0x1307FCu) /* St05_message_78_scene_cues, st05 data */

static u8 f68_want[F68_WIN];
static unsigned f68_calls;

static long long f68_hook(int kind, long long a, long long b, long long c) {
    unsigned n = f68_calls++;
    if (n == 0) {
        FT_CHECK(kind == FTG_EE90 && a == 0x56 && b == 5 && c == 0);
        FT_CHECK(memcmp(ps1ram + F68_REC, f68_want, F68_WIN) == 0); /* every store before the first call */
    } else if (n == 1) {
        FT_CHECK(kind == FTG_DCD0 && a == 0x246 && b == 0 && c == 0);
    } else {
        FT_CHECK(0); /* no third call */
    }
    return 0;
}

void functest_st05_St05_init_scene_cue_script(void) {
    u8 saved[F68_WIN], alt[F68_WIN];
    FtGenHook *old = ft_gen_hook;
    unsigned seed, i, narrow = 0, spill = 0;
    u32 table = F68_TABLE;

    memcpy(saved, ps1ram + F68_REC, F68_WIN);
    ft_gen_hook = f68_hook;
    for (seed = 0; seed < 64; seed++) {
        for (i = 0; i < F68_WIN; i++) {
            ps1ram[F68_REC + i] = (u8)(i * 37 + seed * 11 + 1) | 1; /* every byte non-zero */
        }
        memcpy(f68_want, ps1ram + F68_REC, F68_WIN);
        memcpy(f68_want + 0xA4, &table, 4);
        f68_want[0x7] = 0;
        f68_want[0xA] = 0;
        f68_want[0xB] = 0;
        memset(f68_want + 0xC, 0, 4);
        f68_calls = 0;
        st05__St05_init_scene_cue_script((StgRec *)(ps1ram + F68_REC));
        FT_CHECK(f68_calls == 2);
        for (i = 0; i < F68_WIN; i++) {
            FT_CHECK(ps1ram[F68_REC + i] == f68_want[i]);
        }
        /* negative controls: the image the C produced is refused by a narrower or wider model */
        memcpy(alt, f68_want, F68_WIN);
        alt[0xE] = (u8)(0xE * 37 + seed * 11 + 1) | 1;
        alt[0xF] = (u8)(0xF * 37 + seed * 11 + 1) | 1;
        FT_CHECK(memcmp(ps1ram + F68_REC, alt, F68_WIN) != 0);
        narrow++;
        memcpy(alt, f68_want, F68_WIN);
        alt[0x10] = 0;
        FT_CHECK(memcmp(ps1ram + F68_REC, alt, F68_WIN) != 0);
        spill++;
    }
    FT_CHECK(narrow == 64 && spill == 64);
    ft_gen_hook = old;
    memcpy(ps1ram + F68_REC, saved, F68_WIN);
}
