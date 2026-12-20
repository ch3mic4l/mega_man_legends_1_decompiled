/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record indices, key and node words derived by hand from the asm. */
/* Equivalence test of `Stage_idx_swap_node` (src/main/game_80037534.c, MATCHING since m7-swfix16): "swap the node address of IDX record `slot` for the one the HED table pairs with `key`".
 * The expectation comes from the original asm (Stage_idx_swap_node.s of the matching build's split), in its order:
 *
 *   s0 = slot * 12 (sll 1, addu slot, sll 2: 32-bit); s1 = the word at D_8015C008 + s0 (the old node word, read BEFORE the call); v0 = Stage_hed_find_node(key); the word at
 *   D_8015C008 + s0 = v0; return s1. Nothing else is written.
 *
 * Stage_hed_find_node is defined in the same object, so `ld --wrap` does not reach it. Two kinds of fixture:
 *   (A) integration: the production callee on a HED table built here: the lookup is observable through the word stored, with distinct nonzero node words per record, so the key
 *       the function passes on (arg1, not arg0), the record it writes (slot * 12) and the value returned (the old word, not the new one) are each fixed by the result;
 *   (B) the call itself: pc_functest links a -fno-inline, weakened copy of game_80037534.c (tools/pc/configure_pc.py, FUNCTEST_DOUBLES, FUNCTEST_REAL_ALIAS) and wraps.c's strong
 *       Stage_hed_find_node calls `ft_hook_Stage_hed_find_node` when it is set (never in pc_game). The hook here records the key, the call count, the entry memory (the IDX record's word,
 *       which must still be the old one, and the first HED record) and, as its scripted effect, overwrites that IDX word with a third value during the call, so a load of the
 *       old word before the call (the asm: s1 before the jal) gives a different return than one after it. It returns a scripted node word.
 * The expectation does not call the C: (1) `asm_model()`, the asm's steps with its registers and an independent lookup (the walk of the HED table written from the asm's
 * description: stop at a zero node word or 0x800 records), and `asm_model_dbl()` for (B); (2) literal rows (a hit at record 0, 1, last, a miss, the key of a record behind the
 * terminator, key 0, a negative key, slot 0, 1, 0x7FF, a record whose old word is 0); (3) a construction (the first key equal before the first zero node, else 0).
 * Every result is compared with an INDEPENDENT COMPLETE IMAGE: the initial snapshot of the 2 MiB `ps1ram` plus the one four-byte replacement the function is specified to make
 * (the row's literal value for (2), the constructed one otherwise, the scripted return for (B)), for the C and for the unflawed model; the model-versus-C equality alone could not see
 * a store both make. Each result is also copied with one byte changed (a far byte, the byte before and after the record's word, the next record's word, the first and last byte of
 * RAM) and that same image check must reject it, while the two changed copies still equal each other (a shared stray store). Flawed models (the new word returned, the key replaced
 * by the slot, the record slot * 8, the record + 4, the store skipped, the old word read after the store, a stray store; for (B) the slot as the key, a second call, the old word
 * loaded after the call) must each be rejected. Slots 0..0x7FF only (the records of the table; a negative or huge slot wraps in 32 bits on the PS1 and is a 64-bit offset here: not
 * reachable, the callers pass a record number). The IDX array and the HED table cannot overlap (0x8015C000 and 0x8013A000, 0x4000 bytes apart at least), so no placement
 * overlap exists to test. The callee is C (no asm callee on the path). */
#include "functest.h"

#include "common.h"
#include "wraps.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 Stage_idx_swap_node(s32 slot, s32 key);

#define HED_OFF 0x0013A000u /* STAGE_HED: records of a key word and a node word */
#define IDX_W8 0x0015C008u  /* D_8015C008: the word at +8 of IDX record 0; 12 bytes per record */
#define NREC 0x800u

static u8 init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE];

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

/* the asm's lookup, from Stage_hed_find_node.s's description: the node word of record 0 first; then the walk by byte offset i += 8 while the node word is nonzero, at most 0x800 records */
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
        img[0x1F0000] ^= 1; /* PS1-layout: a stray byte of the RAM image, outside the IDX and HED records */
    }
    return (s32)(flaw == F_NEW_RETURNED ? v0 : s1);
}

static int ncases, nhit, nmiss, nzero, nbcases;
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

/* the one comparison every result goes through: the whole 2 MiB against the expected image */
static int image_equal(const u8 *got, const u8 *want) {
    return memcmp(got, want, PS1_RAM_SIZE) == 0;
}

