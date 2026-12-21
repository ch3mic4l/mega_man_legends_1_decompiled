/* DATA-OK: test file, not game data (offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `Moji_build_window_prims(slot, entry)` (src/main/collide_moji_hud.c; asm: asm/us/main/nonmatchings/collide_moji_hud/Moji_build_window_prims.s of the
 * matching build's split): builds the six primitives of a message window's background from the primitive buffer (m7-card-t8g). The expectation is
 * mojiprim.h's `mp_bce4()`, the asm's loads and stores in the asm's order (it states them), and the literal rows, hand-derived images written without it (the
 * model is itself checked against every row, and the C against both). ALL of ps1ram and ALL of the scratchpad are compared after every call (sf_diff: the stray-byte
 * controls for both go through the same detection function and must return the exact offset); the rows add a collateral-store control inside the slot, inside the
 * primitives and in the scratchpad (exact offsets), the sweep one in the scratchpad every 64th case. Flawed models must be rejected by the literal rows and by the
 * sweep.
 * Fixture bounds (what is NOT varied): the slot is always one of the five at Moji_work; the primitive buffer is one 0x300-byte window (the write pointer starts
 * at 4-aligned offsets 0..0x40 of it, KSEG0 or KSEG1 form) and does not overlap the slot or the tables; the table window holds random bytes (entry numbers up to
 * 255, so the colour entries run over the gradient table, which is only read); everything else in RAM and the scratchpad is random data it must not touch. */
#include "mojiprim.h"

#define PRW 0x00160000u /* the primitive buffer window */
#define PRW_LEN 0x300u
#define FLAW_MAX 12

#define AL_LO (MP_TBL - 0x100u) /* the alias window: the tables with 0x100 bytes around them */
#define AL_LEN (MP_TBLLEN + 0x200u)

static u32 c_k0, c_k1, c_big, c_sp_ctl, ncalls, c_alias, c_alias_tbl, c_alias_dir;
static u32 lit_detect[FLAW_MAX + 1];

static void add_windows(SfImg *m) {
    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, MP_TBL, MP_TBLLEN);
    sf_add(m, PRW, PRW_LEN);
}

/* the alias window set: the slots and the tables (with their neighbourhood), the primitive buffer is placed INSIDE the tables' window by the case */
static void alias_windows(SfImg *m) {
    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, AL_LO, AL_LEN);
}

/* the overlay window set (m7-card-t8g r3): the five slots with whole 256-byte blocks around them (a pointer whose low byte is replaced stays inside) and the tables; the
 * primitives are put over the slots */
#define OV_LO 0x000BB600u
#define OV_LEN 0x600u
static void overlay_windows(SfImg *m) {
    sf_add(m, OV_LO, OV_LEN);
    sf_add(m, MP_TBL, MP_TBLLEN);
}

static void report(const char *what, u32 d) {
    fprintf(stderr, "Moji_build_window_prims: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

static void scratch_random(u32 sp70) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 v = sf_rng();

        memcpy(g_scratch + i, &v, 4);
    }
    memcpy(g_scratch + MP_SP70, &sp70, 4);
    sf_snapshot_scratch();
}

static void call(u32 r, u32 entry) {
    Moji_build_window_prims((MojiSlot *)(ps1ram + r), (s32)entry);
}

/* the expected scratchpad word goes into the scratchpad's shadow (sf_diff compares the scratchpad against it) */
static void expect_sp(u32 sp) {
    memcpy(sf_shadow_sp + MP_SP70, &sp, 4);
}

