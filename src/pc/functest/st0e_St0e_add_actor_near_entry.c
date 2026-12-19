/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `St0e_add_actor_near_entry` of the st0e overlay (src/ovl/st0e/text_8010148C.c; the C symbol of the PC build is
 * st0e__St0e_add_actor_near_entry), run for real through the whole chain: the FTG_D double of wraps.c forwards to __real_st0e__St0e_add_actor_near_entry
 * while ft_gen_hook is NULL, and the helper's call of Nearobj_append_single goes through its ld --wrap double to the production function while
 * ft_hook_Nearobj_append_single is NULL (m7-subrec2fix2: the repaired owner argument, record + 0x368 marked PS1-layout, is executed). The asm, rec the record:
 *   - the word 0x368 = 0; the 8 bytes 0x14..0x1B (pos) are copied to 0x360..0x367 (fx_pos);
 *   - Nearobj_append_single(rec + 0x360, 0x40, 0, 0x8000, lbu 1, rec + 0x368, (the word 0x370) | 0x04000000, 0, 0): with the count Nearobj_count n >= 0x40 (unsigned)
 *     it returns before any store; otherwise entry n of Nearobj_table gets the 8 source bytes, its halfword +6 = 0x10 | 0x8000, its word +8 =
 *     (lbu 1 << 24) | ((rec + 0x368) & 0x7FFFFF), Nearobj_entry_value[n] = the word 0x370 | 0x04000000, the count n + 1, then bits = the owner's second word
 *     (record +0x36C) & Nearobj_slot_mask, its low byte cleared when bit 7 is set, is stored back to record +0x36C, and for each set bit from the top
 *     (k = 0..23) the 8 source bytes go to Nearobj_slot_records[k] + 0xBC.
 * Expectations. (1) `model()` applies the above to a copy of ps1ram; after the real call the whole of ps1ram must equal it (so every byte around the
 * eight-byte owner block, the record and the table is untouched). (2) By construction, from the initial bytes and independent of the model: the word
 * 0x368 is 0, the position copy, the bytes 0x358..0x35F and 0x370..0x37F unchanged; on a non-full table the entry's link word names record +0x368
 * (low 23 bits) under lbu 1, the slot word at +0x36C, the count n + 1 and the entry value; on a full table the count, record +0x36C and the table
 * are unchanged. Cases: random counts below 0x40, 0x3F, and full counts 0x40, 0x41 and 0xFFFFFFFF; masks of zero, bit 7 with a low byte, and high bits
 * selecting object slots. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0e__St0e_add_actor_near_entry(StgRec *rec);
extern s32 Nearobj_count, Nearobj_slot_mask;

#define REC 0x001F0000u
#define SZ_R 0x400u
#define OBJ 0x001F1000u /* the 24 object records the slot loop writes (+0xBC), 0x100 bytes apart */
#define COUNT_P 0x000988E0u /* Nearobj_count */
#define MASK_P 0x00098798u  /* Nearobj_slot_mask */
#define TAB_P 0x000A2F48u   /* Nearobj_table: 64 entries of 12 bytes */
#define GT_P 0x000A32E0u    /* Nearobj_entry_value: 64 words */
#define PTRS_P 0x000BE478u  /* Nearobj_slot_records: 24 object addresses */
#define NCASE 600

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 rng;
static u32 rnd(void) {
    rng = rng * 1103515245u + 12345u;
    return rng >> 8;
}

static void model(u8 *im) {
    u8 *r = im + REC;
    u32 n, bits, k;

    wr32(r + 0x368, 0); /* PS1-layout */
    memcpy(r + 0x360 /* PS1-layout */, r + 0x14, 8); /* PS1-layout */
    n = rd32(im + COUNT_P);
    if (n >= 0x40u)
        return;
    memcpy(im + TAB_P + 12u * n, r + 0x360, 8); /* PS1-layout */
    wr16(im + TAB_P + 12u * n + 6, (0x40u >> 2) | 0x8000u);
    wr32(im + TAB_P + 12u * n + 8, ((u32)r[1] << 24) | ((REC + 0x368u) & 0x7FFFFFu)); /* PS1-layout */
    wr32(im + GT_P + 4u * n, rd32(r + 0x370) | 0x04000000u); /* PS1-layout */
    bits = rd32(r + 0x36C) & rd32(im + MASK_P); /* PS1-layout */
    wr32(im + COUNT_P, n + 1u);
    if (bits & 0x80u)
        bits &= ~0xFFu;
    wr32(r + 0x36C, bits); /* PS1-layout */
    for (k = 0; bits != 0 && k < 24; k++, bits <<= 1) {
        if (bits > 0x7FFFFFFFu)
            memcpy(im + (rd32(im + PTRS_P + 4u * k) & 0x1FFFFFu) + 0xBC, r + 0x360, 8); /* PS1-layout */
    }
}