static void report_diff(const char *what, s32 slot, s32 key, const u8 *a, const u8 *b, const char *which) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Stage_idx_swap_node: %s: slot %d key 0x%X: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, slot, key, which, i, a[i], b[i]);
            return;
        }
    }
}

static int stray_pos;
static int ncontrols;

/* a result copied with one byte changed must not equal the expected image: a far byte, the byte before the record's word, the one after it, the first byte of the next record's word,
 * the first and last byte of RAM (a literal row tries all of them, a sweep row one in turn) */
static void stray_controls(const u8 *res, const u8 *want, u32 rec, int all) {
    u32 pos[6], k, lo, hi;

    pos[0] = 0x1F0010u;
    pos[1] = rec - 1u;
    pos[2] = rec + 4u;
    pos[3] = rec + 12u;
    pos[4] = 0;
    pos[5] = PS1_RAM_SIZE - 1u;
    lo = all ? 0u : (u32)(stray_pos++ % 6);
    hi = all ? 6u : lo + 1u;
    for (k = lo; k < hi; k++) {
        memcpy(tmp_ram, res, PS1_RAM_SIZE);
        tmp_ram[pos[k]] ^= 1;
        ncontrols++;
        FT_CHECK(!image_equal(tmp_ram, want));
    }
}

static void run(const char *what, s32 slot, s32 key, int with_flaws, int have_want, u32 want_new, u32 want_ret) {
    int f;
    s32 ret_c, ret_m;
    u32 old_w = rd32(ps1ram, IDX_W8 + (u32)slot * 12u);

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    ret_c = Stage_idx_swap_node(slot, key);
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    ncases++;

    /* (3) by construction */
    {
        u32 n = 0, want = 0, rec = IDX_W8 + (u32)slot * 12u;

        while (n < NREC && rd32(init_ram, HED_OFF + 8 * n + 4) != 0) {
            if (rd32(init_ram, HED_OFF + 8 * n) == (u32)key) {
                want = rd32(init_ram, HED_OFF + 8 * n + 4);
                break;
            }
            n++;
        }
        FT_CHECK((u32)ret_c == old_w);
        FT_CHECK(rd32(c_ram, rec) == want);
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
            if (rd32(c_ram, rec) != want_new || (u32)ret_c != want_ret) {
                fprintf(stderr, "Stage_idx_swap_node: %s: stored 0x%X returned 0x%X, want 0x%X / 0x%X\n", what, rd32(c_ram, rec), (u32)ret_c, want_new, want_ret);
            }
            FT_CHECK(rd32(c_ram, rec) == want_new);
            FT_CHECK((u32)ret_c == want_ret);
            FT_CHECK(want_new == want && want_ret == old_w); /* the row and the construction agree */
        }
        /* the independent complete image: the initial snapshot and the one four-byte replacement (the row's literal value, else the constructed one) */
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        wr32(exp_ram, rec, have_want ? want_new : want);
        if (!image_equal(c_ram, exp_ram)) {
            report_diff(what, slot, key, c_ram, exp_ram, "C vs the expected image");
        }
        FT_CHECK(image_equal(c_ram, exp_ram));
        stray_controls(c_ram, exp_ram, rec, have_want);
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
                report_diff(what, slot, key, m_ram, c_ram, "model vs C");
            }
            FT_CHECK(ret_m == ret_c);
            FT_CHECK(memcmp(m_ram, c_ram, PS1_RAM_SIZE) == 0);
            FT_CHECK(image_equal(m_ram, exp_ram)); /* the unflawed model against the independent image, too */
            stray_controls(m_ram, exp_ram, IDX_W8 + (u32)slot * 12u, have_want);
            if (have_want || (ncases & 7) == 0) { /* a shared stray store: invisible to C-versus-model, rejected by the image check */
                memcpy(tmp_ram, c_ram, PS1_RAM_SIZE);
                memcpy(tmp2_ram, m_ram, PS1_RAM_SIZE);
                tmp_ram[0x1F0010] ^= 1;
                tmp2_ram[0x1F0010] ^= 1;
                FT_CHECK(memcmp(tmp_ram, tmp2_ram, PS1_RAM_SIZE) == 0);
                FT_CHECK(!image_equal(tmp_ram, exp_ram) && !image_equal(tmp2_ram, exp_ram));
            }
        } else if (ret_m != ret_c || memcmp(m_ram, c_ram, PS1_RAM_SIZE) != 0 || !image_equal(m_ram, exp_ram)) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
}