static int run_case(SfImg *pre, u32 slot, u32 entry, u32 sp70, int fl) {
    SfImg want;
    u32 r = SF_REC + slot * SF_RECLEN, sp = sp70, d, at;

    want = *pre;
    mp_bce4(&want, r, entry, &sp, fl);
    sf_to_ram(pre);
    scratch_random(sp70);
    {
        u32 pr = sp70; /* the shadow was taken with the pointer in; the call below starts from the same scratchpad */

        (void)pr;
    }
    call(r, entry);
    expect_sp(sp);
    if (fl == 0) {
        ncalls++;
        d = sf_diff(&want);
        if (d != 0) {
            char what[48];

            snprintf(what, sizeof(what), "slot %u entry %u", slot, entry);
            report(what, d);
        }
        if ((ncalls & 63u) == 0) {
            /* a collateral store into the scratchpad after the call: the complete comparison must reject it */
            sf_to_ram(pre);
            scratch_random(sp70);
            call(r, entry);
            expect_sp(sp);
            at = sf_rng() % PS1_SCRATCH_SIZE;
            g_scratch[at] ^= 0x10u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + at + 1u);
            c_sp_ctl++;
        }
        return d != 0;
    }
    return sf_diff(&want) != 0;
}

static u32 sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 r = sf_rng(), slot = (r >> 24) % 5u, entry, sp70;
        SfImg pre;

        sf_reset(&pre);
        add_windows(&pre);
        sf_random(&pre);
        entry = (r & 3u) == 0 ? (sf_rng() & 0xFFu) : ((r >> 4) & 3u);
        sp70 = PRW + 4u * ((r >> 8) % 17u);
        if ((r & 0x400u) != 0) {
            sp70 |= PS1_KSEG1_BASE;
            if (fl == 0) {
                c_k1++;
            }
        } else {
            sp70 |= PS1_KSEG0_BASE;
            if (fl == 0) {
                c_k0++;
            }
        }
        if (fl == 0 && entry > 3) {
            c_big++;
        }
        bad += (u32)run_case(&pre, slot, entry, sp70, fl);
    }
    return bad;
}

/* The alias sweep (m7-card-t8g r2, finding 1): the write pointer is put INSIDE the colour and gradient tables, so the function's own byte stores (length, code,
 * colour bytes, the gradient intensities) land on bytes it reads later. The asm loads a destination pointer, then a table byte, then stores, one byte at a time, so
 * a model (or a C function) that loaded the three colour bytes or the four intensities before its first store gives other bytes: the flawed orders 13 and 14 must be
 * rejected here (they are invisible to the disjoint fixtures above). The write pointer is 4-aligned like the real one (the buffer is word-addressed), 0xC0 bytes of
 * primitives starting 0xC0 below the tables to 0x5FC above their start; the entry number runs to 255. A primitive over the SLOT's pointer words is the
 * overlay sweep's (below): r2 claimed it had no valid run, which was wrong for the gradient quads. */
static u32 alias_sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 k = sf_rng(), slot = (k >> 24) % 5u, entry, sp70, off;
        SfImg pre;

        sf_reset(&pre);
        alias_windows(&pre);
        sf_random(&pre);
        off = (k % ((0xC0u + MP_TBLLEN) / 4u)) * 4u; /* 0 .. 0x6BC */
        sp70 = (MP_TBL - 0xC0u + off) | (((k & 0x100u) != 0) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE);
        entry = (k & 0x200u) ? (sf_rng() & 0xFFu) : (sf_rng() & 3u);
        if ((k & 0x1C00u) == 0x1000u || (k & 0x1C00u) == 0x1400u) {
            /* directed: one of the function's own byte stores is aimed at a table byte it loads LATER (the colour bytes of either flat quad; a channel byte of a
             * gradient quad at an intensity of a later column), the write pointer 4-aligned as ever */
            u32 q = (sf_rng() >> 3) & 1u, g = (sf_rng() >> 5) & 3u, d = (sf_rng() >> 9) % 3u, j = 1u + (sf_rng() >> 12) % 3u, tgt, dest;

            if ((k & 0x1C00u) == 0x1000u) {
                tgt = MP_TBL + entry * 6u + 3u * q + d + (1u + (sf_rng() >> 20) % 2u); /* a LATER byte of the same entry's three */
                if (tgt > MP_TBL + entry * 6u + 3u * q + 2u) {
                    tgt = MP_TBL + entry * 6u + 3u * q + 2u;
                }
                dest = 0x18u * q + 4u + d; /* the colour byte d of the quad q, relative to the write pointer */
            } else {
                tgt = MP_GRAD + 4u * g + (j > 3u ? 3u : j);
                dest = 0x30u + 0x24u * g + 4u + (d % 3u); /* a channel byte of column 0 of the gradient quad g */
            }
            if (tgt >= dest && ((tgt - dest) & 3u) == 0) {
                off = tgt - dest - (MP_TBL - 0xC0u);
                if (off < 0xC0u + MP_TBLLEN) {
                    sp70 = (MP_TBL - 0xC0u + off) | ((k & 0x100u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE);
                    if (fl == 0) {
                        c_alias_dir++;
                    }
                }
            }
        }
        if (fl == 0) {
            c_alias++;
            if (off + 0xC0u > 0xC0u && off < 0xC0u + MP_TBLLEN) {
                c_alias_tbl++;
            }
        }
        bad += (u32)run_case(&pre, slot, entry, sp70, fl);
    }
    return bad;
}

