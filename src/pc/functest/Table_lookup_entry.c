/* Equivalence test of the FAKEMATCH `Table_lookup_entry` (src/main/game_8002E3D0.c): the entry lookup of an actor record in a table. Title rung of
 * `build/pc/fncov/default.json`. Its callees Pool_class_of_id (the class of a type byte) and Memory_copy_words (a word copy) are C and run for real. The
 * expectation comes from the original asm, read instruction by instruction (Table_lookup_entry.s of the matching build's split):
 *
 *   - the table's first word is the entry count, read as a signed word (blez: zero and negative counts search nothing); the entries are 16 bytes
 *     each right after it: class byte, byte 1, byte 2, a pad byte, then three words (p4, p8, pC);
 *   - the class of the record is Pool_class_of_id of the record's byte 1 (below 32: the bit 0x10 alone; else the bits 0xE0, the value 0xA0
 *     becoming 0x80); a class of 0x60 whose record byte 2 is 0x80 or more (unsigned, sltiu) becomes 0x10;
 *   - an entry matches when its class byte equals that class, its byte 1 equals the record's byte 2, and (a nonnull key) its byte 2 equals the
 *     byte the key points at; the first match in table order wins;
 *   - on a match: class 0x20 and 0x40 copy 0x18 words from p4+0x10 to the record's +0xF8 and store the word p8 points at to +0x9C, p8+4 to +0xA0,
 *     p4 to +0x88, pC to +0x90; classes 0x10 and 0x60 store p4 to +0x88; classes 0x80 and 0xE0 store p4 to +0x14; any other class (0, 0xC0, and an
 *     0xA0 that is mapped to 0x80 before) stores nothing; the result is 1 in all of them;
 *   - no match: a zero word is stored at the trap address (the PS1 faults there; the PC's address translation stops the program with a message
 *     naming it, which the test catches with the fatal hook) and the result is 0 where it returns.
 *
 * Two independent expectations per call: (1) by construction: a classify table over all 256 type bytes, "find the first entry that matches",
 * then the effect by class; (2) `asm_model()`, the asm's branches in order (the compare chain for the class, the loop with its running pointer).
 * Neither calls the C. Synthetic data in `ps1ram`: a record window of 0x300 bytes, a table with up to 16 entries and random guard words around it,
 * a key byte with random neighbours, source blocks and p8 words; the whole record window, the table, the key area, the sources and the p8 area are
 * compared after each call. Random class, byte-1 and byte-2 values with biased picks (a chosen target entry, near misses on each of the three
 * tests, a matching entry just beyond the count, two matching entries). Edges: counts 0, 1, 16, negative; byte 2 at 0x7F, 0x80, 0xFF with class
 * 0x60; the key null, equal, unequal. Not covered: copies whose source overlaps the record (no caller is known to do that), and counts above 16.
 * Reachability: the callers' asm is not audited (see the report). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <setjmp.h>
#include <stdio.h>
#include <string.h>

s32 Table_lookup_entry(u8 *rec, u32 table, u8 *key);

#define REC_OFF 0x000C0000u
#define REC_LEN 0x300u
#define TB_OFF 0x000C1000u
#define TB_LEN 0x200u
#define KEY_OFF 0x000C2000u
#define KEY_LEN 0x20u
#define SRC_OFF 0x000D0000u /* 8 source blocks, stride 0x100 */
#define NSRC 8u
#define P8_OFF 0x000D8000u /* 8 words, stride 0x10 */
#define NP8 8u
#define MAXE 16u

typedef struct {
    u8 rec[REC_LEN];
    u8 tb[TB_LEN];
    u8 key[KEY_LEN];
    u8 src[NSRC * 0x100u];
    u8 p8[NP8 * 0x10u];
} Img;

static Img before, want_c, want_m, now;

static u32 rng_state = 0x2FA38u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static jmp_buf jb;
static char fatal_msg[320];
static void on_fatal(const char *msg) {
    snprintf(fatal_msg, sizeof(fatal_msg), "%s", msg);
    longjmp(jb, 1);
}

#define ENT(img, i) ((img)->tb + 4u + 0x10u * (i))