static int run_case(unsigned t, u8 *img, u8 *init) {
    u8 *r = ps1ram + REC;
    u32 k, n, mask, owner2, f370;
    int ok = 1;

    for (k = 0; k < SZ_R; k++)
        r[k] = (u8)rnd();
    for (k = 0; k < 24; k++) {
        wr32(ps1ram + PTRS_P + 4u * k, PS1_KSEG0_BASE + OBJ + 0x100u * k);
        memset(ps1ram + OBJ + 0x100u * k + 0xB8, (int)(0x11u * (k + 1)), 0x10); /* PS1-layout */
    }
    switch (t % 8) {
    case 0: n = 0x40u; break;
    case 1: n = 0x41u + rnd() % 0x100u; break;
    case 2: n = 0xFFFFFFFFu; break;
    case 3: n = 0x3Fu; break;
    default: n = rnd() % 0x40u; break;
    }
    wr32(ps1ram + COUNT_P, n);
    switch ((t / 8) % 4) {
    case 0: mask = 0; break;
    case 1: mask = 0x80u | (rnd() & 0x7Fu); break;
    case 2: mask = (rnd() << 8) & 0xFFFFFF00u; break;
    default: mask = rnd() ^ (rnd() << 16); break;
    }
    wr32(ps1ram + MASK_P, mask);
    owner2 = (t % 5 == 0) ? 0 : (rnd() ^ (rnd() << 12));
    wr32(r + 0x36C, owner2); /* PS1-layout */
    f370 = rd32(r + 0x370); /* PS1-layout */

    memcpy(init, ps1ram, PS1_RAM_SIZE);
    memcpy(img, ps1ram, PS1_RAM_SIZE);
    model(img);
    st0e__St0e_add_actor_near_entry((StgRec *)r);

    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++) {
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st0e St0e_add_actor_near_entry (case %u, count 0x%X): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", t, n, k,
                        ps1ram[k], img[k]);
                break;
            }
        }
        ok = 0;
    }
    /* by construction */
    ok &= rd32(r + 0x368) == 0; /* PS1-layout */
    ok &= memcmp(r + 0x360, init + REC + 0x14, 8) == 0; /* PS1-layout */
    ok &= memcmp(r + 0x358, init + REC + 0x358, 8) == 0; /* PS1-layout */
    ok &= memcmp(r + 0x370, init + REC + 0x370, 0x10) == 0; /* PS1-layout */
    if (n < 0x40u) {
        u32 bits = owner2 & mask;
        const u8 *e = ps1ram + TAB_P + 12u * n;

        if (bits & 0x80u)
            bits &= ~0xFFu;
        ok &= memcmp(e, init + REC + 0x14, 6) == 0;
        ok &= rd32(e + 8) == (((u32)init[REC + 1] << 24) | (REC + 0x368u)); /* PS1-layout */
        ok &= rd32(r + 0x36C) == bits; /* PS1-layout */
        ok &= rd32(ps1ram + COUNT_P) == n + 1u;
        ok &= rd32(ps1ram + GT_P + 4u * n) == (f370 | 0x04000000u);
    } else {
        ok &= rd32(ps1ram + COUNT_P) == n;
        ok &= rd32(r + 0x36C) == owner2; /* PS1-layout */
        ok &= memcmp(ps1ram + TAB_P, init + TAB_P, 0x300) == 0;
        ok &= memcmp(ps1ram + GT_P, init + GT_P, 0x100) == 0;
    }
    if (!ok)
        fprintf(stderr, "st0e St0e_add_actor_near_entry: case %u (count 0x%X, mask 0x%X, owner +4 0x%X) failed\n", t, n, mask, owner2);
    return ok;
}

void functest_st0e_St0e_add_actor_near_entry(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 *img = malloc(PS1_RAM_SIZE);
    u8 *init = malloc(PS1_RAM_SIZE);
    FtGenHook *old_gen = ft_gen_hook;
    FtEffect41BC *old_41bc = ft_hook_Nearobj_append_single;
    unsigned t, full = 0, loop = 0;

    FT_CHECK(old_ram != NULL && img != NULL && init != NULL);
    if (old_ram == NULL || img == NULL || init == NULL) {
        free(old_ram);
        free(img);
        free(init);
        return;
    }
    /* the globals the production Nearobj_append_single uses are the ps1ram words this test reads */
    FT_CHECK((u8 *)&Nearobj_count == ps1ram + COUNT_P);
    FT_CHECK((u8 *)&Nearobj_slot_mask == ps1ram + MASK_P);
    FT_CHECK((u8 *)Nearobj_table == ps1ram + TAB_P);
    FT_CHECK((u8 *)Nearobj_entry_value == ps1ram + GT_P);
    FT_CHECK((u8 *)Nearobj_slot_records == ps1ram + PTRS_P);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = NULL;
    ft_hook_Nearobj_append_single = NULL;
    rng = 0x51B0u;
    for (t = 0; t < NCASE; t++) {
        FT_CHECK(run_case(t, img, init));
        if (t % 8 < 3)
            full++;
        else if ((rd32(init + REC + 0x36C) & rd32(init + MASK_P) & 0xFFFFFF00u) != 0)
            loop++;
    }
    /* the case mix reaches the full-table path and the slot loop often */
    FT_CHECK(full >= NCASE / 4 && loop >= NCASE / 8);
    ft_gen_hook = old_gen;
    ft_hook_Nearobj_append_single = old_41bc;
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
    free(img);
    free(init);
}