/* The overlay sweep (m7-card-t8g r3, the review of r2): the write pointer is put over the SLOT, so that a primitive lies over the slot's own pointer words. r2 argued
 * that no valid run exists for that ("a 4-aligned primitive writes the word's top byte with a length or a code, so the pointer is wild"). That holds for the words the
 * function gives a length or a code (every flat-quad word that holds a colour has its code byte on top), but NOT for the gradient quads: their intensity words at
 * +0xC, +0x14, +0x1C have only the low three bytes written (the top byte is a vertex field the function leaves), so a pointer word that lies there keeps its top byte, gets
 * a new low byte on the first channel store and is a valid pointer to somewhere else. The asm loads the pointer again for each channel store and so stores the second
 * and third channel to the NEW place; a function that keeps the pointer (flawed model 15) stores them to the old place. The sweep tries every 4-aligned write pointer
 * over the five slots (a window of 0x600 bytes holds the packets and every pointer that is one byte away), keeps the valid runs (the model of the asm stays inside the
 * windows and dereferences KSEG0/KSEG1 pointers only: sf_oob), and checks that the C and the model agree on them. The directed runs aim the first gradient quad's own
 * pointer word at its +0xC, +0x14 and +0x1C words (the quad pointer X_i = r + 0xA0 + 4 i, the quad at the write pointer + 0x30 + 0x24 i). Flawed model 15 must differ on
 * a valid run; the flawed models 16 to 20 are pinned: they cannot differ on one (16 and 17 keep a flat quad's pointer, whose words all end up with a code byte on top;
 * 18, 19 and 20 move loads that have no store between them or reload the word just stored), and the test fails if one ever does. */
static u32 c_ovl_try, c_ovl_valid, c_ovl_dir, c_ovl_dir_valid;

static u32 overlay_sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 k = sf_rng(), slot = (k >> 24) % 5u, entry = (k & 3u), sp70, P, r = SF_REC + slot * SF_RECLEN, dir = 0;
        SfImg pre, w;
        u32 sp, hi = (k & 0x100u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        int q0 = sf_quiet;

        sf_reset(&pre);
        overlay_windows(&pre);
        sf_random(&pre);
        if ((k & 0x200u) != 0) {
            static const u32 WOFF[3] = {0xCu, 0x14u, 0x1Cu};
            u32 g = (k >> 12) & 3u;

            P = r + 0xA0u + 4u * g - 0x30u - 0x24u * g - WOFF[(k >> 16) % 3u];
            dir = 1;
        } else {
            P = OV_LO + 4u * ((k >> 4) % ((OV_LEN - 0xC0u) / 4u));
            if (((k >> 20) & 3u) == 0) {
                P = OV_LO + (sf_rng() % (OV_LEN - 0xC0u)); /* any byte offset: the function stores bytes only, so a misaligned write pointer is a run the R3000 can execute */
            }
        }
        sp70 = hi | P;
        w = pre;
        sp = sp70;
        sf_quiet = 1;
        sf_oob = 0;
        mp_bce4(&w, r, entry, &sp, 0);
        sf_quiet = q0;
        if (fl == 0) {
            c_ovl_try++;
            c_ovl_dir += dir;
        }
        if (sf_oob != 0) {
            continue;
        }
        if (fl == 0) {
            c_ovl_valid++;
            c_ovl_dir_valid += dir;
        }
        bad += (u32)run_case(&pre, slot, entry, sp70, fl);
    }
    return bad;
}