/* the class of a type byte, by construction: the table of all 256 values */
static u32 class_of[256];
static void build_classes(void) {
    u32 v;

    for (v = 0; v < 256; v++) {
        if (v < 0x10)
            class_of[v] = 0x00;
        else if (v < 0x20)
            class_of[v] = 0x10;
        else if (v < 0x40)
            class_of[v] = 0x20;
        else if (v < 0x60)
            class_of[v] = 0x40;
        else if (v < 0x80)
            class_of[v] = 0x60;
        else if (v < 0xA0)
            class_of[v] = 0x80;
        else if (v < 0xC0)
            class_of[v] = 0x80; /* the 0xA0 class becomes 0x80 */
        else if (v < 0xE0)
            class_of[v] = 0xC0;
        else
            class_of[v] = 0xE0;
    }
}

static u8 *src_ptr(Img *m, u32 addr) {
    u32 off = addr - PS1_KSEG0_BASE;

    if (off >= SRC_OFF && off < SRC_OFF + NSRC * 0x100u)
        return m->src + (off - SRC_OFF);
    if (off >= P8_OFF && off < P8_OFF + NP8 * 0x10u)
        return m->p8 + (off - P8_OFF);
    FT_CHECK(!"address outside the synthetic sources");
    return m->src;
}

/* the effect of a hit entry on the record image, by class */
static void effect(Img *m, u32 cls, const u8 *e) {
    /* PS1-layout: the entry's words at +4, +8 and +0xC */
    u32 p4 = get32(e + 4), p8 = get32(e + 8), pc = get32(e + 12);

    switch (cls) {
    case 0x20:
    case 0x40:
        memcpy(m->rec + 0xF8, src_ptr(m, p4 + 0x10), 0x60);
        put32(m->rec + 0x9C, get32(src_ptr(m, p8)));
        put32(m->rec + 0xA0, p8 + 4);
        put32(m->rec + 0x88, p4);
        put32(m->rec + 0x90, pc);
        break;
    case 0x10:
    case 0x60:
        put32(m->rec + 0x88, p4);
        break;
    case 0x80:
    case 0xE0:
        put32(m->rec + 0x14, p4);
        break;
    default:
        break;
    }
}

/* (1) by construction: -1 = no match */
static int by_construction(Img *m, s32 n, int has_key, u8 keyval) {
    u32 cls = class_of[m->rec[1]];
    s32 i;

    if (cls == 0x60 && m->rec[2] >= 0x80)
        cls = 0x10;
    for (i = 0; i < n; i++) {
        const u8 *e = ENT(m, (u32)i);

        if (e[0] == cls && e[1] == m->rec[2] && (!has_key || e[2] == keyval)) { /* PS1-layout: the 16-byte table entry */
            effect(m, cls, e);
            return 1;
        }
    }
    return -1;
}

