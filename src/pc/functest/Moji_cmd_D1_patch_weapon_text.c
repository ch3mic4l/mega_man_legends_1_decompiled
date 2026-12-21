/* Test of the MATCHING `Moji_cmd_D1_patch_weapon_text` (src/main/collide_moji_hud.c), a message command that patches the 8 bytes after itself with one of three templates. It is
 * C and matches on the PS1; the test is about the PC side of its table reads: the picked byte is SIGNED and is a displacement into the halfword row (row[pick])
 * and into the byte table Moji_slot_and_weapon_glyphs (Moji_slot_and_weapon_glyphs[pick]), so a byte of 0x80..0xFF reads BEFORE the table. The reviewer's finding (T9x): those reads must be PS1
 * address arithmetic, not native array indexes that leave the array. The expectation is the asm, read instruction by instruction, as a model that does not call the C:
 *
 *   - bank = byte D_800989D4, entry = the byte after the command (the script position w6C + 1);
 *   - row address = D_8008D8EC + bank * 40 + entry * 8 (bytes); the picked byte's address is D_800B56AC + bank * 8 + entry (bank not 0) or D_800B56A4 + entry;
 *   - the halfword at the row address zero: template Moji_weapon_text_no_row; else the halfword at row address + 2 * signed pick zero: template Moji_weapon_text_no_entry; else template
 *     Moji_weapon_text_value, after the byte at Moji_weapon_text_value_glyph is set from the byte Moji_slot_and_weapon_glyphs + signed pick;
 *   - the 8 template bytes go to script +2..+9, w6C += 2, the result is 1.
 *
 * Synthetic data in `ps1ram` (the table windows around the symbols, with random bytes, zero halfwords at chosen places), every picked byte value 0..0xFF
 * (including 0x80 and 0xFF, the negative displacements), banks 0, 1, 2, 5, 255 and entries 0..4 and others; the windows are compared whole after each call. A mutant
 * that reads the picked byte unsigned must be told from the real one by the cases (counted). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "mojislot.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the target has the production type (include/mojislot.h) and the dispatch type of the command tables */
_Static_assert(FT_SAME_TYPE(Moji_cmd_D1_patch_weapon_text, MojiCmdFn), "Moji_cmd_D1_patch_weapon_text vs MojiCmdFn");

#define TAB_A 0x8D8EC
#define TAB_LO (TAB_A - 0x100)
/* The window covers the highest row (bank 255, entry 4) plus the farthest halfword of the UNSIGNED control (pick 255: +510, so index 0x100 + 255 * 40 + 4 * 8 + 510 + 1 = 10,999
 * from TAB_LO), which the zmode 4 fixture also WRITES, and a margin: init, snapshot, comparison and restoration all use the whole span. */
#define TAB_LEN (0x100 + 255 * 40 + 4 * 8 + 255 * 2 + 2 + 0x100)
#define BYT_A 0x8D029
#define BYT_LO (BYT_A - 0x100)
#define BYT_LEN 0x200
#define PCK_LO 0xB5600
#define PCK_LEN 0x900 /* D_800B56A4 + entry and D_800B56AC + bank * 8 + entry */
#define TPL_LO 0x97F80
#define TPL_LEN 0x80
#define BANK_A 0x989D4
#define SCR_A 0xC0000
#define SCR_LEN 0x40

static u32 rng_state = 0x8051Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

typedef struct {
    u8 tab[TAB_LEN];
    u8 byt[BYT_LEN];
    u8 pck[PCK_LEN];
    u8 tpl[TPL_LEN];
    u8 bank;
    u8 scr[SCR_LEN];
} Img;

static Img before, want, saved, entry_img;
static u8 *ram_entry;  /* the whole of ps1ram as the test found it (the preservation check) */
static u8 *ram_seeded; /* the whole of ps1ram after the nonzero seeding (the restoration control) */
static u32 ncases, nneg, nsrc[3], ndiff_unsigned;

