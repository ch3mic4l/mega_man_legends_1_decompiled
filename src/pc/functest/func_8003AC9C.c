/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record indices, key and node words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8003AC9C` (src/main/game_80037534.c): "swap the node address of IDX record `slot` for the one the HED table pairs with `key`".
 * The expectation comes from the original asm (func_8003AC9C.s of the matching build's split), in its order:
 *
 *   s0 = slot * 12 (sll 1, addu slot, sll 2: 32-bit); s1 = the word at D_8015C008 + s0 (the old node word, read BEFORE the call); v0 = func_8003AC24(key); the word at
 *   D_8015C008 + s0 = v0; return s1. Nothing else is written.
 *
 * func_8003AC24 is defined in the same object, so `ld --wrap` does not reach it and the C run uses the real one (FUNCTIONAL, its own test func_8003AC24.c) on a HED table
 * built here: the lookup is observable through the word stored, with distinct nonzero node words per record, so the key the function passes on (arg1, not arg0), the
 * record it writes (slot * 12) and the value returned (the old word, not the new one) are each fixed by the result. The expectation does not call the C: (1) `asm_model()`,
 * the asm's steps with its registers and an independent lookup (the walk of the HED table written from the asm's description: stop at a zero node word or 0x800 records);
 * (2) literal rows (a hit at record 0, 1, last, a miss, the key of a record behind the terminator, key 0, a negative key, slot 0, 1, 0x7FF, a record whose old word is 0);
 * (3) a construction (the first key equal before the first zero node, else 0). The whole 2 MiB `ps1ram` is compared with the model's after every run, so any other store is
 * seen. Flawed models (the new word returned, the key replaced by the slot, the record slot * 8, the record + 4, the store skipped, the old word read after the store, a
 * stray store) must each be rejected. Slots 0..0x7FF only (the records of the table; a negative or huge slot wraps in 32 bits on the PS1 and is a 64-bit offset here: not
 * reachable, the callers pass a record number). The IDX array and the HED table cannot overlap (0x8015C000 and 0x8013A000, 0x4000 bytes apart at least), so no placement
 * overlap exists to test. The callee is C (no asm callee on the path). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 func_8003AC9C(s32 slot, s32 key);

#define HED_OFF 0x0013A000u /* STAGE_HED: records of a key word and a node word */
#define IDX_W8 0x0015C008u  /* D_8015C008: the word at +8 of IDX record 0; 12 bytes per record */
#define NREC 0x800u

static u8 init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];

static u32 rng_state = 0x03AC9C01u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

enum { F_NONE, F_NEW_RETURNED, F_KEY_IS_SLOT, F_SLOT_8, F_PLUS4, F_NO_STORE, F_READ_AFTER, F_STRAY, F_NFLAW };
static const char *const FLAW_NAME[F_NFLAW] = {"none", "new word returned", "key replaced by the slot", "record slot * 8", "record + 4", "store skipped", "old word read after the store",
                                               "stray store"};

/* the asm's lookup, from func_8003AC24.s's description: the node word of record 0 first; then the walk by byte offset i += 8 while the node word is nonzero, at most 0x800 records */
static u32 lookup(const u8 *img, u32 key) {
    u32 i = 0;

    if (rd32(img, HED_OFF + 4) == 0) {
        return 0;
    }
    for (;;) {
        if (i >= 0x4000u) {
            return 0;
        }
        if (rd32(img, HED_OFF + i) == key) {
            return rd32(img, HED_OFF + 4 + i);
        }
        i += 8;
        if (rd32(img, HED_OFF + 4 + i) == 0) {
            return 0;
        }
    }
}

/* the asm with its registers on `img`; returns v0 */
static s32 asm_model(u8 *img, s32 slot, s32 key, int flaw) {
    u32 s0, s1, v0, a;

    s0 = (u32)slot << 1;
    s0 = s0 + (u32)slot;
    s0 = s0 << 2;
    if (flaw == F_SLOT_8) {
        s0 = (u32)slot * 8u;
    }
    a = IDX_W8 + s0 + (flaw == F_PLUS4 ? 4u : 0u);
    s1 = rd32(img, a);
    v0 = lookup(img, flaw == F_KEY_IS_SLOT ? (u32)slot : (u32)key);
    if (flaw != F_NO_STORE) {
        wr32(img, a, v0);
    }
    if (flaw == F_READ_AFTER) {
        s1 = rd32(img, a);
    }
    if (flaw == F_STRAY) {
        img[0x1F0000] ^= 1;
    }
    return (s32)(flaw == F_NEW_RETURNED ? v0 : s1);
}

static int ncases, nhit, nmiss, nzero;
static int rejected[F_NFLAW];

/* a table of n records (n < 0x800) with distinct keys and nonzero nodes, a zero-node terminator, and decoy records behind it */
static void build(u32 n, u32 seed_extra) {
    u32 i;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    for (i = 0; i < 0x6100u; i++) {
        ps1ram[IDX_W8 - 8 + i] = (u8)(rng() | 1u); /* the IDX records: nonzero sentinels, so a stray store or a wrong record shows */
    }
    for (i = 0; i < 0x4010u; i += 4) {
        wr32(ps1ram, HED_OFF + i, 0x5A5A0000u | (rng() & 0xFFFFu) | 1u);
    }
    for (i = 0; i < n; i++) {
        wr32(ps1ram, HED_OFF + 8 * i, 0x71000000u + (i << 8) + 3u + seed_extra);
        wr32(ps1ram, HED_OFF + 8 * i + 4, 0xA0100000u + (i << 6) + 1u);
    }
    wr32(ps1ram, HED_OFF + 8 * n + 4, 0); /* the terminator: node 0 */
    wr32(ps1ram, HED_OFF + 8 * n, 0x71000000u + (n << 8) + 3u + seed_extra); /* its key is never looked at */
    if (n + 1 < NREC) { /* a decoy behind it */
        wr32(ps1ram, HED_OFF + 8 * (n + 1), 0x7F7F7F01u);
        wr32(ps1ram, HED_OFF + 8 * (n + 1) + 4, 0xA0DEC0DEu);
    }
}

static void run(const char *what, s32 slot, s32 key, int with_flaws, int have_want, u32 want_new, u32 want_ret) {
    int f;
    s32 ret_c, ret_m;
    u32 old_w = rd32(ps1ram, IDX_W8 + (u32)slot * 12u);
    u32 i;

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    ret_c = func_8003AC9C(slot, key);
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    ncases++;

    /* (3) by construction */
    {
        u32 n = 0, want = 0;

        while (n < NREC && rd32(init_ram, HED_OFF + 8 * n + 4) != 0) {
            if (rd32(init_ram, HED_OFF + 8 * n) == (u32)key) {
                want = rd32(init_ram, HED_OFF + 8 * n + 4);
                break;
            }
            n++;
        }
        FT_CHECK((u32)ret_c == old_w);
        FT_CHECK(rd32(c_ram, IDX_W8 + (u32)slot * 12u) == want);
        if (want) {
            nhit++;
        } else {
            nmiss++;
        }
        if (key == 0) {
            nzero++;
        }
        /* (2) literal expectation, when the row gives one */
        if (have_want) {
            if (rd32(c_ram, IDX_W8 + (u32)slot * 12u) != want_new || (u32)ret_c != want_ret) {
                fprintf(stderr, "func_8003AC9C: %s: stored 0x%X returned 0x%X, want 0x%X / 0x%X\n", what, rd32(c_ram, IDX_W8 + (u32)slot * 12u), (u32)ret_c, want_new, want_ret);
            }
            FT_CHECK(rd32(c_ram, IDX_W8 + (u32)slot * 12u) == want_new);
            FT_CHECK((u32)ret_c == want_ret);
        }
    }

    /* (1) the asm model on the same image (and the flawed ones) */
    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f])) {
            continue;
        }
        memcpy(m_ram, init_ram, PS1_RAM_SIZE);
        ret_m = asm_model(m_ram, slot, key, f);
        if (f == F_NONE) {
            if (ret_m != ret_c || memcmp(m_ram, c_ram, PS1_RAM_SIZE) != 0) {
                for (i = 0; i < PS1_RAM_SIZE; i++) {
                    if (m_ram[i] != c_ram[i]) {
                        fprintf(stderr, "func_8003AC9C: %s: slot %d key 0x%X: ram differs at 0x%X: C 0x%02X model 0x%02X (returns C 0x%X model 0x%X)\n", what, slot, key, i, c_ram[i], m_ram[i],
                                (u32)ret_c, (u32)ret_m);
                        break;
                    }
                }
            }
            FT_CHECK(ret_m == ret_c);
            FT_CHECK(memcmp(m_ram, c_ram, PS1_RAM_SIZE) == 0);
        } else if (ret_m != ret_c || memcmp(m_ram, c_ram, PS1_RAM_SIZE) != 0) {
            rejected[f]++;
        }
    }
    /* the collateral control: a byte the function never writes, flipped in a copy of the C result, must be seen */
    memcpy(m_ram, c_ram, PS1_RAM_SIZE);
    m_ram[IDX_W8 + (u32)slot * 12u + 4] ^= 1;
    FT_CHECK(memcmp(m_ram, c_ram, PS1_RAM_SIZE) != 0);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
}

void functest_func_8003AC9C(void) {
    u32 i, n;
    static const u32 NS[] = {0, 1, 2, 5, 40, 0x7FE, 0x7FF};

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    /* literal rows: n records, keys 0x71000000 + (i << 8) + 3, nodes 0xA0100000 + (i << 6) + 1 */
    build(5, 0);
    run("hit at record 0, slot 0", 0, 0x71000003, 0, 1, 0xA0100001u, rd32(ps1ram, IDX_W8));
    build(5, 0);
    run("hit at record 3, slot 1", 1, 0x71000303, 0, 1, 0xA0100000u + (3u << 6) + 1u, rd32(ps1ram, IDX_W8 + 12));
    build(5, 0);
    run("hit at the last record 4, slot 7", 7, 0x71000403, 0, 1, 0xA0100000u + (4u << 6) + 1u, rd32(ps1ram, IDX_W8 + 84));
    build(5, 0);
    run("miss: store 0", 2, 0x12345678, 0, 1, 0, rd32(ps1ram, IDX_W8 + 24));
    build(5, 0);
    run("the terminator's key is not looked at (record 5)", 3, 0x71000503, 0, 1, 0, rd32(ps1ram, IDX_W8 + 36));
    build(5, 0);
    run("key 0 misses", 4, 0, 0, 1, 0, rd32(ps1ram, IDX_W8 + 48));
    build(5, 0);
    run("negative key misses", 0x7FF, -1, 0, 1, 0, rd32(ps1ram, IDX_W8 + 0x7FFu * 12u));
    build(0, 0);
    run("n = 0: the first node is the terminator, key of record 0 never tested", 9, 0x71000003, 0, 1, 0, rd32(ps1ram, IDX_W8 + 108));
    build(5, 0);
    wr32(ps1ram, IDX_W8 + 5 * 12, 0);
    run("old word 0 is returned as 0", 5, 0x71000103, 0, 1, 0xA0100000u + (1u << 6) + 1u, 0);
    build(5, 0);
    wr32(ps1ram, IDX_W8 + 0x7FF * 12, (1u << 31) | 0x0F000001u);
    run("slot 0x7FF, old word with the sign bit", 0x7FF, 0x71000203, 0, 1, 0xA0100000u + (2u << 6) + 1u, 0x8F000001u);

    /* sweeps: table sizes x slots x keys (hits, the terminator's key, decoys, misses, 0, negative) */
    for (n = 0; n < sizeof(NS) / sizeof(NS[0]); n++) {
        for (i = 0; i < 700; i++) {
            u32 nn = NS[n], r = rng();
            s32 slot, key;

            build(nn, r & 0x3Fu);
            slot = (s32)((r >> 8) % NREC);
            if ((r >> 4) % 11u == 0) {
                slot = (s32)NREC - 1;
            }
            switch ((r >> 20) % 7u) {
            case 0: key = (nn ? (s32)(0x71000000u + ((rng() % nn) << 8) + 3u + (r & 0x3Fu)) : 1); break; /* a record's key */
            case 1: key = (s32)(0x71000000u + (nn << 8) + 3u + (r & 0x3Fu)); break;                    /* the terminator's key */
            case 2: key = 0x7F7F7F01; break;                                                           /* the decoy behind it */
            case 3: key = 0; break;
            case 4: key = (s32)rng(); break;
            case 5: key = -1; break;
            default: key = (s32)(0x5A5A0001u | (rng() & 0xFFFEu)); break; /* a sentinel word of the table's filler */
            }
            run("sweep", slot, key, (i < 60) || ((r & 0xFFu) == 0), 0, 0, 0);
        }
    }
    FT_CHECK(ncases > 4900);
    FT_CHECK(nhit > 300 && nmiss > 300 && nzero > 100);
    for (i = F_NEW_RETURNED; i < F_NFLAW; i++) {
        if (!rejected[i]) {
            fprintf(stderr, "func_8003AC9C: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    printf("func_8003AC9C: %d cases (hit %d, miss %d, key 0 %d); flawed models rejected: %d %d %d %d %d %d %d\n", ncases, nhit, nmiss, nzero, rejected[1], rejected[2], rejected[3], rejected[4],
           rejected[5], rejected[6], rejected[7]);
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