/* (2) the asm's branches in order */
static int asm_model(Img *m, s32 n, int has_key, u8 keyval) {
    u32 a0, v0, v1;
    s32 a2;
    u32 a1;

    a0 = m->rec[1];
    /* Pool_class_of_id's asm: an unsigned compare with 32 splits the types; below it only bit 4 is kept; from it the top three bits are kept, and the value 0xA0 becomes 0x80 */
    if (a0 >= 32) {
        a0 &= 0xE0;
        if (a0 == 0xA0)
            a0 = 0x80;
    } else {
        a0 &= 0x10;
    }
    if (a0 == 0x60 && m->rec[2] >= 0x80)
        a0 = 0x10;
    a1 = 0;
    if (n <= 0)
        goto notfound;
    for (a2 = 0; a2 < n; a2++, a1 += 0x10) {
        const u8 *e = m->tb + 4 + a1;

        if (a0 != e[0]) /* PS1-layout: the 16-byte table entry */
            continue;
        if (m->rec[2] != e[1]) /* PS1-layout: the 16-byte table entry */
            continue;
        if (has_key && keyval != e[2]) /* PS1-layout: the 16-byte table entry */
            continue;
        /* the dispatch: compare chain as in the asm */
        v0 = 0x40;
        if (a0 == v0)
            goto copy;
        if (a0 < 0x41) {
            if (a0 == 0x10)
                goto set88;
            if (a0 == 0x20)
                goto copy;
            return 1;
        }
        if (a0 == 0x80)
            goto set14;
        if (a0 < 0x81) {
            if (a0 == 0x60)
                goto set88;
            return 1;
        }
        if (a0 == 0xE0)
            goto set14;
        return 1;
    copy:
        memcpy(m->rec + 0xF8, src_ptr(m, get32(e + 4) + 0x10), 0x60); /* PS1-layout: the 16-byte table entry */
        v1 = get32(src_ptr(m, get32(e + 8))); /* PS1-layout: the 16-byte table entry */
        put32(m->rec + 0x9C, v1);
        put32(m->rec + 0xA0, get32(e + 8) + 4); /* PS1-layout: the 16-byte table entry */
        put32(m->rec + 0x88, get32(e + 4)); /* PS1-layout: the 16-byte table entry */
        put32(m->rec + 0x90, get32(e + 12)); /* PS1-layout: the 16-byte table entry */
        return 1;
    set88:
        put32(m->rec + 0x88, get32(e + 4)); /* PS1-layout: the 16-byte table entry */
        return 1;
    set14:
        put32(m->rec + 0x14, get32(e + 4)); /* PS1-layout: the 16-byte table entry */
        return 1;
    }
notfound:
    return -1;
}

/* the call under the fatal hook; a stop at the trap comes back as *fatal = 1 */
static __attribute__((noinline)) int call_trapped(int keymode, int *fatal) {
    volatile s32 res = -7;
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);

    *fatal = 0;
    if (setjmp(jb) == 0)
        res = Table_lookup_entry(ps1ram + REC_OFF, PS1_KSEG0_BASE + TB_OFF, keymode ? ps1ram + KEY_OFF + 0x10 : NULL);
    else
        *fatal = 1;
    ps1_set_fatal_hook(old);
    return (int)res;
}

static int nhit[8], nmiss, nneg;
static int fatal_ok_calls;

static const u32 CLS[8] = {0x00, 0x10, 0x20, 0x40, 0x60, 0x80, 0xC0, 0xE0};

static int cidx(u32 cls) {
    int i;

    for (i = 0; i < 8; i++)
        if (CLS[i] == cls)
            return i;
    return 0;
}