static void snap(Img *m) {
    memcpy(m->tab, ps1ram + TAB_LO, TAB_LEN);
    memcpy(m->byt, ps1ram + BYT_LO, BYT_LEN);
    memcpy(m->pck, ps1ram + PCK_LO, PCK_LEN);
    memcpy(m->tpl, ps1ram + TPL_LO, TPL_LEN);
    m->bank = ps1ram[BANK_A];
    memcpy(m->scr, ps1ram + SCR_A, SCR_LEN);
}
static void restore(const Img *m) {
    memcpy(ps1ram + TAB_LO, m->tab, TAB_LEN);
    memcpy(ps1ram + BYT_LO, m->byt, BYT_LEN);
    memcpy(ps1ram + PCK_LO, m->pck, PCK_LEN);
    memcpy(ps1ram + TPL_LO, m->tpl, TPL_LEN);
    ps1ram[BANK_A] = m->bank;
    memcpy(ps1ram + SCR_A, m->scr, SCR_LEN);
}
static u32 rd16(const Img *m, u32 a) { /* a: an address inside the table window (offset from RAM start) */
    if (a < TAB_LO || a - TAB_LO + 1 >= TAB_LEN) {
        fprintf(stderr, "Moji_cmd_D1_patch_weapon_text test: the model reads the table at 0x%X, outside the image\n", a);
        FT_CHECK(0);
        return 0;
    }
    return m->tab[a - TAB_LO] | (u32)m->tab[a - TAB_LO + 1] << 8;
}

/* the asm: which template, with the picked byte signed or (mutant) unsigned */
static u32 model(Img *m, u32 entry, int is_signed) {
    u32 bank = m->bank, row = TAB_A + bank * 40 + entry * 8;
    u32 pa = bank ? 0xB56AC + bank * 8 + entry : 0xB56A4 + entry;
    s32 pick = is_signed ? (s8)m->pck[pa - PCK_LO] : m->pck[pa - PCK_LO];
    u32 src;

    if (pa < PCK_LO || pa - PCK_LO >= PCK_LEN) {
        FT_CHECK(0);
        return 0;
    }

    if (rd16(m, row) == 0) {
        src = 0x97FEC;
    } else if (rd16(m, row + (u32)pick * 2u) == 0) {
        src = 0x97FE4;
    } else {
        src = 0x97FDC;
        u32 ba = BYT_A + (u32)pick;

        if (ba < BYT_LO || ba - BYT_LO >= BYT_LEN) {
            FT_CHECK(0);
            return 0;
        }
        m->tpl[0x97FE2 - TPL_LO] = m->byt[ba - BYT_LO];
    }
    memcpy(m->scr + 2, m->tpl + (src - TPL_LO), 8);
    return src;
}

static void run_case(u32 bank, u32 entry, u32 pickval, u32 zmode) {
    static MojiSlot slot;
    u32 i, row = TAB_A + bank * 40 + entry * 8, pa = bank ? 0xB56AC + bank * 8 + entry : 0xB56A4 + entry;
    Img mu;
    u32 src;
    s32 r;

    for (i = 0; i < TAB_LEN; i++)
        ps1ram[TAB_LO + i] = (u8)(rng() | 1u); /* odd bytes: no zero halfword unless placed */
    for (i = 0; i < BYT_LEN; i++)
        ps1ram[BYT_LO + i] = (u8)rng();
    for (i = 0; i < PCK_LEN; i++)
        ps1ram[PCK_LO + i] = (u8)rng();
    for (i = 0; i < TPL_LEN; i++)
        ps1ram[TPL_LO + i] = (u8)rng();
    for (i = 0; i < SCR_LEN; i++)
        ps1ram[SCR_A + i] = (u8)rng();
    ps1ram[BANK_A] = (u8)bank;
    ps1ram[SCR_A + 1] = (u8)entry;
    ps1ram[pa] = (u8)pickval;
    /* zmode bit 0: the row's first halfword zero; bit 1: the halfword at the picked displacement zero (signed) */
    if (zmode & 1) {
        ps1ram[row] = 0;
        ps1ram[row + 1] = 0;
    } else {
        ps1ram[row] |= 1;
    }
    if (zmode & 2) {
        u32 t = row + (u32)(s32)(s8)pickval * 2u;

        FT_CHECK(t >= TAB_LO && t + 1 < TAB_LO + TAB_LEN);
        ps1ram[t] = 0;
        ps1ram[t + 1] = 0;
    }
    if (zmode & 4) { /* the halfword at the UNSIGNED displacement zero, the mutant's choice */
        u32 t = row + pickval * 2u;

        FT_CHECK(t >= TAB_LO && t + 1 < TAB_LO + TAB_LEN);
        ps1ram[t] = 0;
        ps1ram[t + 1] = 0;
    }
    snap(&before);
    want = before;
    mu = before;
    src = model(&want, entry, 1);
    model(&mu, entry, 0);
    slot.w6C = (s32)(PS1_KSEG0_BASE + SCR_A);

    r = Moji_cmd_D1_patch_weapon_text(&slot);

    snap(&before);
    ncases++;
    if ((s8)pickval < 0)
        nneg++;
    nsrc[src == 0x97FEC ? 0 : src == 0x97FE4 ? 1 : 2]++;
    if (memcmp(&mu, &want, sizeof(Img)) != 0)
        ndiff_unsigned++;
    if (memcmp(&before, &want, sizeof(Img)) != 0 || r != 1 || slot.w6C != (s32)(PS1_KSEG0_BASE + SCR_A + 2)) {
        fprintf(stderr, "Moji_cmd_D1_patch_weapon_text(bank %u, entry %u, pick 0x%02X, zmode %u): result %d, w6C 0x%X; memory %s the expected image\n", bank, entry, pickval, zmode, r,
                (unsigned)slot.w6C, memcmp(&before, &want, sizeof(Img)) ? "differs from" : "is");
        FT_CHECK(0);
        return;
    }
    FT_CHECK(1);
}