/* The pin audit (m7-card-t8g r4): model against model, no C. Every flawed lifetime (16..20) is compared with the asm's model on write pointers of ANY byte offset (a byte
 * store has no alignment rule, so an unaligned write pointer is a run the R3000 can execute, unlike in the background draw that follows) over the five slots, with
 * colour and gradient tables of random bytes, and counts the VALID runs (sf_oob: windows, KSEG0/KSEG1 pointers, width-specific alignment) on which the flawed model
 * leaves another image or another scratchpad word. Half of the cases are directed (byte d of primitive t on byte j of one of the six slot pointer words, the tables
 * seeded with bytes that keep or move a pointer). The pins 16..20 must show NO separation, and the arguments are:
 *   18 (+0x98 loaded after the +0x9C store instead of before) and 19 (the allocated gradient pointer reloaded for the length store, the word having been stored with that value
 *   just before) and 20 (the last channel's loads in the other order): between the two placements of the load there is no store that can reach the word (a word store to the
 *   neighbouring aligned slot word; nothing; nothing), on every input, aligned or not;
 *   16, 17 (the flat quad's pointer kept across its three colour stores): the stores before the colour loop are byte +3 := 5 and byte +7 := 0x28, then |= 2, all through the
 *   pointer Q the word holds. Byte +3 on word byte j: j = 3 puts 5 in the top byte, j = 1 or 2 puts 5 in the page byte (the pointer leaves every window), so only j = 0 is a valid
 *   run and it replaces the pointer's LOW byte by 5 (the pointer moves inside its 256-byte page). Byte +7 on the word: j = 0 would need Q + 7 = W, the same page, and gives the
 *   low byte 0x28; j = 1..3 leave the page or the segment. After such a move the new pointer is page|5 or page|0x28, and a later store through it reaches W..W+3 only if W's low
 *   byte is 8..12 or 0x2B..0x2F; the slot words are at low bytes 0x50, 0x14, 0xD8, 0x9C, 0x60 (+0x98) and four more each (+4 .. +0x14), none of those. Colour stores: byte +4+i
 *   on the word with Q from the first placement hits j = 0 for Q + 4 = W (then Q + 7 = W + 3 holds 0x2A: a bad top byte), j = 1 for Q + 3 = W (restart), j = 2 and 3 are +3 and
 *   +7 again; the third colour store is the last access, so nothing is loaded after it. The audit above is the evidence for the arithmetic, not the proof. */
static u32 audit_valid, audit_dir, audit_dir_valid, audit_sep[MP_FLAW_LAST_ORDER + 1];