/* one case: `n` entries (the table word is `nword`, possibly negative with no entries read), the record's type bytes and a key mode */
static void run_case(s32 nword, u32 nent, u32 rec1, u32 rec2, int keymode /* 0 null, 1 key */, u32 keyval, u32 target /* entry index to make match, or 99 */,
                     u32 variant) {
    Img *m = &before;
    u32 i;
    u32 cls, k;
    int w, r, ok, fatal;
    s32 n = nword;

    for (i = 0; i < sizeof(*m); i++)
        ((u8 *)m)[i] = (u8)rng();
    m->rec[1] = (u8)rec1;
    m->rec[2] = (u8)rec2;
    put32(m->tb, (u32)nword);
    if (keymode)
        m->key[0x10] = (u8)keyval;
    /* the entries: random class from the eight, random b1/b2, valid pointers for the classes that copy, any words for the others */
    for (i = 0; i < nent; i++) {
        u8 *e = ENT(m, i);

        e[0] = (u8)CLS[rng() & 7]; /* PS1-layout: the 16-byte table entry */
        e[1] = (u8)rng(); /* PS1-layout: the 16-byte table entry */
        e[2] = (u8)rng(); /* PS1-layout: the 16-byte table entry */
        put32(e + 4, PS1_KSEG0_BASE + SRC_OFF + 0x100u * (rng() % NSRC)); /* PS1-layout: the 16-byte table entry */
        put32(e + 8, PS1_KSEG0_BASE + P8_OFF + 0x10u * (rng() % NP8)); /* PS1-layout: the 16-byte table entry */
        put32(e + 12, rng()); /* PS1-layout: the 16-byte table entry */
        if (e[0] != 0x20 && e[0] != 0x40) { /* p4 and p8 are plain words for the other classes: stored or ignored, never followed */ /* PS1-layout: the 16-byte table entry */
            put32(e + 4, rng()); /* PS1-layout: the 16-byte table entry */
            put32(e + 8, rng()); /* PS1-layout: the 16-byte table entry */
        }
    }
    cls = class_of[rec1];
    if (cls == 0x60 && rec2 >= 0x80)
        cls = 0x10;
    /* make the target match the three tests; the others near-miss in one test in a variant-dependent way */
    for (i = 0; i < nent; i++) {
        u8 *e = ENT(m, i);

        if (i == target) {
            e[0] = (u8)cls; /* PS1-layout: the 16-byte table entry */
            e[1] = (u8)rec2; /* PS1-layout: the 16-byte table entry */
            if (keymode)
                e[2] = (u8)keyval; /* PS1-layout: the 16-byte table entry */
            if (cls == 0x20 || cls == 0x40) {
                put32(e + 4, PS1_KSEG0_BASE + SRC_OFF + 0x100u * (rng() % NSRC)); /* PS1-layout: the 16-byte table entry */
                put32(e + 8, PS1_KSEG0_BASE + P8_OFF + 0x10u * (rng() % NP8)); /* PS1-layout: the 16-byte table entry */
            }
        } else if (i < target && variant != 0) {
            /* an entry before the target that nearly matches: one of the three tests fails */
            k = variant % 3u;
            e[0] = (u8)cls; /* PS1-layout: the 16-byte table entry */
            e[1] = (u8)rec2; /* PS1-layout: the 16-byte table entry */
            if (keymode)
                e[2] = (u8)keyval; /* PS1-layout: the 16-byte table entry */
            if (k == 0)
                e[0] = (u8)(cls ^ 0x10u); /* PS1-layout: the 16-byte table entry */
            else if (k == 1)
                e[1] = (u8)(rec2 + 1u + (rng() & 0x7Eu)); /* PS1-layout: the 16-byte table entry */
            else if (keymode)
                e[2] = (u8)(keyval + 1u + (rng() & 0x7Eu)); /* PS1-layout: the 16-byte table entry */
            else
                e[1] = (u8)(rec2 ^ 0x80u); /* PS1-layout: the 16-byte table entry */
            if (e[0] == 0x20 || e[0] == 0x40) { /* PS1-layout: the 16-byte table entry */
                put32(e + 4, PS1_KSEG0_BASE + SRC_OFF + 0x100u * (rng() % NSRC)); /* PS1-layout: the 16-byte table entry */
                put32(e + 8, PS1_KSEG0_BASE + P8_OFF + 0x10u * (rng() % NP8)); /* PS1-layout: the 16-byte table entry */
            }
        }
    }
    want_c = *m;
    want_m = *m;
    w = by_construction(&want_c, n, keymode, (u8)keyval);
    r = asm_model(&want_m, n, keymode, (u8)keyval);
    FT_CHECK(w == r && memcmp(&want_c, &want_m, sizeof(Img)) == 0);

    memcpy(ps1ram + REC_OFF, m->rec, REC_LEN);
    memcpy(ps1ram + TB_OFF, m->tb, TB_LEN);
    memcpy(ps1ram + KEY_OFF, m->key, KEY_LEN);
    memcpy(ps1ram + SRC_OFF, m->src, NSRC * 0x100u);
    memcpy(ps1ram + P8_OFF, m->p8, NP8 * 0x10u);
    fatal_msg[0] = 0;
    r = call_trapped(keymode, &fatal);
    memcpy(now.rec, ps1ram + REC_OFF, REC_LEN);
    memcpy(now.tb, ps1ram + TB_OFF, TB_LEN);
    memcpy(now.key, ps1ram + KEY_OFF, KEY_LEN);
    memcpy(now.src, ps1ram + SRC_OFF, NSRC * 0x100u);
    memcpy(now.p8, ps1ram + P8_OFF, NP8 * 0x10u);
    if (w < 0) {
        ok = fatal && strstr(fatal_msg, "0x87654321") != NULL;
        fatal_ok_calls += ok;
        nmiss++;
    } else {
        ok = !fatal && r == 1;
        nhit[cidx(cls)]++;
    }
    ok = ok && memcmp(&now, &want_c, sizeof(Img)) == 0;
    if (nword < 0)
        nneg++;
    if (!ok)
        fprintf(stderr, "Table_lookup_entry(n %d, entries %u, rec1 0x%02X, rec2 0x%02X, key %s 0x%02X, target %u, variant %u): differs (want %s, got %s)\n", nword,
                nent, rec1, rec2, keymode ? "yes" : "no", keyval, target, variant, w < 0 ? "a stop at the trap" : "result 1", fatal ? "a stop" : "a return");
    FT_CHECK(ok);
}