/* ---- (B) the call itself: the recording replacement of Stage_hed_find_node (ft_hook_Stage_hed_find_node) and the asm model with the same one ---- */
#define DL_MAX 4
typedef struct {
    u32 calls;
    s32 key[DL_MAX];
    u32 idx_word[DL_MAX]; /* the IDX record's word at entry */
    u32 hed[DL_MAX][3];   /* the first HED record's key, node and the next key at entry */
} DblLog;

static DblLog dl_c, dl_m;
static u32 d_off, d_ret, d_effect; /* the IDX word's offset, the node word the replacement returns, the value it leaves in the IDX word during the call */

static void dbl_do(u8 *img, DblLog *l, s32 key) {
    if (l->calls < DL_MAX) {
        l->key[l->calls] = key;
        l->idx_word[l->calls] = rd32(img, d_off);
        l->hed[l->calls][0] = rd32(img, HED_OFF);
        l->hed[l->calls][1] = rd32(img, HED_OFF + 4);
        l->hed[l->calls][2] = rd32(img, HED_OFF + 8);
    }
    l->calls++;
    wr32(img, d_off, d_effect); /* the scripted effect: a load of the IDX word after the call sees this */
}

static s32 hook_c(s32 key) {
    dbl_do(ps1ram, &dl_c, key);
    return (s32)d_ret;
}

enum { D_NONE, D_SLOT_KEY, D_TWO_CALLS, D_LOAD_AFTER, D_NFLAW };
static const char *const DFLAW_NAME[D_NFLAW] = {"none", "the slot as the key", "a second call", "old word loaded after the call"};
static int drejected[D_NFLAW];

static s32 asm_dbl_call(u8 *img, s32 key) {
    dbl_do(img, &dl_m, key);
    return (s32)d_ret;
}

/* the asm's steps with the replacement: s1 = the old word (before the jal), v0 = the callee's result, the word = v0, return s1 */
static s32 asm_model_dbl(u8 *img, s32 slot, s32 key, int flaw) {
    u32 s0, s1, v0, a;

    s0 = (u32)slot << 1;
    s0 = s0 + (u32)slot;
    s0 = s0 << 2;
    a = IDX_W8 + s0;
    s1 = rd32(img, a);
    v0 = (u32)asm_dbl_call(img, flaw == D_SLOT_KEY ? slot : key);
    if (flaw == D_TWO_CALLS) {
        v0 = (u32)asm_dbl_call(img, key);
    }
    if (flaw == D_LOAD_AFTER) {
        s1 = rd32(img, a);
    }
    wr32(img, a, v0);
    return (s32)s1;
}

/* one fixture: the C and the models against the literal expectations (key, one call, the entry memory, the return, the image) */
static void run_dbl(const char *what, s32 slot, s32 key, u32 ret, u32 effect, int with_flaws) {
    u32 rec = IDX_W8 + (u32)slot * 12u, old_w = rd32(ps1ram, rec), h0 = rd32(ps1ram, HED_OFF), h1 = rd32(ps1ram, HED_OFF + 4), h2 = rd32(ps1ram, HED_OFF + 8);
    s32 ret_c, ret_m;
    int f;

    FT_CHECK(effect != old_w && effect != ret && ret != old_w); /* the three values tell the loads and the store apart */
    d_off = rec;
    d_ret = ret;
    d_effect = effect;
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memset(&dl_c, 0, sizeof(dl_c));
    ft_hook_Stage_hed_find_node = hook_c;
    ret_c = Stage_idx_swap_node(slot, key);
    ft_hook_Stage_hed_find_node = NULL;
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    nbcases++;

    memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
    wr32(exp_ram, rec, ret);
    if (!(dl_c.calls == 1 && dl_c.key[0] == key && dl_c.idx_word[0] == old_w && dl_c.hed[0][0] == h0 && dl_c.hed[0][1] == h1 && dl_c.hed[0][2] == h2 && (u32)ret_c == old_w &&
          image_equal(c_ram, exp_ram))) {
        fprintf(stderr, "Stage_idx_swap_node: %s: calls %u key 0x%X (want 0x%X) entry word 0x%X (want 0x%X) returned 0x%X (want 0x%X)\n", what, dl_c.calls, (u32)dl_c.key[0], (u32)key,
                dl_c.idx_word[0], old_w, (u32)ret_c, old_w);
        report_diff(what, slot, key, c_ram, exp_ram, "C vs the expected image");
    }
    FT_CHECK(dl_c.calls == 1);                     /* exactly one call */
    FT_CHECK(dl_c.key[0] == key);                  /* with the key, not the slot */
    FT_CHECK(dl_c.idx_word[0] == old_w);           /* the record was not touched before the call */
    FT_CHECK(dl_c.hed[0][0] == h0 && dl_c.hed[0][1] == h1 && dl_c.hed[0][2] == h2);
    FT_CHECK((u32)ret_c == old_w);                 /* the old word loaded before the call, not the effect */
    FT_CHECK(image_equal(c_ram, exp_ram));         /* the initial image and the one replacement; the effect did not survive */
    stray_controls(c_ram, exp_ram, rec, 1);

    for (f = 0; f < D_NFLAW; f++) {
        if (f != D_NONE && (!with_flaws || drejected[f] > 8)) {
            continue;
        }
        memcpy(m_ram, init_ram, PS1_RAM_SIZE);
        memset(&dl_m, 0, sizeof(dl_m));
        ret_m = asm_model_dbl(m_ram, slot, key, f);
        {
            int ok = dl_m.calls == 1 && dl_m.key[0] == key && dl_m.idx_word[0] == old_w && dl_m.hed[0][0] == h0 && dl_m.hed[0][1] == h1 && dl_m.hed[0][2] == h2 &&
                     (u32)ret_m == old_w && image_equal(m_ram, exp_ram);

            if (f == D_NONE) {
                FT_CHECK(ok);
                FT_CHECK(dl_m.calls == dl_c.calls && dl_m.key[0] == dl_c.key[0] && dl_m.idx_word[0] == dl_c.idx_word[0] && ret_m == ret_c);
            } else if (!ok) {
                drejected[f]++;
            }
        }
    }
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
}