static void pin_audit(u32 n) {
    u32 i, f;

    for (i = 0; i < n; i++) {
        u32 k = sf_rng(), slot = (k >> 24) % 5u, entry = k & 3u, P, sp0, r = SF_REC + slot * SF_RECLEN, sp;
        SfImg pre, a;
        int ok;

        sf_reset(&pre);
        overlay_windows(&pre);
        sf_random(&pre);
        if ((k & 0x400u) != 0) {
            entry = sf_rng() & 0xFFu;
        }
        P = OV_LO + (sf_rng() % (OV_LEN - 0xD0u));
        if ((k & 0x800u) != 0) {
            /* directed: byte d of primitive t (flat quads at +0 / +0x18, gradient quads at +0x30 + 0x24 g) on byte j of one of the slot's six pointer words; the colour and
             * gradient tables get bytes that keep or move a pointer (0x80 / 0xA0 tops, in-window low bytes) */
            static const u32 OFFT[6] = {0, 0x18, 0x30, 0x54, 0x78, 0x9C}, PW[6] = {0x98, 0x9C, 0xA0, 0xA4, 0xA8, 0xAC};
            static const u8 TB[8] = {0x80, 0xA0, 0x14, 0xB8, 0x05, 0x30, 0x00, 0xFF};
            u32 t = sf_rng() % 6u, d = sf_rng() % (t < 2u ? 0x18u : 0x24u), j = sf_rng() & 3u, tw = sf_rng() % 6u, q;

            P = r + PW[tw] + j - OFFT[t] - d;
            if (P < OV_LO || P >= OV_LO + OV_LEN - 0xD0u) {
                P = OV_LO + (sf_rng() % (OV_LEN - 0xD0u));
            }
            for (q = 0; q < 0x20u; q++) {
                if ((sf_rng() & 1u) != 0) {
                    sf_st8(&pre, MP_TBL + q, TB[sf_rng() & 7u]);
                }
            }
            audit_dir++;
        }
        sp0 = ((k & 0x100u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | P;
        a = pre;
        sp = sp0;
        sf_quiet = 1;
        sf_oob = 0;
        mp_bce4(&a, r, entry, &sp, 0);
        ok = sf_oob == 0;
        if (ok) {
            audit_valid++;
            audit_dir_valid += (k & 0x800u) != 0;
            for (f = MP_FLAW_KEEP_GRAD; f <= MP_FLAW_LAST_ORDER; f++) {
                SfImg b = pre;
                u32 sq = sp0;

                mp_bce4(&b, r, entry, &sq, (int)f);
                if (sq != sp || sf_diff_img(&a, &b) != 0) {
                    audit_sep[f]++;
                }
            }
        }
        sf_quiet = 0;
    }
}

/* The directed run spelled out: slot 0, the write pointer r + 0x64 (the first gradient quad at r + 0x94 + 0xC... its own pointer word r + 0xA0 is the quad's +0xC word), the
 * table intensity of column 1 = 0x30: after the first channel store of column 1 the pointer's low byte is 0x30 and the other two channels go there (+0xD, +0xE of the quad at
 * the new place); expectations by hand, independent of the model. */
static void overlay_literal(void) {
    SfImg pre, w;
    u32 r = SF_REC, P = r + 0x64u, sp70 = PS1_KSEG0_BASE | P, sp = sp70, k;

    sf_reset(&pre);
    overlay_windows(&pre);
    memset(pre.buf, 0xA5, pre.used);
    for (k = 0; k < 16; k++) {
        sf_st8(&pre, MP_GRAD + k, (u8)(0x10 + k)); /* column 1 of quad 0 = 0x11 */
    }
    sf_st8(&pre, MP_GRAD + 1, 0x30u);
    w = pre;
    sf_quiet = 1;
    sf_oob = 0;
    mp_bce4(&w, r, 0, &sp, 0);
    sf_quiet = 0;
    FT_CHECK(sf_oob == 0);
    /* quad 0 was allocated at P + 0x30 = r + 0x94; its pointer word r + 0xA0 holds 0x800BB74C -> low byte replaced by 0x30 */
    FT_CHECK(sf_ld32(&w, r + 0xA0u) == (PS1_KSEG0_BASE | 0x000BB730u));
    FT_CHECK(sf_ld8(&w, 0x000BB730u + 0xCu + 1u) == 0x30u && sf_ld8(&w, 0x000BB730u + 0xCu + 2u) == 0x30u);
    FT_CHECK(run_case(&pre, 0, 0, sp70, 0) == 0);
}

/* The odd-pointer regression (m7-card-t8h r2, the review of r1): the same set-up as overlay_literal with the intensity of column 1 of quad 0 (0x80097F79) = 0x31. The
 * first channel store of column 1 replaces the low byte of the quad's own pointer word (0x800BB74C) by 0x31, so the pointer is ODD (0x800BB731); the asm loads it again
 * for each store and puts the second and third channel at 0x800BB73E and 0x800BB73F, the columns 2 and 3 at 0x800BB745.. and 0x800BB74D.. (the last of them over the
 * length byte 8 at 0x800BB74F), and the quad's first bytes (the three 0x10 of column 0, the code 0x38) land on the slot's word +0x98. These are byte accesses at odd
 * addresses: defined in the asm, so the production C must run them in every build (the sanitizer build included) with no alignment rejection. The expectations are
 * written by hand and checked against the C's result in ps1ram and the scratchpad, and against the model; the model that keeps the pointer (flawed 15) must differ. */
static void overlay_literal_odd(void) {
    SfImg pre, w;
    u32 r = SF_REC, P = r + 0x64u, sp70 = PS1_KSEG0_BASE | P, sp = sp70, k, sp_end;

    FT_CHECK(r == 0x000BB6B8u && P == 0x000BB71Cu);
    sf_reset(&pre);
    overlay_windows(&pre);
    memset(pre.buf, 0xA5, pre.used);
    for (k = 0; k < 16; k++) {
        sf_st8(&pre, MP_GRAD + k, (u8)(0x10 + k));
    }
    sf_st8(&pre, MP_GRAD + 1, 0x31u);
    w = pre;
    sf_quiet = 1;
    sf_oob = 0;
    mp_bce4(&w, r, 0, &sp, 0);
    sf_quiet = 0;
    FT_CHECK(sf_oob == 0);
    sp_end = PS1_KSEG0_BASE | 0x000BB7DCu;
    FT_CHECK(sp == sp_end);
    FT_CHECK(sf_ld32(&w, r + 0xA0u) == (PS1_KSEG0_BASE | 0x000BB731u));
    FT_CHECK(sf_ld8(&w, 0x000BB73Eu) == 0x31u && sf_ld8(&w, 0x000BB73Fu) == 0x31u);
    FT_CHECK(sf_ld8(&w, 0x000BB745u) == 0x12u && sf_ld8(&w, 0x000BB746u) == 0x12u && sf_ld8(&w, 0x000BB747u) == 0x12u);
    FT_CHECK(sf_ld8(&w, 0x000BB74Du) == 0x13u && sf_ld8(&w, 0x000BB74Eu) == 0x13u && sf_ld8(&w, 0x000BB74Fu) == 0x13u);
    FT_CHECK(sf_ld32(&w, r + 0x98u) == 0x38101010u);
    /* the production C on the same image: the full comparison with the model (run_case), then the hand-derived words in its own result */
    FT_CHECK(run_case(&pre, 0, 0, sp70, 0) == 0);
    sf_to_ram(&pre);
    scratch_random(sp70);
    call(r, 0);
    {
        u32 v;

        memcpy(&v, ps1ram + r + 0xA0u, 4);
        FT_CHECK(v == (PS1_KSEG0_BASE | 0x000BB731u));
        memcpy(&v, ps1ram + r + 0x98u, 4);
        FT_CHECK(v == 0x38101010u);
        memcpy(&v, g_scratch + MP_SP70, 4);
        FT_CHECK(v == sp_end);
    }
    FT_CHECK(ps1ram[0x000BB73Eu] == 0x31u && ps1ram[0x000BB73Fu] == 0x31u);
    FT_CHECK(ps1ram[0x000BB745u] == 0x12u && ps1ram[0x000BB746u] == 0x12u && ps1ram[0x000BB747u] == 0x12u);
    FT_CHECK(ps1ram[0x000BB74Du] == 0x13u && ps1ram[0x000BB74Eu] == 0x13u && ps1ram[0x000BB74Fu] == 0x13u);
    FT_CHECK(run_case(&pre, 0, 0, sp70, MP_FLAW_KEEP_GRAD) != 0);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 slot, entry, sp_off;
    u32 sp_hi;
} Row;

static void literal_rows(void) {
    /* the table: entry 0 = 10 11 12 13 14 15, entry 1 = 20 21 22 23 24 25 (bytes at 0x80097F6C..77), gradient 0x80097F78..87 = 0x81 .. 0x90 */
    static const Row rows[] = {
        {0, 0, 0, PS1_KSEG0_BASE}, {2, 1, 4, PS1_KSEG0_BASE}, {4, 1, 0x40, PS1_KSEG1_BASE}, {1, 0, 0x20, PS1_KSEG1_BASE},
    };
    SfImg pre, want;
    u32 i, k, r, d, fl, P, sp, base;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        const Row *w = &rows[i];
        static const u8 ent[12] = {10, 11, 12, 13, 14, 15, 20, 21, 22, 23, 24, 25};

        sf_reset(&pre);
        add_windows(&pre);
        memset(pre.buf, 0xA5, pre.used);
        for (k = 0; k < 12; k++) {
            sf_st8(&pre, MP_TBL + k, ent[k]);
        }
        for (k = 0; k < 16; k++) {
            sf_st8(&pre, MP_GRAD + k, (u8)(0x81 + k));
        }
        r = SF_REC + w->slot * SF_RECLEN;
        P = PRW + w->sp_off; /* the first primitive's offset */
        sp = w->sp_hi | P;
        base = w->entry * 6u;
        want = pre;
        /* the slot: the six primitive pointers (the raw write pointer values, so KSEG1 stays KSEG1) */
        sf_st32(&want, r + 0x98, w->sp_hi | P);
        sf_st32(&want, r + 0x9C, (w->sp_hi | P) + 0x18);
        for (k = 0; k < 4; k++) {
            sf_st32(&want, r + 0xA0 + 4 * k, (w->sp_hi | P) + 0x30 + 0x24 * k);
        }
        /* the flat quads: length 5, code 0x2A, three colour bytes at +4..+6 */
        for (k = 0; k < 2; k++) {
            u32 q = P + 0x18 * k, c;

            sf_st8(&want, q + 3, 5);
            sf_st8(&want, q + 7, 0x2A);
            for (c = 0; c < 3; c++) {
                sf_st8(&want, q + 4 + c, ent[base + 3 * k + c]);
            }
        }
        /* the gradient quads: length 8, code 0x38, the intensities 0x81 + 4i + j at +4/+0xC/+0x14/+0x1C (three channels each) */
        for (k = 0; k < 4; k++) {
            u32 q = P + 0x30 + 0x24 * k, j, c;

            sf_st8(&want, q + 3, 8);
            sf_st8(&want, q + 7, 0x38);
            for (j = 0; j < 4; j++) {
                for (c = 0; c < 3; c++) {
                    sf_st8(&want, q + (4 + 8 * j) + c, (u8)(0x81 + 4 * k + j));
                }
            }
        }
        sf_to_ram(&pre);
        scratch_random(w->sp_hi | P);
        if (i == 0) {
            sf_snapshot();
        }
        {
            SfImg mi = pre;
            u32 sp2 = w->sp_hi | P;

            mp_bce4(&mi, r, w->entry, &sp2, 0);
            FT_CHECK(sf_diff_img(&mi, &want) == 0);
            FT_CHECK(sp2 == sp + 0xC0u);
        }
        sf_to_ram(&pre);
        scratch_random(sp);
        call(r, w->entry);
        expect_sp(sp + 0xC0u);
        d = sf_diff(&want);
        if (d != 0) {
            char what[32];

            snprintf(what, sizeof(what), "literal row %u", i);
            report(what, d);
        }
        FT_CHECK(d == 0);
        /* collateral-store controls: one byte inside the slot, one inside the primitive window beyond the last primitive, and the scratchpad (first, middle, last) */
        sf_to_ram(&pre);
        scratch_random(sp);
        call(r, w->entry);
        expect_sp(sp + 0xC0u);
        ps1ram[r + 0x30u] ^= 1u;
        FT_CHECK(sf_diff(&want) == r + 0x30u + 1u);
        sf_to_ram(&pre);
        scratch_random(sp);
        call(r, w->entry);
        expect_sp(sp + 0xC0u);
        ps1ram[P + 0xC0u + 8u] ^= 1u;
        FT_CHECK(sf_diff(&want) == P + 0xC0u + 8u + 1u);
        for (k = 0; k < 3; k++) {
            static const u32 SP_AT[3] = {0, 0x40, 0x1FFF};

            sf_to_ram(&pre);
            scratch_random(sp);
            call(r, w->entry);
            expect_sp(sp + 0xC0u);
            g_scratch[SP_AT[k]] ^= 1u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + SP_AT[k] + 1u);
            c_sp_ctl++;
        }
        for (fl = 1; fl <= FLAW_MAX; fl++) {
            SfImg fw = pre;
            u32 spf = sp;

            sf_to_ram(&pre);
            scratch_random(sp);
            call(r, w->entry);
            mp_bce4(&fw, r, w->entry, &spf, (int)fl);
            expect_sp(spf);
            if (sf_diff(&fw) != 0) {
                lit_detect[fl]++;
            }
        }
    }
}