void functest_Table_lookup_entry(void) {
    static u8 saved_ram[PS1_RAM_SIZE], saved_scratch[PS1_SCRATCH_SIZE];
    u32 t, v, nent, variant, km, i, r1, r2;

    memcpy(saved_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scratch, g_scratch, PS1_SCRATCH_SIZE);
    build_classes();
    memset(nhit, 0, sizeof(nhit));
    nmiss = nneg = 0;
    fatal_ok_calls = 0;
    /* the table is empty or has negative count: no match, the trap */
    run_case(0, 0, 0x20, 5, 0, 0, 99, 0);
    run_case(-1, 4, 0x20, 5, 0, 0, 0, 0);
    run_case((s32)(1u << 31), 4, 0x20, 5, 1, 7, 0, 0);
    /* the count word below the entries present: an entry that would match lies beyond it */
    for (i = 0; i < 6; i++)
        run_case((s32)i, 8, 0x20 + (i & 1u) * 0x20u, (u8)(i * 3u), (int)(i & 1u), 9, i, 0);
    /* every type byte with every target position of a 6-entry table, both key modes; byte 2 across the 0x80 edge */
    for (v = 0; v < 256; v++)
        for (km = 0; km < 2; km++)
            for (t = 0; t < 6; t++)
                for (variant = 0; variant < 3; variant++) {
                    r2 = (v + t) % 5u == 0 ? 0x7Fu : (v + t) % 5u == 1 ? 0x80u : (v + t) % 5u == 2 ? 0xFFu : (v + t) % 5u == 3 ? 0u : (rng() & 0xFFu);
                    run_case(6, 6, v, r2, (int)km, rng() & 0xFFu, t, variant);
                }
    /* class 0x60 with byte 2 on both sides of 0x80, and an entry of class 0x10 and one of class 0x60 that differ only in the class */
    for (r1 = 0x60; r1 < 0x80; r1 += 5)
        for (r2 = 0x7D; r2 < 0x83; r2++)
            for (t = 0; t < 4; t++)
                for (km = 0; km < 2; km++)
                    run_case(4, 4, r1, r2, (int)km, 0x33, t, 1u + (t & 1u));
    /* counts 1 and 16, the last entry as the target */
    for (v = 0; v < 8; v++) {
        run_case(1, 1, CLS[v] + (v ? 3u : 0u), 0x12, 0, 0, 0, 0);
        run_case(16, 16, CLS[v] + 1u, 0x12, 1, 0x55, 15, 1);
        run_case(16, 16, CLS[v] + 1u, 0x12, 1, 0x55, 99, 0);
    }
    /* random */
    for (i = 0; i < 20000; i++) {
        u32 r = rng();

        nent = 1 + (r & 15u);
        run_case((s32)nent, nent, (r >> 4) & 0xFFu, (r >> 12) & 0xFFu, (int)((r >> 20) & 1u), (r >> 21) & 0xFFu, (r >> 29) == 0 ? 99u : rng() % nent, (r >> 30));
    }
    for (i = 0; i < 8; i++)
        FT_CHECK(nhit[i] > 100);
    FT_CHECK(nmiss > 50);
    FT_CHECK(fatal_ok_calls == nmiss);
    FT_CHECK(nneg >= 2);
    memcpy(ps1ram, saved_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scratch, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, saved_scratch, PS1_SCRATCH_SIZE) == 0);
}