void functest_Stage_idx_swap_node(void) {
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
    /* (B) the call: exact key, one call, the entry memory, the old word loaded before it; wrong-argument, extra-call and delayed-load models rejected */
    {
        static const s32 BKEYS[] = {0x71000003, 0, -1, (s32)(1u << 31), 0x12345678, 0x71000403, 0x7F7F7F01};
        static const s32 BSLOTS[] = {0, 1, 7, 0x3FF, 0x7FF};
        static const u32 BRETS[] = {0, 0xA0DEC0DEu, (1u << 31) | 1u, 0xA0100041u};

        for (i = 0; i < 90; i++) {
            u32 r = rng();
            s32 slot = BSLOTS[r % 5u], key = BKEYS[(r >> 4) % 7u];
            u32 ret = BRETS[(r >> 8) % 4u], effect = 0xE1E1E100u + (r >> 24);

            build(5, 0);
            if (i == 0) {
                wr32(ps1ram, IDX_W8 + (u32)slot * 12u, 0); /* a zero old word: the load before the call is 0, the effect is not */
            }
            if (ret == rd32(ps1ram, IDX_W8 + (u32)slot * 12u)) {
                ret ^= 0x1000u;
            }
            run_dbl("hook", slot, key, ret, effect, 1);
        }
        for (i = 0; i < 700; i++) {
            u32 r = rng();
            s32 slot = (s32)((r >> 8) % NREC), key = (s32)rng();
            u32 ret = rng() | 1u, effect = rng() | 2u;

            build(40, r & 0x3Fu);
            if (ret == rd32(ps1ram, IDX_W8 + (u32)slot * 12u) || effect == ret || effect == rd32(ps1ram, IDX_W8 + (u32)slot * 12u)) {
                continue;
            }
            run_dbl("hook sweep", slot, key, ret, effect, 0);
        }
        FT_CHECK(nbcases > 400);
        for (i = D_SLOT_KEY; i < D_NFLAW; i++) {
            if (!drejected[i]) {
                fprintf(stderr, "Stage_idx_swap_node: the flawed call model \"%s\" was never rejected\n", DFLAW_NAME[i]);
            }
            FT_CHECK(drejected[i] > 0);
        }
    }
    FT_CHECK(ft_hook_Stage_hed_find_node == NULL);
    FT_CHECK(ncontrols > 1000);
    FT_CHECK(ncases > 4900);
    FT_CHECK(nhit > 300 && nmiss > 300 && nzero > 100);
    for (i = F_NEW_RETURNED; i < F_NFLAW; i++) {
        if (!rejected[i]) {
            fprintf(stderr, "Stage_idx_swap_node: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    printf("Stage_idx_swap_node: %d cases (hit %d, miss %d, key 0 %d; %d with the recording callee); %d stray-byte controls; flawed models rejected: %d %d %d %d %d %d %d; call models: %d %d %d\n", ncases,
           nhit, nmiss, nzero, nbcases, ncontrols, rejected[1], rejected[2], rejected[3], rejected[4], rejected[5], rejected[6], rejected[7], drejected[1], drejected[2], drejected[3]);
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