void functest_Moji_build_window_prims(void) {
    u32 fl, bad;

    memset(lit_detect, 0, sizeof(lit_detect));
    c_k0 = c_k1 = c_big = c_sp_ctl = ncalls = c_alias = c_alias_tbl = c_alias_dir = 0;
    literal_rows();
    sf_snapshot();
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "Moji_build_window_prims: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(6000, 0) == 0);
    FT_CHECK(ncalls >= 6000);
    FT_CHECK(alias_sweep(3000, 0) == 0);
    FT_CHECK(c_alias >= 3000 && c_alias_tbl > 2500 && c_alias_dir > 100);
    for (fl = MP_FLAW_ORDER_COLOUR; fl <= MP_FLAW_ORDER_GRAD; fl++) {
        sf_quiet = 1;
        bad = alias_sweep(600, (int)fl);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Moji_build_window_prims: flawed order %u not detected by the alias sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    pin_audit(400000);
    fprintf(stderr, "Moji_build_window_prims: pin audit: %u valid of 400000 (%u directed, %u of them valid); separations 15:%u 16:%u 17:%u 18:%u 19:%u 20:%u\n", audit_valid, audit_dir, audit_dir_valid, audit_sep[15], audit_sep[16], audit_sep[17], audit_sep[18], audit_sep[19], audit_sep[20]);
    FT_CHECK(audit_valid > 200000 && audit_dir_valid > 80000 && audit_sep[15] > 1000);
    FT_CHECK(audit_sep[16] == 0 && audit_sep[17] == 0 && audit_sep[18] == 0 && audit_sep[19] == 0 && audit_sep[20] == 0);
    overlay_literal();
    overlay_literal_odd();
    c_ovl_try = c_ovl_valid = c_ovl_dir = c_ovl_dir_valid = 0;
    FT_CHECK(overlay_sweep(6000, 0) == 0);
    fprintf(stderr, "Moji_build_window_prims: overlay sweep: %u tried, %u valid, %u directed, %u of them valid\n", c_ovl_try, c_ovl_valid, c_ovl_dir, c_ovl_dir_valid);
    FT_CHECK(c_ovl_valid > 500 && c_ovl_dir_valid > 100);
    for (fl = MP_FLAW_KEEP_GRAD; fl <= MP_FLAW_LAST_ORDER; fl++) {
        sf_quiet = 1;
        bad = overlay_sweep(1500, (int)fl);
        sf_quiet = 0;
        if (fl == MP_FLAW_KEEP_GRAD) {
            if (bad == 0) {
                fprintf(stderr, "Moji_build_window_prims: flawed lifetime %u (the gradient pointer kept) not detected by the overlay sweep\n", fl);
            }
            FT_CHECK(bad > 0);
        } else {
            if (bad != 0) {
                fprintf(stderr, "Moji_build_window_prims: flawed lifetime %u differs on a valid overlay run (the claim of docs/hard-ptrorder.md is pinned)\n", fl);
            }
            FT_CHECK(bad == 0);
        }
    }
    FT_CHECK(c_k0 > 2000 && c_k1 > 1500 && c_big > 1000 && c_sp_ctl > 90 + 12);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        sf_quiet = 1;
        bad = sweep(300, (int)fl);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Moji_build_window_prims: flaw %u not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
}
