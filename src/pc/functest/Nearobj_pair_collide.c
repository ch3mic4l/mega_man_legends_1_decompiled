/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, masks, link words and expected words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Nearobj_pair_collide` (src/main/nearobj_collide.c, 2,060 bytes of asm, Nearobj_pair_collide.s of the matching build's split): the pair test of
 * two records of the near-object table. It has no callee. With i = *pi, j = *pj (the caller's two words), the records Nearobj_table[k] (12 bytes: halfwords x, y, z, flags,
 * word link; PS1 address 0x800A2F48), the words G[k] = Nearobj_entry_value[k], and the asm's instruction order:
 *
 *   - copy the first 8 bytes of record i to the stack at +0 (A0 = x, y, z, w) and of record j to +0x10 (B0); fa, fb = the flag halfwords; sa = fa & 0x1FF, sb = fb & 0x1FF,
 *     reach = 4 (sa + sb), limit = 2 reach (unsigned), ma = (fa & 0x600) >> 9, mb = (fb & 0x600) >> 9; the copies' w halfwords become 4 sa and 4 sb;
 *   - separated: limit < (unsigned)(A0.x - B0.x + reach), or the same with y, or with z: then *pi += 1 when ma != 0, *pj += 1 when mb != 0, return;
 *   - otherwise: stepA = 9 and, when ma != 0, A1 = (x, y, z of record *pi + 1, w = 4 * (its flags & 0x1FF)) at stack +8, stepA = 8 >> ma, *pi += 1; the same for B with *pj,
 *     stack +0x18 and stepB. A second point that was not loaded is stack the asm never wrote (A1: it keeps what an earlier call left, see below);
 *   - walk: t1 = 0, += stepA while t1 < 9 (t5 = 8 - t1); inside it t3 = 0, t4 = 8, t3 += stepB and t4 -= stepB while t3 < 9: c = each component of
 *     (A0 t5 + A1 t1) - (B0 t4 + B1 t3), divided by 8 truncating toward zero (v < 0 ? v + 7 : v, arithmetic shift 3); r = (wA0 t5 + wA1 t1 + wB0 t4 + wB1 t3) / 8 the same way;
 *     the sample misses when (signed, 32-bit wrapping) r * r < dx * dx + dy * dy + dz * dz; the first sample that does not miss is the hit;
 *   - the hit, first half (loads in this order: link of record *pi, G[*pj], G[*pi], the object word, the flags of record *pj): object = link & 0x7FFFFF,
 *     word = *object | (G[*pj] & 0xFF000000), plus G[*pj] & 0xFFFF when ((G[*pi] & 0xFF0000) << ((flags of *pj >> 13) + 8)) is not negative; the word is stored; when
 *     link & 0x800000: halfwords at object + 8, +0xA, +0xC, +0xE = B0 - B1 and 0 when mb != 0, else (B0 t4 + B1 t3) / 8 (each component) and 1;
 *   - second half, the same with *pi and *pj exchanged, every load AFTER the first half's stores (link of record *pj, G[*pi], G[*pj], the word, the flags of record *pi):
 *     word = *object | (G[*pi] & 0xFF000000), plus G[*pi] & 0xFFFF when ((G[*pj] & 0xFF0000) << ((flags of *pi >> 13) + 8)) is not negative; halfwords = A0 - A1 and 0
 *     when ma != 0, else (A0 t4 + A1 t3) / 8 and 1: the weights (t4, t3) of the SECOND point's walk, as the asm uses them. *pi and *pj here are the incremented indices.
 *
 * The stack history, and the one place the C departs from the asm. The asm writes the A1 slots (stack +8..+0xE) only in the merged-A branch and never clears them, so a
 * call that does not merge A sees the endpoint of the last call at that stack depth that did; the one read that shows it is the second half's centre (ma == 0, mb != 0,
 * t3 != 0, link flag of the second record: (A0 t4 + A1 t3) / 8). The C carries the four halfwords as the caller's `keep` (Nearobj_collide_pairs owns it for one pass of its loop,
 * zeroed before the first call), the model as the same four halfwords in the stack image, written back after each call: both are exactly the asm's slots. What neither
 * can reproduce is the residue of the stack at the FIRST call of a pass (whatever an earlier function left there): both take 0. The game was measured not to reach either
 * case (docs/hard-ptrorder.md). `keep` is an input and an output of every call, so a sequence is run with one `keep` for the model and one for the C, and the expected `keep` after
 * each call is listed by hand (`SStep.ek`).
 *
 * The memory: the test owns two windows of `ps1ram` (the table with its gap and G, 0x498 bytes from 0xA2F48; the object arena, 0x800 bytes at 0x150000, the objects 0x20
 * bytes apart so that a stray store beside one is visible). The complete rest of `ps1ram` (2 MiB) and of the scratchpad (8 KiB) is compared with its state before the
 * test after the model and after the C, a run that changed a byte gets the whole state restored before the next, and the test ends by checking that it did change the
 * windows and that the complete starting state is back.
 *
 * Expectations. (1) The literal rows (`rows`, 46; the images start from a zero endpoint): the complete image (both windows and the two index words) = the initial image plus the changes listed by hand, in
 * order. They cover: the three separations (x, y, z; the unsigned wrap of a negative sum; one past the limit on both sides; the merge bits advancing one or both indices);
 * boxes that pass at the limit with spheres touching, missing and overlapping; hits with no merge, every link-flag combination, the class and add-condition combinations
 * (classes 0..7 against both bit tests); A merged, B merged and both merged with every merge value (1, 2, 3) and the first sample that hits, the samples a wrong step would
 * hit or miss (one row per step, each merge value), hits at the first and at later samples; the 32-bit wrap row (a far second point, the sum of squares above 2^31 calls a
 * hit); the aliases (both links on one object, the object on the link word of the other record, on G[i], on G[j], on the flags of record i, the second object on the first
 * one's halfwords). The numbers of the rows without a search were derived by hand from the description above (the comment on each row says what it shows); the rows with
 * merges and the samples were found by a search and their images computed with an independent transliteration of the asm written outside the repository (Python, from
 * Nearobj_pair_collide.s), several checked again by hand. (2) `model()`, the asm instruction by instruction in its load and store order over `ps1ram`, run first on the initial
 * state, then the state restored and the C run: model == literal == C on the complete image. Controls: the collateral-store control inside the windows (`fi_control`), the
 * outside-the-windows stray stores (`outside_controls`: 11 places) and the flawed models (`model_controls`, `NWRONG` = 32: stale loads in the second half of the word, the
 * link, G and the class; the garbage word; floor division and a wrong correction; an unsigned and a signed compare; reach; the add condition inverted in both halves;
 * a signed box compare; the last halfword swapped; the merge step; the index advances on separation; no top byte OR; the class of the wrong record; the link of the
 * un-incremented record; the weights of the second half; the merge mask; the w of the copy; the link flag bit; no dz; the loop bound; the centre of the wrong record; and six on the history: the endpoint zeroed at entry (the C of the first attempt), cleared on a separated call, not kept on a miss,
 * kept only once, w or z lost), each of which must differ from the literal image on at least one row or sequence step (the C is not involved). The
 * rows alone cannot reject the history models (each starts from a zero endpoint); the sequences do.
 * (2b) The sequences (`seqs`, 5, 13 calls): rows run one after the other on one stack, a nonzero endpoint carried from a merged-A call (or from several, the later one
 * replacing the earlier, a separated or missing call in between, a read that does not clear it) to a call that reads it: the model, the C and the literal image of every
 * step (the rows' images with the changed halfwords listed in `SStep.p`) and the expected endpoint after it agree. (3) 30,000 seeded single cases and 20,000 seeded sequences of 2..4 calls on one stack (one in four starting from a random nonzero endpoint, which the model and the C must
 * carry alike), counted, with the paths counted by the model (every first
 * separating axis, separated with a merge, a walk without a hit, hits at the first and later t1 and t3, wrapped sums, a read of the unwritten second point, the four
 * merge values of A against the four of B, both link flags, both add conditions, the two objects on one address, objects in the tables, an endpoint written (kwrite) and read (kread)), each above 150.
 * What no case shows: a misaligned object address (the asm's lw would fault), an object or a derived address outside the windows, indices whose records lie outside the
 * 64-entry table. */
#include "functest.h"

#include "fullimg.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void Nearobj_pair_collide(u32 *pi, u32 *pj, s16 *keep);

#define TAB_OFF 0x000A2F48u /* Nearobj_table: 64 records of 12 bytes */
#define NREC 64u
#define GT_OFF 0x000A32E0u /* Nearobj_entry_value: 64 words */
#define TG_LEN (GT_OFF + 4u * NREC - TAB_OFF)
#define AR_OFF 0x00150000u /* the object arena */
#define AR_LEN 0x800u
#define OB(n) (AR_OFF + 8u + 0x20u * (u32)(n)) /* object n: the word at +0, the halfwords at +8..+0xF; 8 bytes of margin before it, 0x10 after */
#define REC(k) (TAB_OFF + 12u * (u32)(k))
#define GW(k) (GT_OFF + 4u * (u32)(k))
#define FLAG 0x800000u
#define LK(id, f, addr) (((u32)(id) << 24) | ((f) ? FLAG : 0u) | (addr))

typedef struct {
    u8 tg[TG_LEN];
    u8 ar[AR_LEN];
    u32 i, j;
    s16 keep[4]; /* last: the literal comparison of a plain row stops before it (the endpoint the call leaves is checked by the sequences) */
} Img;
#define IMG_MEM (sizeof(Img) - sizeof(((Img *)0)->keep))

typedef struct {
    u8 tg[TG_LEN];
    u8 ar[AR_LEN];
    u32 ni, nj;
} Case;

typedef struct {
    u8 k;
    s16 x, y, z;
    u16 fl;
    u32 lk;
} RR;
typedef struct {
    u8 k;
    u32 g;
} RG;
typedef struct {
    u32 off, val;
} RO;
typedef struct {
    u32 off, size, val;
} RM;
typedef struct {
    const char *what;
    u32 ni, nj, ei, ej;
    u8 nrec, ng, now, nmod;
    RR rec[6];
    RG g[6];
    RO ow[6];
    RM mod[12];
} Row;

static u32 rng_state = 0x346AC1u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u8 sentinel(u32 k) { return (u8)(0xA5u ^ (k * 0x2Fu) ^ (k >> 8)); }
static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u8 *ram(u32 phys) { return ps1ram + phys; }

static int g_wrong;
static unsigned fx_fail;
static char g_what[96];
#define RK(c) do { if (!(c)) { fx_fail++; fprintf(stderr, "Nearobj_pair_collide (%s): check failed: %s (line %d)\n", g_what, #c, __LINE__); } } while (0)

/* ---- the fixture ---- */
/* the host byte of a physical address in the case's two windows, NULL outside them */
static u8 *cptr(Case *c, u32 phys, u32 size) {
    if (phys >= TAB_OFF && phys + size <= TAB_OFF + TG_LEN)
        return c->tg + (phys - TAB_OFF);
    if (phys >= AR_OFF && phys + size <= AR_OFF + AR_LEN)
        return c->ar + (phys - AR_OFF);
    return NULL;
}
static void cput(Case *c, u32 phys, u32 size, u32 v) {
    u8 *p = cptr(c, phys, size);

    if (p == NULL) {
        fx_fail++;
        fprintf(stderr, "Nearobj_pair_collide: fixture address 0x%X is outside the windows\n", phys);
        return;
    }
    if (size == 4)
        wr32(p, v);
    else
        wr16(p, v);
}
static void put_rec(Case *c, u32 k, s32 x, s32 y, s32 z, u32 fl, u32 lk) {
    cput(c, REC(k), 2, (u32)x);
    cput(c, REC(k) + 2, 2, (u32)y);
    cput(c, REC(k) + 4, 2, (u32)z);
    cput(c, REC(k) + 6, 2, fl);
    cput(c, REC(k) + 8, 4, lk);
}

static void setup(const Case *c) {
    memcpy(ram(TAB_OFF), c->tg, TG_LEN);
    memcpy(ram(AR_OFF), c->ar, AR_LEN);
}

static void snap(Img *im, u32 i, u32 j, const s16 *keep) {
    memcpy(im->tg, ram(TAB_OFF), TG_LEN);
    memcpy(im->ar, ram(AR_OFF), AR_LEN);
    im->i = i;
    im->j = j;
    memcpy(im->keep, keep, sizeof(im->keep));
}

typedef struct {
    u32 lo, len;
} Win;
static const Win RWIN[] = {{TAB_OFF, TG_LEN}, {AR_OFF, AR_LEN}}; /* ascending, disjoint */
#define NRWIN (sizeof(RWIN) / sizeof(RWIN[0]))
static u8 base_ram[PS1_RAM_SIZE], base_sp[PS1_SCRATCH_SIZE]; /* the machine state before the test touched anything */
static int g_dirty; /* an earlier run left a byte outside the windows changed: the next one restores the whole state first */

/* The first byte of ps1ram outside the windows or of the scratchpad that differs from the reference: 0 none, 1 ps1ram, 2 scratchpad */
static int outside_diff(u32 *off) {
    u32 pos = 0, i, k;

    for (i = 0; i <= NRWIN; i++) {
        u32 end = i < NRWIN ? RWIN[i].lo : PS1_RAM_SIZE;

        if (end > pos && memcmp(ps1ram + pos, base_ram + pos, end - pos) != 0) {
            for (k = pos; k < end; k++)
                if (ps1ram[k] != base_ram[k]) {
                    *off = k;
                    return 1;
                }
        }
        if (i < NRWIN)
            pos = RWIN[i].lo + RWIN[i].len;
    }
    if (memcmp(g_scratch, base_sp, PS1_SCRATCH_SIZE) != 0) {
        for (k = 0; k < PS1_SCRATCH_SIZE; k++)
            if (g_scratch[k] != base_sp[k]) {
                *off = k;
                return 2;
            }
    }
    return 0;
}
static void restore_base(void) {
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_sp, PS1_SCRATCH_SIZE);
}

static struct {
    int on, sp;
    u32 off;
} g_stray;
static void stray_store(void) {
    if (g_stray.on) {
        if (g_stray.sp)
            g_scratch[g_stray.off] ^= 0x5A;
        else
            ps1ram[g_stray.off] ^= 0x5A;
    }
}

/* ---- path counters (set by the model, which knows the path) ---- */
typedef struct {
    u32 n, sep[4], sep_merge, miss, hit, hit_t1_0, hit_t1_pos, hit_t3_pos, wrap, garbage_read, kread, kwrite;
    u32 ab[4][4]; /* hits by (ma, mb) */
    u32 f1[2], f2[2], add1[2], add2[2], same_obj, on_tab, on_gap;
} Cnt;
static Cnt cnt;
typedef struct {
    int sep; /* 0 not separated, 1 x, 2 y, 3 z (the first axis the asm finds) */
    int hit, t1, t3, wrap, garbage_read, kread, kwrite;
    u32 ma, mb, flag1, flag2, add1, add2, obj1, obj2;
} Path;
static Path g_path;

/* ---- the asm ---- */
static s32 lh_(const u8 *sp, u32 o) { s16 v; memcpy(&v, sp + o, 2); return v; }
static u32 lhu_(const u8 *sp, u32 o) { u16 v; memcpy(&v, sp + o, 2); return v; }
static void sh_(u8 *sp, u32 o, u32 v) { u16 h = (u16)v; memcpy(sp + o, &h, 2); }

#define W(n) (g_wrong == (n))
enum {
    W_STALE_WORD = 1, W_STALE_LINK, W_STALE_G, W_STALE_CLS, W_GARBAGE, W_FLOOR, W_USIGN, W_REACH, W_ADDINV1, W_BOXSIGN, W_H3SWAP, W_STEP, W_SEPJ, W_SEPNM, W_NOOR, W_ADDINV2,
    W_CLSROLE, W_PREINC_LINK, W_WEIGHTS, W_MASK, W_W4, W_FLAGBIT, W_NODZ, W_LOOP, W_HALVES, W_DIV3,
    /* the history of the A1 slots (the sequences reject these; the single rows start from a zero endpoint and cannot) */
    W_ZEROKEEP, W_KEEPSEP, W_KEEPMISS, W_KEEPONCE, W_KEEPW, W_KEEPZ, NWRONG = W_KEEPZ
};

static s32 div8(s32 v) { /* bgez / addiu 7 / sra 3 */
    if (W(W_FLOOR))
        return v >> 3;
    if (v < 0)
        v += W(W_DIV3) ? 3 : 7;
    return v >> 3;
}

/* The asm's code, in its order, over ps1ram; pi and pj are the caller's two words, sp the stack it runs on (model() below). `g_wrong` != 0 is a flawed copy for the controls. */
static void model_run(u32 *pi, u32 *pj, u8 *sp) {
    u32 f1, f2, v1, a0, lim, reach, ma, mb, stepA, stepB, k, i0, j0, ia, ib, t2, ti, tj, a3, cls, wd;
    u32 pre_w2 = 0, pre_l2 = 0, pre_gi = 0, pre_gj = 0, pre_f2 = 0;
    s32 t1, t3, t4, t5, c[3], r, rr;

    memset(&g_path, 0, sizeof(g_path));
    i0 = *pi;
    memcpy(sp, ram(REC(i0)), 8);
    j0 = *pj;
    memcpy(sp + 0x10, ram(REC(j0)), 8);
    f1 = lhu_(sp, 6);
    f2 = lhu_(sp, 0x16);
    v1 = f1 & 0x1FF;
    a0 = f2 & 0x1FF;
    reach = (a0 + v1) << 2;
    if (W(W_REACH))
        reach = (a0 + v1) * 3;
    lim = reach << 1;
    ma = W(W_MASK) ? (f1 & 0x600) >> 10 : (f1 & 0x600) >> 9;
    mb = (f2 & 0x600) >> 9;
    sh_(sp, 6, W(W_W4) ? v1 << 1 : v1 << 2);
    sh_(sp, 0x16, a0 << 2);
    g_path.ma = ma;
    g_path.mb = mb;
    for (k = 0; k < 3; k++) {
        u32 cmpv = (u32)(lh_(sp, 2 * k) - lh_(sp, 0x10 + 2 * k) + (s32)reach);
        int sepk = W(W_BOXSIGN) ? ((s32)lim < (s32)cmpv) : (lim < cmpv);

        if (sepk) {
            g_path.sep = (int)k + 1;
            break;
        }
    }
    if (g_path.sep) {
        if (ma != 0 || W(W_SEPNM))
            *pi += 1;
        if (mb != 0 && !W(W_SEPJ))
            *pj += 1;
        return;
    }
    stepA = 9;
    if (ma != 0) {
        ia = *pi + 1;
        sh_(sp, 8, rd16(ram(REC(ia))));
        sh_(sp, 0xA, rd16(ram(REC(ia) + 2)));
        sh_(sp, 0xC, rd16(ram(REC(ia) + 4)));
        sh_(sp, 0xE, (rd16(ram(REC(ia) + 6)) & 0x1FF) << 2);
        stepA = (8u >> ma) + (W(W_STEP) && ma == 3 ? 1u : 0u);
        *pi += 1;
    }
    stepB = 9;
    if (mb != 0) {
        ib = *pj + 1;
        sh_(sp, 0x18, rd16(ram(REC(ib))));
        sh_(sp, 0x1A, rd16(ram(REC(ib) + 2)));
        sh_(sp, 0x1C, rd16(ram(REC(ib) + 4)));
        sh_(sp, 0x1E, (rd16(ram(REC(ib) + 6)) & 0x1FF) << 2);
        stepB = 8u >> mb;
        *pj += 1;
    }
    for (t1 = 0;;) { /* the outer walk along A */
        t5 = 8 - t1;
        t4 = 8;
        for (t3 = 0;;) { /* the inner walk along B */
            u32 sm, r2;
            int miss;

            for (k = 0; k < 3; k++)
                c[k] = div8(lh_(sp, 2 * k) * t5 + lh_(sp, 8 + 2 * k) * t1 - (lh_(sp, 0x10 + 2 * k) * t4 + lh_(sp, 0x18 + 2 * k) * t3));
            rr = lh_(sp, 6) * t5 + lh_(sp, 0xE) * t1 + lh_(sp, 0x16) * t4 + lh_(sp, 0x1E) * t3;
            r = div8(rr);
            r2 = (u32)r * (u32)r;
            sm = (u32)c[0] * (u32)c[0] + (u32)c[1] * (u32)c[1] + (W(W_NODZ) ? 0u : (u32)c[2] * (u32)c[2]);
            miss = W(W_USIGN) ? (r2 < sm) : ((s32)r2 < (s32)sm);
            if (!miss)
                goto hit;
            t3 += (s32)stepB;
            t4 -= (s32)stepB;
            if (W(W_LOOP) ? t3 > 9 : t3 >= 9)
                break;
        }
        t1 += (s32)stepA;
        if (t1 >= 9) {
            g_path.hit = 0;
            return;
        }
    }
hit:
    g_path.hit = 1;
    g_path.t1 = t1;
    g_path.t3 = t3;
    {
        long long tr = (long long)r * r, ts = (long long)c[0] * c[0] + (long long)c[1] * c[1] + (long long)c[2] * c[2];

        g_path.wrap = tr < ts;
    }
    g_path.garbage_read = (ma == 0 && mb != 0 && t3 != 0);
    ia = *pi;
    ib = *pj;
    if (W(W_STALE_WORD))
        pre_w2 = rd32(ram(rd32(ram(REC(ib) + 8)) & 0x7FFFFF));
    if (W(W_STALE_LINK))
        pre_l2 = rd32(ram(REC(ib) + 8));
    if (W(W_STALE_G)) {
        pre_gi = rd32(ram(GW(ia)));
        pre_gj = rd32(ram(GW(ib)));
    }
    if (W(W_STALE_CLS))
        pre_f2 = rd16(ram(REC(ia) + 6));
    /* the first half: the loads (link of record *pi, G[*pj], G[*pi], the word, the flags of record *pj), then the stores */
    t2 = rd32(ram(REC(W(W_PREINC_LINK) ? i0 : ia) + 8));
    tj = rd32(ram(GW(ib)));
    ti = rd32(ram(GW(ia)));
    a3 = t2 & 0x7FFFFF;
    wd = rd32(ram(a3)) | ((tj >> 24) << 24);
    cls = rd16(ram(REC(W(W_CLSROLE) ? ia : ib) + 6)) >> 13;
    g_path.add1 = ((s32)((ti & 0xFF0000u) << (cls + 8)) >= 0);
    if (W(W_ADDINV1) ? !g_path.add1 : g_path.add1)
        wd += tj & 0xFFFFu;
    wr32(ram(a3), wd);
    g_path.obj1 = a3;
    g_path.flag1 = (t2 & (W(W_FLAGBIT) ? 0x400000u : FLAG)) != 0;
    if (g_path.flag1) {
        s32 q[3];

        for (k = 0; k < 3; k++) {
            s32 own = W(W_HALVES) ? lh_(sp, 2 * k) : lh_(sp, 0x10 + 2 * k), oth = W(W_HALVES) ? lh_(sp, 8 + 2 * k) : lh_(sp, 0x18 + 2 * k);

            q[k] = (mb != 0) ? own - oth : div8(own * t4 + oth * t3);
        }
        for (k = 0; k < 3; k++)
            wr16(ram(a3 + 8 + 2 * k), (u32)q[k]);
        wr16(ram(a3 + 0xE), (mb != 0) ? 0u : 1u);
    }
    /* the second half: every load after the first half's stores */
    t2 = W(W_STALE_LINK) ? pre_l2 : rd32(ram(REC(ib) + 8));
    ti = W(W_STALE_G) ? pre_gi : rd32(ram(GW(ia)));
    tj = W(W_STALE_G) ? pre_gj : rd32(ram(GW(ib)));
    a3 = t2 & 0x7FFFFF;
    wd = W(W_STALE_WORD) ? pre_w2 : rd32(ram(a3));
    if (!W(W_NOOR))
        wd |= (ti >> 24) << 24;
    cls = (W(W_STALE_CLS) ? pre_f2 : rd16(ram(REC(ia) + 6))) >> 13;
    g_path.add2 = ((s32)((tj & 0xFF0000u) << (cls + 8)) >= 0);
    if (W(W_ADDINV2) ? !g_path.add2 : g_path.add2)
        wd += ti & 0xFFFFu;
    wr32(ram(a3), wd);
    g_path.obj2 = a3;
    g_path.flag2 = (t2 & FLAG) != 0;
    if (g_path.flag2) {
        s32 q[3];

        for (k = 0; k < 3; k++) {
            s32 own = lh_(sp, 2 * k), oth = lh_(sp, 8 + 2 * k);

            q[k] = (ma != 0) ? own - oth : div8(own * (W(W_WEIGHTS) ? t5 : t4) + oth * (W(W_WEIGHTS) ? t1 : t3));
        }
        for (k = 0; k < 3; k++)
            wr16(ram(a3 + 8 + 2 * k), (u32)q[k]);
        wr16(ram(a3 + 0xE), (ma != 0) != W(W_H3SWAP) ? 0u : 1u);
    }
}

/* One call of the asm on the stack that the previous call at the same depth left: the A1 slots (+8..+0xE) hold `keep` (x, y, z, w) at entry, the asm writes them
 * only in the merged-A branch and never clears them, and `keep` takes them back at the exit (the separated return and a miss leave them as they were). */
static void model(u32 *pi, u32 *pj, s16 *keep) {
    u8 sp[0x20]; /* the stack: A0 at +0, A1 at +8, B0 at +0x10, B1 at +0x18 (x, y, z, w halfwords); B1 is never read with a nonzero weight unless it was written */
    s16 old[4];
    u32 k;

    memset(sp, 0, sizeof(sp));
    memcpy(old, keep, sizeof(old));
    for (k = 0; k < 4; k++)
        sh_(sp, 8 + 2 * k, W(W_GARBAGE) ? 0x5A5Au : W(W_ZEROKEEP) ? 0u : (u32)(u16)keep[k]);
    model_run(pi, pj, sp);
    for (k = 0; k < 4; k++)
        keep[k] = (s16)lhu_(sp, 8 + 2 * k);
    g_path.kwrite = (g_path.sep == 0 && g_path.ma != 0);
    g_path.kread = (g_path.hit && g_path.ma == 0 && g_path.mb != 0 && g_path.t3 != 0 && g_path.flag2 && (old[0] | old[1] | old[2]) != 0);
    if (W(W_KEEPSEP) && g_path.sep)
        memset(keep, 0, sizeof(old));
    if (W(W_KEEPMISS) && g_path.sep == 0 && !g_path.hit)
        memcpy(keep, old, sizeof(old));
    if (W(W_KEEPONCE) && (old[0] | old[1] | old[2]) != 0)
        memcpy(keep, old, sizeof(old));
    if (W(W_KEEPW))
        keep[3] = 0;
    if (W(W_KEEPZ))
        keep[2] = 0;
}

/* ---- the literal rows: the complete image = the initial image plus the changes listed by hand ---- */
static const Row rows[] = {
    {"separated on x (sizes 10: reach 80, limit 160; a - b + reach = -20 is huge unsigned): nothing changes", 2, 5, 2, 5, 2, 0, 0, 0,
     {{2, 0, 0, 0, 0x000Au, LK(0x11u, 0, OB(0))}, {5, 100, 0, 0, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{0, 0}},
     {{0, 0}},
     {{0, 0, 0}}},
    {"separated on y only (x and z pass): nothing changes", 2, 5, 2, 5, 2, 0, 0, 0,
     {{2, 0, 0, 0, 0x000Au, LK(0x11u, 0, OB(0))}, {5, 10, 500, 10, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{0, 0}},
     {{0, 0}},
     {{0, 0, 0}}},
    {"separated on z, merge bits 1 and 3: both indices advance, nothing else", 2, 5, 3, 6, 2, 0, 0, 0,
     {{2, 0, 0, 500, 0x020Au, LK(0x11u, 0, OB(0))}, {5, 0, 0, 0, 0x060Au, LK(0x22u, 0, OB(1))}},
     {{0, 0}},
     {{0, 0}},
     {{0, 0, 0}}},
    {"separated on y through the unsigned wrap (a - b + reach = -120 is huge unsigned), only A has a merge bit and its second point is on B: *pi advances, nothing else (a signed compare would walk and hit at t1 = 8)", 2, 5, 3, 5, 3, 3, 3, 0,
     {{2, 0, -200, 0, 0x020Au, LK(0x11u, 1, OB(0))}, {3, 0, 0, 0, 0x000Au, LK(0x23u, 1, OB(1))}, {5, 0, 0, 0, 0x000Au, LK(0x22u, 1, OB(2))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}},
     {{0, 0, 0}}},
    {"separated on x, only B has a merge bit (2): *pj advances", 2, 5, 2, 6, 2, 0, 0, 0,
     {{2, -300, 0, 0, 0x000Au, LK(0x11u, 0, OB(0))}, {5, 0, 0, 0, 0x040Au, LK(0x22u, 0, OB(1))}},
     {{0, 0}},
     {{0, 0}},
     {{0, 0, 0}}},
    {"separated on x one past the limit (sizes 2: reach 16, limit 32, a - b = 17): nothing changes", 2, 5, 2, 5, 2, 2, 2, 0,
     {{2, 17, 0, 0, 0x0002u, LK(0x11u, 1, OB(0))}, {5, 0, 0, 0, 0x0002u, LK(0x22u, 1, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{0, 0, 0}}},
    {"separated on x one past the limit on the negative side (a - b = -17): nothing changes", 2, 5, 2, 5, 2, 2, 2, 0,
     {{2, -17, 0, 0, 0x0002u, LK(0x11u, 1, OB(0))}, {5, 0, 0, 0, 0x0002u, LK(0x22u, 1, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{0, 0, 0}}},
    {"boxes pass at the limit (a - b = 16, sizes 2) and the spheres touch (d = r = 16): the first sample is a hit (r^2 < d^2 is false)", 2, 5, 2, 5, 2, 2, 2, 2,
     {{2, 16, 0, 0, 0x0002u, LK(0x11u, 0, OB(0))}, {5, 0, 0, 0, 0x0002u, LK(0x22u, 0, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{OB(0), 4, 0xAB020304u}, {OB(1), 4, 0x1506193Cu}}},
    {"boxes pass, spheres miss (d = (12, 12, 0), d^2 = 288 > r^2 = 256), no merge: nothing changes", 2, 5, 2, 5, 2, 2, 2, 0,
     {{2, 12, 12, 0, 0x0002u, LK(0x11u, 1, OB(0))}, {5, 0, 0, 0, 0x0002u, LK(0x22u, 1, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{0, 0, 0}}},
    {"boxes pass, spheres overlap (d = (11, 11, 0), d^2 = 242 <= 256): hit", 2, 5, 2, 5, 2, 2, 2, 2,
     {{2, 11, 11, 0, 0x0002u, LK(0x11u, 0, OB(0))}, {5, 0, 0, 0, 0x0002u, LK(0x22u, 0, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{OB(0), 4, 0xAB020304u}, {OB(1), 4, 0x1506193Cu}}},
    {"hit at (0,0), no merge, link flags clear, classes 0 and 0", 2, 5, 2, 5, 2, 2, 2, 2,
     {{2, 0, 0, 0, 0x000Au, LK(0x11u, 0, OB(0))}, {5, 30, 0, 0, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{OB(0), 4, 0xAB020304u}, {OB(1), 4, 0x1506193Cu}}},
    {"hit at (0,0), no merge, link flags set, classes 1 and 1: the centres are the points", 2, 5, 2, 5, 2, 2, 2, 10,
     {{2, -3, 4, -5, 0x200Au, LK(0x33u, 1, OB(2))}, {5, 7, -8, 9, 0x200Au, LK(0x44u, 1, OB(3))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(2), 0x0A0B0C0Du}, {OB(3), 0x0E0F1011u}},
     {{OB(2), 4, 0xAB0BD9FCu}, {OB(2)+8, 2, 0x7u}, {OB(2)+10, 2, 0xFFF8u}, {OB(2)+12, 2, 0x9u}, {OB(2)+14, 2, 0x1u}, {OB(3), 4, 0x1F0F1011u}, {OB(3)+8, 2, 0xFFFDu}, {OB(3)+10, 2, 0x4u}, {OB(3)+12, 2, 0xFFFBu}, {OB(3)+14, 2, 0x1u}}},
    {"link flag set on the first record's object only (second clear)", 2, 5, 2, 5, 2, 2, 2, 6,
     {{2, 1, 2, 3, 0x000Au, LK(0x11u, 1, OB(0))}, {5, 4, 5, 6, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{OB(0), 4, 0xAB020304u}, {OB(0)+8, 2, 0x4u}, {OB(0)+10, 2, 0x5u}, {OB(0)+12, 2, 0x6u}, {OB(0)+14, 2, 0x1u}, {OB(1), 4, 0x1506193Cu}}},
    {"link flag set on the second record's object only (first clear)", 2, 5, 2, 5, 2, 2, 2, 6,
     {{2, 1, 2, 3, 0x000Au, LK(0x11u, 0, OB(0))}, {5, 4, 5, 6, 0x000Au, LK(0x22u, 1, OB(1))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}},
     {{OB(0), 4, 0xAB020304u}, {OB(1), 4, 0x1506193Cu}, {OB(1)+8, 2, 0x1u}, {OB(1)+10, 2, 0x2u}, {OB(1)+12, 2, 0x3u}, {OB(1)+14, 2, 0x1u}}},
    {"classes i = 0, j = 7: first half tests bit 0 of G[i]'s third byte (set: no add), second tests bit 7 of G[j]'s (clear: add)", 2, 5, 2, 5, 2, 2, 2, 2,
     {{2, 1, 2, 3, 0x000Au, LK(0x11u, 0, OB(0))}, {5, 4, 5, 6, 0xE00Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11010101u}, {5, 0x2240ABCDu}},
     {{OB(0), 0x00000100u}, {OB(1), 0x00000200u}},
     {{OB(0), 4, 0x22000100u}, {OB(1), 4, 0x11000301u}}},
    {"classes i = 7, j = 0: first half tests bit 7 of G[i]'s third byte (set: no add), second tests bit 0 of G[j]'s (set: no add)", 2, 5, 2, 5, 2, 2, 2, 2,
     {{2, 1, 2, 3, 0xE00Au, LK(0x11u, 0, OB(0))}, {5, 4, 5, 6, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11800101u}, {5, 0x22010001u}},
     {{OB(0), 0x00000100u}, {OB(1), 0x00000200u}},
     {{OB(0), 4, 0x22000100u}, {OB(1), 4, 0x11000200u}}},
    {"classes i = 3, j = 4: both tests clear (add both)", 2, 5, 2, 5, 2, 2, 2, 2,
     {{2, 1, 2, 3, 0x600Au, LK(0x11u, 0, OB(0))}, {5, 4, 5, 6, 0x800Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11000101u}, {5, 0x22000001u}},
     {{OB(0), 0x0000FFFFu}, {OB(1), 0x00000200u}},
     {{OB(0), 4, 0x22010000u}, {OB(1), 4, 0x11000301u}}},
    {"A merged (step 4): sample (0,0) misses, (4,0) hits; the first half's object comes from record i + 1 after the increment", 2, 5, 3, 5, 3, 3, 2, 6,
     {{2, 0, 0, 0, 0x020Au, LK(0x55u, 1, OB(4))}, {3, 60, 60, 60, 0x400Au, LK(0x66u, 1, OB(5))}, {5, 50, 50, 50, 0x000Au, LK(0x77u, 0, OB(6))}},
     {{2, 0x2200AA55u}, {3, 0x6180F00Du}, {5, 0x7F20BEEFu}},
     {{OB(5), 0x12345678u}, {OB(6), 0x9ABCDEF0u}},
     {{OB(5), 4, 0x7F345678u}, {OB(5)+8, 2, 0x32u}, {OB(5)+10, 2, 0x32u}, {OB(5)+12, 2, 0x32u}, {OB(5)+14, 2, 0x1u}, {OB(6), 4, 0xFBBCDEF0u}}},
    {"B merged (step 2), A not: hit at (0,2); the second half's centre uses the unwritten second point of A (0 here); the class of the first half is the incremented record's (5), not the first one's", 2, 5, 2, 6, 3, 3, 2, 10,
     {{2, 50, 50, 50, 0x000Au, LK(0x31u, 1, OB(7))}, {5, 0, 0, 0, 0x040Au, LK(0x33u, 0, OB(9))}, {6, 200, 200, 200, 0xA00Au, LK(0x32u, 1, OB(8))}},
     {{2, 0x41040A0Au}, {5, 0x00001111u}, {6, 0x5240B0B0u}},
     {{OB(7), 0x0000FFFFu}, {OB(8), 0x00000001u}},
     {{OB(7), 4, 0x5200FFFFu}, {OB(7)+8, 2, 0xFF38u}, {OB(7)+10, 2, 0xFF38u}, {OB(7)+12, 2, 0xFF38u}, {OB(7)+14, 2, 0x0u}, {OB(8), 4, 0x41000A0Bu}, {OB(8)+8, 2, 0x25u}, {OB(8)+10, 2, 0x25u}, {OB(8)+12, 2, 0x25u}, {OB(8)+14, 2, 0x1u}}},
    {"A merged by 1 (step 4) and B by 1 (step 4): nothing hits in the four samples, indices advance by the merge", 2, 5, 3, 6, 4, 4, 4, 0,
     {{2, 2, -57, 54, 0x0202u, LK(0x11u, 1, OB(0))}, {3, 29, -3, -26, 0x0002u, LK(0x12u, 1, OB(1))}, {5, 10, -46, 38, 0x0202u, LK(0x13u, 1, OB(2))}, {6, 32, 42, -31, 0x0002u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{0, 0, 0}}},
    {"A merged by 3 (step 1), B not: hit at (5,0), the first half's object from record i + 1", 2, 5, 3, 5, 4, 4, 4, 10,
     {{2, -32, 24, 33, 0x0604u, LK(0x11u, 1, OB(0))}, {3, 11, 26, 58, 0x0002u, LK(0x12u, 1, OB(1))}, {5, -10, 46, 65, 0x0004u, LK(0x13u, 1, OB(2))}, {6, -60, -31, -18, 0x0002u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1706D3D4u}, {OB(1)+8, 2, 0xFFF6u}, {OB(1)+10, 2, 0x2Eu}, {OB(1)+12, 2, 0x41u}, {OB(1)+14, 2, 0x1u}, {OB(2), 4, 0x1B0A0B0Cu}, {OB(2)+8, 2, 0xFFD5u}, {OB(2)+10, 2, 0xFFFEu}, {OB(2)+12, 2, 0xFFE7u}, {OB(2)+14, 2, 0x0u}}},
    {"B merged by 3 (step 1), A not: hit at (0,5): the second half's centre uses the weights (t4 = 3, t3 = 5) of the B walk for A and the unwritten point", 2, 5, 2, 6, 4, 4, 4, 10,
     {{2, -33, -57, -45, 0x0003u, LK(0x11u, 1, OB(0))}, {3, 10, -22, -6, 0x0003u, LK(0x12u, 1, OB(1))}, {5, -16, -38, -26, 0x0603u, LK(0x13u, 1, OB(2))}, {6, -34, -42, -30, 0x0003u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(0), 4, 0x15020304u}, {OB(0)+8, 2, 0x12u}, {OB(0)+10, 2, 0x4u}, {OB(0)+12, 2, 0x4u}, {OB(0)+14, 2, 0x0u}, {OB(3), 4, 0x1D0E2144u}, {OB(3)+8, 2, 0xFFF4u}, {OB(3)+10, 2, 0xFFEBu}, {OB(3)+12, 2, 0xFFF0u}, {OB(3)+14, 2, 0x1u}}},
    {"A merged by 2 (step 2), B not: hit at (6,0) with odd negative coordinates in the first half's centre", 2, 5, 3, 5, 4, 4, 4, 10,
     {{2, 48, -47, 53, 0x0404u, LK(0x11u, 1, OB(0))}, {3, 26, -16, 57, 0x0004u, LK(0x12u, 1, OB(1))}, {5, 22, -22, 28, 0x0004u, LK(0x13u, 1, OB(2))}, {6, -29, -52, 6, 0x0004u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1706D3D4u}, {OB(1)+8, 2, 0x16u}, {OB(1)+10, 2, 0xFFEAu}, {OB(1)+12, 2, 0x1Cu}, {OB(1)+14, 2, 0x1u}, {OB(2), 4, 0x1B0A0B0Cu}, {OB(2)+8, 2, 0x16u}, {OB(2)+10, 2, 0xFFE1u}, {OB(2)+12, 2, 0xFFFCu}, {OB(2)+14, 2, 0x0u}}},
    {"A merged by 1 and B merged by 3: hit at (4,5), both halves write the differences", 2, 5, 3, 6, 4, 4, 4, 10,
     {{2, 15, 27, -2, 0x0202u, LK(0x11u, 1, OB(0))}, {3, 44, -31, -19, 0x0003u, LK(0x12u, 1, OB(1))}, {5, 29, 42, 8, 0x0602u, LK(0x13u, 1, OB(2))}, {6, 44, -16, 0, 0x0003u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1506E4E5u}, {OB(1)+8, 2, 0xFFF1u}, {OB(1)+10, 2, 0x3Au}, {OB(1)+12, 2, 0x8u}, {OB(1)+14, 2, 0x0u}, {OB(3), 4, 0x1F0ECACBu}, {OB(3)+8, 2, 0xFFE3u}, {OB(3)+10, 2, 0x3Au}, {OB(3)+12, 2, 0x11u}, {OB(3)+14, 2, 0x0u}}},
    {"A merged by 3 and B merged by 3: hit at (5,4)", 2, 5, 3, 6, 4, 4, 4, 10,
     {{2, -19, -53, -31, 0x0603u, LK(0x11u, 1, OB(0))}, {3, 39, 41, 10, 0x0002u, LK(0x12u, 1, OB(1))}, {5, 5, -59, -18, 0x0603u, LK(0x13u, 1, OB(2))}, {6, 57, 45, 13, 0x0002u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1506E4E5u}, {OB(1)+8, 2, 0xFFCCu}, {OB(1)+10, 2, 0xFF98u}, {OB(1)+12, 2, 0xFFE1u}, {OB(1)+14, 2, 0x0u}, {OB(3), 4, 0x1F0ECACBu}, {OB(3)+8, 2, 0xFFC6u}, {OB(3)+10, 2, 0xFFA2u}, {OB(3)+12, 2, 0xFFD7u}, {OB(3)+14, 2, 0x0u}}},
    {"A merged by 2 and B merged by 2: hit at (2,6)", 2, 5, 3, 6, 4, 4, 4, 10,
     {{2, 5, 56, -54, 0x0402u, LK(0x11u, 1, OB(0))}, {3, -2, -42, 26, 0x0003u, LK(0x12u, 1, OB(1))}, {5, -10, 47, -51, 0x0402u, LK(0x13u, 1, OB(2))}, {6, -12, 28, -42, 0x0003u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1506E4E5u}, {OB(1)+8, 2, 0x2u}, {OB(1)+10, 2, 0x13u}, {OB(1)+12, 2, 0xFFF7u}, {OB(1)+14, 2, 0x0u}, {OB(3), 4, 0x1F0ECACBu}, {OB(3)+8, 2, 0x7u}, {OB(3)+10, 2, 0x62u}, {OB(3)+12, 2, 0xFFB0u}, {OB(3)+14, 2, 0x0u}}},
    {"A merged by 2 and B merged by 1: hit at (6,4)", 2, 5, 3, 6, 4, 4, 4, 10,
     {{2, -53, -60, -59, 0x0403u, LK(0x11u, 1, OB(0))}, {3, -36, -31, 9, 0x0003u, LK(0x12u, 1, OB(1))}, {5, -50, -82, -42, 0x0203u, LK(0x13u, 1, OB(2))}, {6, -47, 41, 53, 0x0003u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1506E4E5u}, {OB(1)+8, 2, 0xFFFDu}, {OB(1)+10, 2, 0xFF85u}, {OB(1)+12, 2, 0xFFA1u}, {OB(1)+14, 2, 0x0u}, {OB(3), 4, 0x1F0ECACBu}, {OB(3)+8, 2, 0xFFEFu}, {OB(3)+10, 2, 0xFFE3u}, {OB(3)+12, 2, 0xFFBCu}, {OB(3)+14, 2, 0x0u}}},
    {"A merged by 1 and B merged by 2: hit at (8,2)", 2, 5, 3, 6, 4, 4, 4, 10,
     {{2, 51, -1, -18, 0x0204u, LK(0x11u, 1, OB(0))}, {3, 24, -7, -19, 0x0003u, LK(0x12u, 1, OB(1))}, {5, 25, -31, -35, 0x0404u, LK(0x13u, 1, OB(2))}, {6, -58, 22, 21, 0x0003u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1506E4E5u}, {OB(1)+8, 2, 0x53u}, {OB(1)+10, 2, 0xFFCBu}, {OB(1)+12, 2, 0xFFC8u}, {OB(1)+14, 2, 0x0u}, {OB(3), 4, 0x1F0ECACBu}, {OB(3)+8, 2, 0x1Bu}, {OB(3)+10, 2, 0x6u}, {OB(3)+12, 2, 0x1u}, {OB(3)+14, 2, 0x0u}}},
    {"A merged by 3 and B merged by 2: a late hit at (8,8)", 2, 5, 3, 6, 4, 4, 4, 10,
     {{2, 19, 18, -15, 0x0604u, LK(0x11u, 1, OB(0))}, {3, 0, 13, 18, 0x0002u, LK(0x12u, 1, OB(1))}, {5, -11, -8, -42, 0x0404u, LK(0x13u, 1, OB(2))}, {6, -13, 5, 16, 0x0002u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1506E4E5u}, {OB(1)+8, 2, 0x2u}, {OB(1)+10, 2, 0xFFF3u}, {OB(1)+12, 2, 0xFFC6u}, {OB(1)+14, 2, 0x0u}, {OB(3), 4, 0x1F0ECACBu}, {OB(3)+8, 2, 0x13u}, {OB(3)+10, 2, 0x5u}, {OB(3)+12, 2, 0xFFDFu}, {OB(3)+14, 2, 0x0u}}},
    {"32-bit wrap: A merged by 1 with a far second point (30000, 30000, 30000): at t1 = 8 the sum of squares is above 2^31 and the signed compare calls it a hit", 2, 5, 3, 5, 3, 3, 3, 6,
     {{2, 0, 0, 0, 0x0201u, LK(0x11u, 0, OB(0))}, {3, 30000, 30000, 30000, 0x0001u, LK(0x12u, 1, OB(1))}, {5, 8, 8, 8, 0x0001u, LK(0x13u, 0, OB(2))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}},
     {{OB(1), 4, 0x1706D3D4u}, {OB(1)+8, 2, 0x8u}, {OB(1)+10, 2, 0x8u}, {OB(1)+12, 2, 0x8u}, {OB(1)+14, 2, 0x1u}, {OB(2), 4, 0x1B0A0B0Cu}}},
    {"alias: both links give the same object (flags clear): the second half loads the word the first half stored", 2, 5, 2, 5, 2, 2, 1, 2,
     {{2, 0, 0, 0, 0x000Au, LK(0x11u, 0, OB(0))}, {5, 30, 0, 0, 0x000Au, LK(0x22u, 0, OB(0))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}},
     {{OB(0), 4, 0xAB020304u}, {OB(0), 4, 0xBB021538u}}},
    {"alias: both links give the same object (flags set): the second half's halfwords replace the first half's", 2, 5, 2, 5, 2, 2, 1, 10,
     {{2, 1, 2, 3, 0x000Au, LK(0x11u, 1, OB(0))}, {5, 4, 5, 6, 0x000Au, LK(0x22u, 1, OB(0))}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}},
     {{OB(0), 4, 0xAB020304u}, {OB(0)+8, 2, 0x4u}, {OB(0)+10, 2, 0x5u}, {OB(0)+12, 2, 0x6u}, {OB(0)+14, 2, 0x1u}, {OB(0), 4, 0xBB021538u}, {OB(0)+8, 2, 0x1u}, {OB(0)+10, 2, 0x2u}, {OB(0)+12, 2, 0x3u}, {OB(0)+14, 2, 0x1u}}},
    {"alias: the first object is the link word of record j: the first half's add moves the second object (loaded afterwards)", 2, 5, 2, 5, 2, 2, 2, 2,
     {{2, 0, 0, 0, 0x000Au, LK(0x11u, 0, REC(5)+8)}, {5, 30, 0, 0, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11001234u}, {5, 0xAB400020u}},
     {{OB(1), 0x00000000u}, {OB(2), 0x090A0B0Cu}},
     {{REC(5)+8, 4, 0xAB150048u}, {OB(2), 4, 0x190A1D40u}}},
    {"alias: the first object is G[i]: the second half uses the changed word", 2, 5, 2, 5, 2, 2, 1, 2,
     {{2, 0, 0, 0, 0x000Au, LK(0x11u, 0, GW(2))}, {5, 30, 0, 0, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11001234u}, {5, 0xAB400020u}},
     {{OB(1), 0x05060708u}},
     {{GW(2), 4, 0xBB001254u}, {OB(1), 4, 0xBF06195Cu}}},
    {"alias: the first object is G[j]: the first half's add carries into the third byte the second half tests", 2, 5, 2, 5, 2, 2, 1, 2,
     {{2, 0, 0, 0, 0x000Au, LK(0x11u, 0, GW(5))}, {5, 30, 0, 0, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11001234u}, {5, 0xAB7FFFF0u}},
     {{OB(1), 0x05060708u}},
     {{GW(5), 4, 0xAB80FFE0u}, {OB(1), 4, 0x15060708u}}},
    {"alias: the halfwords of the first object (flag set) fall on the flags of record i: the second half's class is the new one", 2, 5, 2, 5, 3, 2, 1, 6,
     {{1, 0, 0, 0, 0x000Au, LK(0x12u, 0, 0x345678u)}, {2, 0, 24576, 0, 0x000Au, LK(0x11u, 1, REC(1)+8)}, {5, 30, 24576, 0, 0x000Au, LK(0x22u, 0, OB(1))}},
     {{2, 0x11001234u}, {5, 0xAB100020u}},
     {{OB(1), 0x05060708u}},
     {{REC(1)+8, 4, 0xBB345698u}, {REC(2)+4, 2, 0x1Eu}, {REC(2)+6, 2, 0x6000u}, {REC(2)+8, 2, 0x0u}, {REC(2)+10, 2, 0x1u}, {OB(1), 4, 0x15060708u}}},
    {"alias: the second object lies on the first one's halfwords: the second half loads what the first half just stored", 2, 5, 2, 5, 2, 2, 1, 6,
     {{2, 1, 2, 3, 0x000Au, LK(0x11u, 1, OB(0))}, {5, 4, 5, 6, 0x000Au, LK(0x22u, 0, OB(0)+8)}},
     {{2, 0x11801234u}, {5, 0xAB40CDEFu}},
     {{OB(0), 0x01020304u}},
     {{OB(0), 4, 0xAB020304u}, {OB(0)+8, 2, 0x4u}, {OB(0)+10, 2, 0x5u}, {OB(0)+12, 2, 0x6u}, {OB(0)+14, 2, 0x1u}, {OB(0)+8, 4, 0x11051238u}}},
    {"A merged by 3 (step 1): the only hit is the odd sample t1 = 1 (a step of 2 would miss it)", 2, 5, 3, 5, 4, 4, 4, 10,
     {{2, -59, 42, -60, 0x0602u, LK(0x11u, 1, OB(0))}, {3, 48, 14, -24, 0x0002u, LK(0x12u, 1, OB(1))}, {5, -45, 46, -52, 0x0002u, LK(0x13u, 1, OB(2))}, {6, 57, -35, -9, 0x0004u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1706D3D4u}, {OB(1)+8, 2, 0xFFD3u}, {OB(1)+10, 2, 0x2Eu}, {OB(1)+12, 2, 0xFFCCu}, {OB(1)+14, 2, 0x1u}, {OB(2), 4, 0x1B0A0B0Cu}, {OB(2)+8, 2, 0xFF95u}, {OB(2)+10, 2, 0x1Cu}, {OB(2)+12, 2, 0xFFDCu}, {OB(2)+14, 2, 0x0u}}},
    {"A merged by 1 (step 4): no sample 0, 4, 8 hits although t1 = 2 or 6 would (a step of 2 would hit)", 2, 5, 3, 5, 4, 4, 4, 0,
     {{2, 18, 9, 29, 0x0204u, LK(0x11u, 1, OB(0))}, {3, -35, 24, 19, 0x0004u, LK(0x12u, 1, OB(1))}, {5, 1, -12, 19, 0x0003u, LK(0x13u, 1, OB(2))}, {6, 26, 30, -51, 0x0003u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{0, 0, 0}}},
    {"A merged by 2 (step 2): no sample 0, 2, 4, 6, 8 hits although an odd t1 would", 2, 5, 3, 5, 4, 4, 4, 0,
     {{2, -60, 1, 60, 0x0402u, LK(0x11u, 1, OB(0))}, {3, -56, 35, -2, 0x0004u, LK(0x12u, 1, OB(1))}, {5, -44, 12, 58, 0x0002u, LK(0x13u, 1, OB(2))}, {6, 47, 36, 24, 0x0004u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{0, 0, 0}}},
    {"A merged by 1 (step 4): the only hit is t1 = 4", 2, 5, 3, 5, 4, 4, 4, 10,
     {{2, -4, -57, -50, 0x0203u, LK(0x11u, 1, OB(0))}, {3, -46, 2, 11, 0x0002u, LK(0x12u, 1, OB(1))}, {5, -26, -37, -36, 0x0004u, LK(0x13u, 1, OB(2))}, {6, 50, -28, 17, 0x0002u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1706D3D4u}, {OB(1)+8, 2, 0xFFE6u}, {OB(1)+10, 2, 0xFFDBu}, {OB(1)+12, 2, 0xFFDCu}, {OB(1)+14, 2, 0x1u}, {OB(2), 4, 0x1B0A0B0Cu}, {OB(2)+8, 2, 0x2Au}, {OB(2)+10, 2, 0xFFC5u}, {OB(2)+12, 2, 0xFFC3u}, {OB(2)+14, 2, 0x0u}}},
    {"B merged by 3 (step 1): the only hits are odd t3 samples", 2, 5, 2, 6, 4, 4, 4, 10,
     {{2, -47, 13, -29, 0x0003u, LK(0x11u, 1, OB(0))}, {3, -8, -25, -37, 0x0003u, LK(0x12u, 1, OB(1))}, {5, -71, 35, -40, 0x0604u, LK(0x13u, 1, OB(2))}, {6, 57, 51, 38, 0x0002u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(0), 4, 0x15020304u}, {OB(0)+8, 2, 0xFF80u}, {OB(0)+10, 2, 0xFFF0u}, {OB(0)+12, 2, 0xFFB2u}, {OB(0)+14, 2, 0x0u}, {OB(3), 4, 0x1D0E2144u}, {OB(3)+8, 2, 0xFFD7u}, {OB(3)+10, 2, 0xBu}, {OB(3)+12, 2, 0xFFE7u}, {OB(3)+14, 2, 0x1u}}},
    {"B merged by 1 (step 4): no sample hits although t3 = 2 or 6 would", 2, 5, 2, 6, 4, 4, 4, 0,
     {{2, -4, 58, -13, 0x0003u, LK(0x11u, 1, OB(0))}, {3, -29, 44, 17, 0x0004u, LK(0x12u, 1, OB(1))}, {5, -26, 79, -32, 0x0203u, LK(0x13u, 1, OB(2))}, {6, 21, -30, 8, 0x0002u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{0, 0, 0}}},
    {"B merged by 2 (step 2): no sample hits although an odd t3 would", 2, 5, 2, 6, 4, 4, 4, 0,
     {{2, -7, 46, -44, 0x0003u, LK(0x11u, 1, OB(0))}, {3, 54, -2, 24, 0x0004u, LK(0x12u, 1, OB(1))}, {5, -28, 69, -46, 0x0404u, LK(0x13u, 1, OB(2))}, {6, 14, 44, 55, 0x0003u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{0, 0, 0}}},
    {"A merged by 1 (step 4), the second point of A has size 0x1A0 (nine bits; its own bits 10..9 are set and ignored): no sample hits with the low eight bits only, t1 = 4 hits with the full size; A1 is 1200 away", 2, 5, 3, 5, 3, 4, 4, 10,
     {{2, 0, 0, 0, 0x0202u, LK(0x11u, 1, OB(0))}, {3, 1200, 0, 0, 0x07A0u, LK(0x12u, 1, OB(1))}, {5, 16, 16, 0, 0x0002u, LK(0x13u, 1, OB(2))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(1), 4, 0x1706D3D4u}, {OB(1)+8, 2, 0x10u}, {OB(1)+10, 2, 0x10u}, {OB(1)+12, 2, 0x0u}, {OB(1)+14, 2, 0x1u}, {OB(2), 4, 0x1B0A0B0Cu}, {OB(2)+8, 2, 0xFB50u}, {OB(2)+10, 2, 0x0u}, {OB(2)+12, 2, 0x0u}, {OB(2)+14, 2, 0x0u}}},
    {"B merged by 1 (step 4), the second point of B has size 0x1A0 (nine bits; its own bits 10..9 are set and ignored): the mirror of the row above, first hit at t3 = 4", 2, 5, 2, 6, 3, 4, 4, 10,
     {{2, 16, 16, 0, 0x0002u, LK(0x11u, 1, OB(0))}, {5, 0, 0, 0, 0x0202u, LK(0x13u, 1, OB(2))}, {6, 1200, 0, 0, 0x07A0u, LK(0x14u, 1, OB(3))}},
     {{2, 0x11801234u}, {3, 0x1240BBBBu}, {5, 0x13C0CCCCu}, {6, 0x1420DDDDu}},
     {{OB(0), 0x01020304u}, {OB(1), 0x05060708u}, {OB(2), 0x090A0B0Cu}, {OB(3), 0x0D0E0F10u}},
     {{OB(0), 4, 0x15020304u}, {OB(0)+8, 2, 0xFB50u}, {OB(0)+10, 2, 0x0u}, {OB(0)+12, 2, 0x0u}, {OB(0)+14, 2, 0x0u}, {OB(3), 4, 0x1D0E2144u}, {OB(3)+8, 2, 0x8u}, {OB(3)+10, 2, 0x8u}, {OB(3)+12, 2, 0x0u}, {OB(3)+14, 2, 0x1u}}},

};

static void row_case(const Row *w, Case *c) {
    u32 k;

    for (k = 0; k < TG_LEN; k++)
        c->tg[k] = sentinel(0x700 + k);
    for (k = 0; k < AR_LEN; k++)
        c->ar[k] = sentinel(0x1700 + k);
    for (k = 0; k < w->nrec; k++)
        put_rec(c, w->rec[k].k, w->rec[k].x, w->rec[k].y, w->rec[k].z, w->rec[k].fl, w->rec[k].lk);
    for (k = 0; k < w->ng; k++)
        cput(c, GW(w->g[k].k), 4, w->g[k].g);
    for (k = 0; k < w->now; k++)
        cput(c, w->ow[k].off, 4, w->ow[k].val);
    c->ni = w->ni;
    c->nj = w->nj;
}

static void img_put(Img *im, u32 phys, u32 size, u32 v) {
    u8 *p = NULL;

    if (phys >= TAB_OFF && phys + size <= TAB_OFF + TG_LEN)
        p = im->tg + (phys - TAB_OFF);
    else if (phys >= AR_OFF && phys + size <= AR_OFF + AR_LEN)
        p = im->ar + (phys - AR_OFF);
    if (p == NULL) {
        fx_fail++;
        fprintf(stderr, "Nearobj_pair_collide: literal change at 0x%X is outside the windows\n", phys);
        return;
    }
    if (size == 4)
        wr32(p, v);
    else
        wr16(p, v);
}
static void lit_expect(const Row *w, const Img *init, Img *want) {
    u32 k;

    *want = *init;
    for (k = 0; k < w->nmod; k++)
        img_put(want, w->mod[k].off, w->mod[k].size, w->mod[k].val);
    want->i = w->ei;
    want->j = w->ej;
}

/* ---- running ---- */
/* 1 when ps1ram and the scratchpad outside the windows are as they were before the run; else reports the first byte and marks the state dirty */
static int outside_ok(const char *which) {
    u32 off = 0;
    int where = outside_diff(&off);

    if (where == 0)
        return 1;
    fprintf(stderr, "Nearobj_pair_collide (%s): %s changed %s byte 0x%X outside the expected windows\n", g_what, which, where == 1 ? "ps1ram" : "scratchpad", off);
    g_dirty = 1;
    return 0;
}

/* The initial state of a run: outside the windows `base_*` (checked after every run; a run that left a byte changed gets the whole state restored here), inside
 * them setup() writes every byte, so the complete state is the same one for the model and the C. */
static void start_state(const Case *c) {
    if (g_dirty) {
        restore_base();
        g_dirty = 0;
    }
    setup(c);
}

static void tally(const Case *c) {
    u32 k;

    (void)c;
    cnt.n++;
    cnt.kwrite += (u32)g_path.kwrite;
    if (g_path.sep) {
        cnt.sep[g_path.sep]++;
        if (g_path.ma != 0 || g_path.mb != 0)
            cnt.sep_merge++;
        return;
    }
    if (!g_path.hit) {
        cnt.miss++;
        return;
    }
    cnt.hit++;
    if (g_path.t1 == 0)
        cnt.hit_t1_0++;
    else
        cnt.hit_t1_pos++;
    if (g_path.t3 != 0)
        cnt.hit_t3_pos++;
    cnt.wrap += (u32)g_path.wrap;
    cnt.garbage_read += (u32)g_path.garbage_read;
    cnt.kread += (u32)g_path.kread;
    cnt.ab[g_path.ma][g_path.mb]++;
    cnt.f1[g_path.flag1]++;
    cnt.f2[g_path.flag2]++;
    cnt.add1[g_path.add1]++;
    cnt.add2[g_path.add2]++;
    if (g_path.obj1 == g_path.obj2)
        cnt.same_obj++;
    for (k = 0; k < 2; k++) {
        u32 o = k ? g_path.obj2 : g_path.obj1;

        if (o >= TAB_OFF && o < TAB_OFF + TG_LEN)
            cnt.on_tab++;
    }
}

/* km and kc are the endpoint state (the A1 slots) the model and the C carry from the call before: a plain case passes zeros, a sequence the same two arrays through
 * its calls; ek, when not NULL, is the literal endpoint both must hold after the call. */
static int run_case(const Case *c, const Row *lit, const char *what, s16 *km, s16 *kc, const s16 *ek) {
    Img init, img_m, img_c, want;
    int ok = 1;
    u32 k, im, jm, ic, jc;

    snprintf(g_what, sizeof(g_what), "%s", what);
    start_state(c);
    snap(&init, c->ni, c->nj, km);
    im = c->ni;
    jm = c->nj;
    model(&im, &jm, km);
    stray_store();
    snap(&img_m, im, jm, km);
    if (!outside_ok("the model"))
        ok = 0;

    start_state(c);
    ic = c->ni;
    jc = c->nj;
    Nearobj_pair_collide(&ic, &jc, kc);
    stray_store();
    snap(&img_c, ic, jc, kc);
    if (!outside_ok("the C"))
        ok = 0;
    if (memcmp(&img_m, &img_c, sizeof(Img)) != 0) {
        for (k = 0; k < sizeof(Img); k++)
            if (((u8 *)&img_m)[k] != ((u8 *)&img_c)[k]) {
                fprintf(stderr, "Nearobj_pair_collide (%s): the image differs from the model at offset 0x%X: C 0x%02X, model 0x%02X\n", what, k, ((u8 *)&img_c)[k], ((u8 *)&img_m)[k]);
                break;
            }
        ok = 0;
    }
    if (lit != NULL) {
        lit_expect(lit, &init, &want);
        if (fi_cmp(what, "the C", (const u8 *)&want, (const u8 *)&img_c, 0, IMG_MEM))
            ok = 0;
        if (fi_cmp(what, "the model", (const u8 *)&want, (const u8 *)&img_m, 0, IMG_MEM))
            ok = 0;
        RK(fi_control((const u8 *)&want, (const u8 *)&img_c, (const u8 *)&img_m, IMG_MEM));
        if (ek != NULL) {
            if (fi_cmp(what, "the C (endpoint)", (const u8 *)ek, (const u8 *)img_c.keep, 0, sizeof(img_c.keep)))
                ok = 0;
            if (fi_cmp(what, "the model (endpoint)", (const u8 *)ek, (const u8 *)img_m.keep, 0, sizeof(img_m.keep)))
                ok = 0;
        }
    }
    if (!ok)
        fx_fail++;
    if (g_wrong == 0 && !g_stray.on) {
        FT_CHECK(ok);
        if (lit == NULL)
            tally(c);
    }
    return ok;
}

#define NROWS (sizeof(rows) / sizeof(rows[0]))
#define NSEEDSEQ 20000
#define OUT_ROW 11 /* the row with both link flags set and a hit: the outside controls run it */

static void run_rows(void) {
    unsigned i;

    for (i = 0; i < NROWS; i++) {
        static Case c;

        s16 km[4] = {0, 0, 0, 0}, kc[4] = {0, 0, 0, 0};

        row_case(&rows[i], &c);
        run_case(&c, &rows[i], rows[i].what, km, kc, NULL);
    }
}

/* ---- the sequences: calls at one stack depth, the endpoint (A1 slots) carried from one to the next ---- */
/* A step is a row of `rows` found by the start of its text (it must be unique), its expected image with up to three `mod` values replaced (idx, the value it had,
 * the new one: the replaced entries are the centre halfwords of the second half, which read the carried endpoint) and the endpoint `ek` the call leaves.
 * Every step starts from the row's own memory (the table and the objects are built afresh); only the endpoint is carried, as it is on the PS1 between two calls with no
 * other call in between. */
typedef struct {
    u32 idx, old, val;
} Patch;
typedef struct {
    const char *row;
    u8 np;
    Patch p[3];
    s16 ek[4];
} SStep;
typedef struct {
    const char *what;
    u8 n;
    SStep st[4];
} Seq;

#define R_AMERGED "A merged (step 4): sample"
#define R_BSTEP2 "B merged (step 2), A not"
#define R_ODD "B merged by 3 (step 1): the only hits are odd t3 samples"
#define R_A1MISS "A merged by 1 (step 4) and B by 1 (step 4): nothing hits"
#define R_SEP "separated on x (sizes 10"
#define R_A3 "A merged by 3 (step 1), B not: hit at (5,0)"
#define R_A2 "A merged by 2 (step 2), B not: hit at (6,0)"
static const Seq seqs[] = {
    {"A merged (60, 60, 60) then B merged (step 2), A not: the second half's centre is (50 * 6 + 60 * 2) / 8 = 52 each, not the 37 of a zero endpoint", 2,
     {{R_AMERGED, 0, {{0, 0, 0}}, {60, 60, 60, 40}},
      {R_BSTEP2, 3, {{6, 0x25u, 0x34u}, {7, 0x25u, 0x34u}, {8, 0x25u, 0x34u}}, {60, 60, 60, 40}}}},
    {"A merged by 1 with no hit (29, -3, -26), a call separated on x that changes nothing, then B merged (step 2), A not: (300 + 58) / 8, (300 - 6) / 8, (300 - 52) / 8", 3,
     {{R_A1MISS, 0, {{0, 0, 0}}, {29, -3, -26, 8}},
      {R_SEP, 0, {{0, 0, 0}}, {29, -3, -26, 8}},
      {R_BSTEP2, 3, {{6, 0x25u, 0x2Cu}, {7, 0x25u, 0x24u}, {8, 0x25u, 0x1Fu}}, {29, -3, -26, 8}}}},
    {"A merged (60, 60, 60), then A merged by 3 (11, 26, 58) takes its place, then B merged (step 2), A not: (300 + 22) / 8, (300 + 52) / 8, (300 + 116) / 8", 3,
     {{R_AMERGED, 0, {{0, 0, 0}}, {60, 60, 60, 40}},
      {R_A3, 0, {{0, 0, 0}}, {11, 26, 58, 8}},
      {R_BSTEP2, 3, {{6, 0x25u, 0x28u}, {7, 0x25u, 0x2Cu}, {8, 0x25u, 0x34u}}, {11, 26, 58, 8}}}},
    {"A merged by 2 (26, -16, 57), then B merged by 3 with the hit at the odd t3 = 1: (-47 * 7 + 26) / 8 = -37 (truncated toward zero), (91 - 16) / 8 = 9, (-203 + 57) / 8 = -18", 2,
     {{R_A2, 0, {{0, 0, 0}}, {26, -16, 57, 16}},
      {R_ODD, 3, {{6, 0xFFD7u, 0xFFDBu}, {7, 0xBu, 0x9u}, {8, 0xFFE7u, 0xFFEEu}}, {26, -16, 57, 16}}}},
    {"A merged (60, 60, 60), then two reads one after the other (a read does not clear the endpoint): (-329 + 60) / 8 = -33, (91 + 60) / 8 = 18, (-203 + 60) / 8 = -17; then 52 each", 3,
     {{R_AMERGED, 0, {{0, 0, 0}}, {60, 60, 60, 40}},
      {R_ODD, 3, {{6, 0xFFD7u, 0xFFDFu}, {7, 0xBu, 0x12u}, {8, 0xFFE7u, 0xFFEFu}}, {60, 60, 60, 40}},
      {R_BSTEP2, 3, {{6, 0x25u, 0x34u}, {7, 0x25u, 0x34u}, {8, 0x25u, 0x34u}}, {60, 60, 60, 40}}}},
};
#define NSEQS (sizeof(seqs) / sizeof(seqs[0]))

/* the row whose text starts with `prefix` (exactly one) with the step's replacements applied */
static int step_row(const SStep *st, Row *out) {
    unsigned i, found = 0, k;
    size_t len = strlen(st->row);

    for (i = 0; i < NROWS; i++)
        if (strncmp(rows[i].what, st->row, len) == 0) {
            *out = rows[i];
            found++;
        }
    if (found != 1) {
        fx_fail++;
        fprintf(stderr, "Nearobj_pair_collide: the sequence step \"%s\" names %u rows\n", st->row, found);
        return 0;
    }
    for (k = 0; k < st->np; k++) {
        if (st->p[k].idx >= out->nmod || out->mod[st->p[k].idx].size != 2 || out->mod[st->p[k].idx].val != st->p[k].old) {
            fx_fail++;
            fprintf(stderr, "Nearobj_pair_collide: the sequence step \"%s\": change %u does not replace the expected value\n", st->row, k);
            return 0;
        }
        out->mod[st->p[k].idx].val = st->p[k].val;
    }
    return 1;
}

static void run_seqs(void) {
    unsigned i, k;

    for (i = 0; i < NSEQS; i++) {
        static Case c;
        s16 km[4] = {0, 0, 0, 0}, kc[4] = {0, 0, 0, 0};

        for (k = 0; k < seqs[i].n; k++) {
            Row r;
            char what[160];

            if (!step_row(&seqs[i].st[k], &r))
                return;
            snprintf(what, sizeof(what), "sequence %u step %u (%.40s)", i, k, seqs[i].st[k].row);
            row_case(&r, &c);
            run_case(&c, &r, what, km, kc, seqs[i].st[k].ek);
        }
    }
}

/* stderr to /dev/null (or kept with FT_VERBOSE) while a control runs a case that is meant to fail */
static int q_saved = -1, q_nul = -1;
static void quiet_on(void) {
    fflush(stderr);
    q_saved = dup(2);
    q_nul = open(getenv("FT_VERBOSE") != NULL ? "/dev/stderr" : "/dev/null", O_WRONLY);
    if (q_saved >= 0 && q_nul >= 0)
        dup2(q_nul, 2);
}
static void quiet_pause(void) {
    if (q_saved >= 0 && q_nul >= 0) {
        fflush(stderr);
        dup2(q_saved, 2);
    }
}
static void quiet_resume(void) {
    if (q_saved >= 0 && q_nul >= 0)
        dup2(q_nul, 2);
}
static void quiet_off(void) {
    quiet_pause();
    if (q_saved >= 0)
        close(q_saved);
    if (q_nul >= 0)
        close(q_nul);
    q_saved = q_nul = -1;
}

/* One step of the model alone against the literal image (the memory, and the endpoint when `ek` is given): 1 when it differs. */
static unsigned model_step_bad(const Row *r, s16 *km, const s16 *ek) {
    static Case c;
    Img init, got, want;
    u32 im, jm;

    row_case(r, &c);
    start_state(&c);
    snap(&init, c.ni, c.nj, km);
    im = c.ni;
    jm = c.nj;
    model(&im, &jm, km);
    snap(&got, im, jm, km);
    lit_expect(r, &init, &want);
    return memcmp(&got, &want, IMG_MEM) != 0 || (ek != NULL && memcmp(got.keep, ek, sizeof(got.keep)) != 0);
}

/* The flawed models: each, run over the literal rows and sequences, must differ from the literal image on at least one step (the C is not involved: the model alone). */
static void model_controls(void) {
    int w;
    unsigned n, k;

    for (w = 1; w <= NWRONG; w++) {
        unsigned bad = 0;

        g_wrong = w;
        for (n = 0; n < NROWS; n++) {
            s16 km[4] = {0, 0, 0, 0};

            bad += model_step_bad(&rows[n], km, NULL);
        }
        for (n = 0; n < NSEQS; n++) {
            s16 km[4] = {0, 0, 0, 0};

            for (k = 0; k < seqs[n].n; k++) {
                Row r;

                if (step_row(&seqs[n].st[k], &r))
                    bad += model_step_bad(&r, km, seqs[n].st[k].ek);
            }
        }
        g_wrong = 0;
        if (bad == 0)
            fprintf(stderr, "Nearobj_pair_collide: the wrong model %d is not rejected by any row or sequence step\n", w);
        FT_CHECK(bad > 0);
        if (getenv("FT_VERBOSE") != NULL)
            fprintf(stderr, "Nearobj_pair_collide: wrong model %d rejected by %u steps\n", w, bad);
        /* the model leaves ps1ram changed only inside the windows */
        {
            u32 off = 0;

            FT_CHECK(outside_diff(&off) == 0);
        }
    }
}

/* The outside-the-windows collateral-store control: a stray byte in ps1ram or the scratchpad, the same one after the model and after the C (so they still equal each
 * other), must be rejected at each place listed, and the state must be restored by the next run (a following unfaulted row passes). */
static void outside_controls(void) {
    static const struct {
        int sp;
        u32 off;
    } at[] = {
        {0, 0x180000u},        {0, 0u},                    {0, PS1_RAM_SIZE - 1}, {0, TAB_OFF - 1}, {0, TAB_OFF + TG_LEN}, {0, AR_OFF - 1},
        {0, AR_OFF + AR_LEN},  {0, 0x1FF000u},             {1, 0u},               {1, 0x200u},      {1, PS1_SCRATCH_SIZE - 1},
    };
    static Case c;
    unsigned i;

    row_case(&rows[OUT_ROW], &c);
    quiet_on();
    for (i = 0; i < sizeof(at) / sizeof(at[0]); i++) {
        unsigned before = fx_fail;

        g_stray.on = 1;
        g_stray.sp = at[i].sp;
        g_stray.off = at[i].off;
        {
            s16 km[4] = {0, 0, 0, 0}, kc[4] = {0, 0, 0, 0};

            run_case(&c, &rows[OUT_ROW], "outside stray store", km, kc, NULL);
        }
        g_stray.on = 0;
        quiet_pause();
        if (fx_fail == before)
            fprintf(stderr, "Nearobj_pair_collide: a stray store at %s 0x%X is not rejected\n", at[i].sp ? "scratchpad" : "ps1ram", at[i].off);
        FT_CHECK(fx_fail > before);
        fx_fail = before;
        quiet_resume();
    }
    quiet_off();
    {
        s16 km[4] = {0, 0, 0, 0}, kc[4] = {0, 0, 0, 0};

        run_case(&c, &rows[OUT_ROW], "after the outside controls", km, kc, NULL);
    }
    FT_CHECK(fx_fail == 0 && !g_dirty);
}

/* ---- the seeded cases ---- */
static u32 pick_obj(u32 *kind) { /* an object address: an arena slot, or (about one in eight) a place in the tables */
    u32 r = rng() % 16;

    *kind = r;
    if (r == 0)
        return REC(rng() % 62u);
    if (r == 1)
        return GW(rng() % 60u);
    if (r == 2)
        return REC(rng() % 62u) + 8;
    if (r == 3)
        return OB(rng() % 62u) + 8;
    return OB(rng() % 64u);
}

static s32 rcoord(u32 span) { return (s32)(rng() % (2 * span + 1)) - (s32)span; }

static void gen_case(Case *c) {
    static const u32 spans[] = {40, 100, 300, 3000, 32767};
    u32 k, ni, nj, sa, sb, ma, mb, span, kind, extreme;
    s32 ax, ay, az, bx, by, bz, reach;

    for (k = 0; k < TG_LEN; k++)
        c->tg[k] = (u8)rng();
    for (k = 0; k < AR_LEN; k++)
        c->ar[k] = (u8)rng();
    ni = rng() % 60u;
    switch (rng() % 8) {
    case 0: nj = ni; break;
    case 1: nj = ni + 1; break;
    case 2: nj = ni > 0 ? ni - 1 : 3; break;
    default: nj = rng() % 60u; break;
    }
    extreme = rng() % 10 == 0;
    sa = (rng() % 12 == 0) ? (rng() & 0x1FF) : 1 + rng() % 24;
    sb = (rng() % 12 == 0) ? (rng() & 0x1FF) : 1 + rng() % 24;
    ma = rng() % 4;
    mb = rng() % 4;
    span = spans[rng() % 5];
    ax = rcoord(span);
    ay = rcoord(span);
    az = rcoord(span);
    reach = (s32)(4 * (sa + sb));
    /* B near A: within a bit more than the reach, so that the box test passes most of the time, sometimes far */
    if (extreme || rng() % 5 == 0) {
        bx = rcoord(32767);
        by = rcoord(32767);
        bz = rcoord(32767);
    } else {
        bx = ax + rcoord((u32)(reach + reach / 4));
        by = ay + rcoord((u32)(reach + reach / 4));
        bz = az + rcoord((u32)(reach + reach / 4));
    }
    {
        u32 id, fl;

        id = rng() & 0xFF;
        fl = (rng() % 8u << 13) | (ma << 9) | sa;
        put_rec(c, ni, ax, ay, az, fl, (id << 24) | ((rng() & 1) ? FLAG : 0u) | pick_obj(&kind));
        id = rng() & 0xFF;
        put_rec(c, ni + 1, rcoord(span), rcoord(span), rcoord(span), (rng() % 8u << 13) | ((rng() % 6 == 0) ? (rng() & 0x7FFu) : (rng() % 40)), (id << 24) | ((rng() & 1) ? FLAG : 0u) | pick_obj(&kind));
        /* B after A: when B's records overlap A's (nj == ni, ni + 1) the later writes win, which is a valid input too */
        id = rng() & 0xFF;
        fl = (rng() % 8u << 13) | (mb << 9) | sb;
        put_rec(c, nj, bx, by, bz, fl, (id << 24) | ((rng() & 1) ? FLAG : 0u) | pick_obj(&kind));
        id = rng() & 0xFF;
        put_rec(c, nj + 1, bx + rcoord((u32)reach + 8u), by + rcoord((u32)reach + 8u), bz + rcoord((u32)reach + 8u), (rng() % 8u << 13) | ((rng() % 6 == 0) ? (rng() & 0x7FFu) : (rng() % 40)), (id << 24) | ((rng() & 1) ? FLAG : 0u) | pick_obj(&kind));
    }
    if (rng() % 12 == 0) { /* far second points: the sums of squares wrap in 32 bits */
        cput(c, REC(ni + 1), 2, (u32)rcoord(32767));
        cput(c, REC(ni + 1) + 2, 2, (u32)rcoord(32767));
        cput(c, REC(ni + 1) + 4, 2, (u32)rcoord(32767));
        cput(c, REC(nj + 1), 2, (u32)rcoord(32767));
        cput(c, REC(nj + 1) + 2, 2, (u32)rcoord(32767));
        cput(c, REC(nj + 1) + 4, 2, (u32)rcoord(32767));
    }
    {
        /* keep the second half's link valid: when the first object's stores (the word, and the halfwords when its flag is set) would land on the link word of the
         * record the second half reads, the generated address could be anything (an invalid input on the PS1 too), so the first object goes to the arena instead */
        u32 pif = ni + ((rd16(c->tg + 12 * ni + 6) & 0x600) != 0), pjf = nj + ((rd16(c->tg + 12 * nj + 6) & 0x600) != 0);
        u32 l1 = rd32(c->tg + 12 * pif + 8), o1 = l1 & 0x7FFFFF, lo2 = REC(pjf) + 8;

        if ((o1 < lo2 + 4 && lo2 < o1 + 4) || ((l1 & FLAG) != 0 && o1 + 8 < lo2 + 4 && lo2 < o1 + 16))
            wr32(c->tg + 12 * pif + 8, (l1 & ~0x7FFFFFu) | OB(rng() % 64u));
    }
    for (k = 0; k < NREC; k++) {
        u32 g = rng();

        if (rng() % 3 == 0)
            g &= 0xFF00FFFFu | ((rng() & 0xFF) << 16); /* the third byte varies on its own */
        cput(c, GW(k), 4, g);
    }
    c->ni = ni;
    c->nj = nj;
}

void functest_Nearobj_pair_collide(void) {
    static Case c;
    u32 i;
    unsigned fails0;

    memcpy(base_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(base_sp, g_scratch, PS1_SCRATCH_SIZE);
    g_dirty = 0;
    fx_fail = 0;
    run_rows();
    FT_CHECK(fx_fail == 0);
    run_seqs();
    FT_CHECK(fx_fail == 0);
    model_controls();
    outside_controls();
    memset(&cnt, 0, sizeof(cnt));
    fails0 = fx_fail;
    for (i = 0; i < 30000; i++) {
        char what[32];
        s16 km[4] = {0, 0, 0, 0}, kc[4] = {0, 0, 0, 0};

        gen_case(&c);
        snprintf(what, sizeof(what), "seeded %u", i);
        run_case(&c, NULL, what, km, kc, NULL);
    }
    FT_CHECK(fx_fail == fails0);
    /* sequences of 2..4 calls on one stack: the endpoint is carried (zero at the start, or in one sequence of four a random one: the model and the C must agree on any) */
    for (i = 0; i < NSEEDSEQ; i++) {
        char what[40];
        s16 km[4] = {0, 0, 0, 0}, kc[4] = {0, 0, 0, 0};
        u32 len = 2 + rng() % 3, k;

        if (rng() % 4 == 0)
            for (k = 0; k < 4; k++)
                km[k] = kc[k] = (s16)rng();
        for (k = 0; k < len; k++) {
            gen_case(&c);
            snprintf(what, sizeof(what), "seeded sequence %u step %u", i, k);
            run_case(&c, NULL, what, km, kc, NULL);
        }
    }
    FT_CHECK(fx_fail == fails0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "Nearobj_pair_collide: n %u sep x %u y %u z %u (merged %u) miss %u hit %u t1=0 %u t1>0 %u t3>0 %u wrap %u garbage_read %u kread %u kwrite %u f1 %u/%u f2 %u/%u add1 %u/%u add2 %u/%u same_obj %u on_tab %u\n"
                "Nearobj_pair_collide: hits by (ma,mb): %u %u %u %u / %u %u %u %u / %u %u %u %u / %u %u %u %u\n",
                cnt.n, cnt.sep[1], cnt.sep[2], cnt.sep[3], cnt.sep_merge, cnt.miss, cnt.hit, cnt.hit_t1_0, cnt.hit_t1_pos, cnt.hit_t3_pos, cnt.wrap, cnt.garbage_read, cnt.kread, cnt.kwrite, cnt.f1[0], cnt.f1[1],
                cnt.f2[0], cnt.f2[1], cnt.add1[0], cnt.add1[1], cnt.add2[0], cnt.add2[1], cnt.same_obj, cnt.on_tab, cnt.ab[0][0], cnt.ab[0][1], cnt.ab[0][2], cnt.ab[0][3], cnt.ab[1][0],
                cnt.ab[1][1], cnt.ab[1][2], cnt.ab[1][3], cnt.ab[2][0], cnt.ab[2][1], cnt.ab[2][2], cnt.ab[2][3], cnt.ab[3][0], cnt.ab[3][1], cnt.ab[3][2], cnt.ab[3][3]);
    FT_CHECK(cnt.sep[1] > 150 && cnt.sep[2] > 150 && cnt.sep[3] > 150 && cnt.sep_merge > 150 && cnt.miss > 150 && cnt.hit > 150);
    FT_CHECK(cnt.hit_t1_0 > 150 && cnt.hit_t1_pos > 150 && cnt.hit_t3_pos > 150 && cnt.wrap > 150 && cnt.garbage_read > 150);
    FT_CHECK(cnt.kread > 150 && cnt.kwrite > 150);
    FT_CHECK(cnt.f1[0] > 150 && cnt.f1[1] > 150 && cnt.f2[0] > 150 && cnt.f2[1] > 150 && cnt.add1[0] > 150 && cnt.add1[1] > 150 && cnt.add2[0] > 150 && cnt.add2[1] > 150);
    FT_CHECK(cnt.same_obj > 150 && cnt.on_tab > 150);
    {
        u32 a, b;

        for (a = 0; a < 4; a++)
            for (b = 0; b < 4; b++)
                FT_CHECK(cnt.ab[a][b] > 150);
    }
    /* the restoration: the test did change the windows (the check below is not vacuous), and the complete starting state, ps1ram and the scratchpad, is back after it */
    FT_CHECK(memcmp(ps1ram + TAB_OFF, base_ram + TAB_OFF, TG_LEN) != 0 && memcmp(ps1ram + AR_OFF, base_ram + AR_OFF, AR_LEN) != 0);
    restore_base();
    FT_CHECK(memcmp(ps1ram, base_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, base_sp, PS1_SCRATCH_SIZE) == 0);
}