void functest_Moji_cmd_D1_patch_weapon_text(void) {
    static const u32 BANKS[] = {0, 1, 2, 5, 255};
    u32 b, e, p, z, i, tail_nonzero = 0, outside;

    /* the true entry state first (the whole of ps1ram and the image of the windows), BEFORE any write of the test: it is what the test gives back at the end, the seeding writes included */
    ram_entry = malloc(PS1_RAM_SIZE);
    ram_seeded = malloc(PS1_RAM_SIZE);
    memcpy(ram_entry, ps1ram, PS1_RAM_SIZE);
    snap(&entry_img);
    /* the restoration control: the whole window, including the tail only the unsigned control reaches (above the signed reach), starts as a nonzero pattern; the seeded RAM is the
     * baseline of the first comparison (a truncated restore fails it) */
    for (i = 0; i < TAB_LEN; i++)
        ps1ram[TAB_LO + i] = (u8)(0x5A ^ i);
    memcpy(ram_seeded, ps1ram, PS1_RAM_SIZE);
    for (i = TAB_LEN - 0x200; i < TAB_LEN; i++)
        tail_nonzero += ram_seeded[TAB_LO + i] != 0;
    FT_CHECK(tail_nonzero > 0x100);
    snap(&saved);
    ncases = nneg = ndiff_unsigned = 0;
    nsrc[0] = nsrc[1] = nsrc[2] = 0;
    /* hand pins: bank 0, entry 0, first halfword nonzero, picked byte 0xFF with the halfword at row - 2 zero: template FE4 and no read of Moji_slot_and_weapon_glyphs; with it nonzero:
     * template FDC and the byte Moji_slot_and_weapon_glyphs - 1 */
    run_case(0, 0, 0xFF, 2);
    run_case(0, 0, 0xFF, 0);
    run_case(0, 0, 0x00, 1);
    for (b = 0; b < sizeof(BANKS) / sizeof(BANKS[0]); b++)
        for (e = 0; e < 5; e++)
            for (p = 0; p < 256; p++)
                for (z = 0; z < 8; z++)
                    run_case(BANKS[b], e, p, z);
    for (i = 0; i < 4000; i++)
        run_case(rng() % 256u, rng() % 5u, rng() & 0xFFu, rng() & 7u);
    FT_CHECK(nneg > 5000);
    FT_CHECK(nsrc[0] > 1000 && nsrc[1] > 1000 && nsrc[2] > 1000);
    FT_CHECK(ndiff_unsigned > 500); /* the unsigned-pick mutant is told from the real one */
    restore(&saved);
    outside = 0;
    for (i = 0; i < PS1_RAM_SIZE; i++)
        outside += ps1ram[i] != ram_seeded[i];
    if (outside)
        fprintf(stderr, "Moji_cmd_D1_patch_weapon_text test: %u byte(s) of ps1ram differ from the seeded state after the restoration\n", outside);
    FT_CHECK(outside == 0);
    /* then the entry state back, and the whole of ps1ram against the copy taken before the first write: the seeding itself is covered */
    restore(&entry_img);
    outside = 0;
    for (i = 0; i < PS1_RAM_SIZE; i++)
        outside += ps1ram[i] != ram_entry[i];
    if (outside)
        fprintf(stderr, "Moji_cmd_D1_patch_weapon_text test: %u byte(s) of ps1ram differ from the entry state on return\n", outside);
    FT_CHECK(outside == 0);
    free(ram_seeded);
    free(ram_entry);
}
