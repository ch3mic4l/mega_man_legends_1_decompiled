/* Test of the PC libgpu layer (`make pc-test`): the link macros of include/psyq/libgpu.h, ClearOTag/ClearOTagR/DrawOTag
 * and the ordering-table walker, on synthetic ordering tables in a PRIM_BUF buffer and in ps1ram. No SDL3, no game code.
 * Prints one summary line; exit 0 if every check passed, 1 otherwise. */
#include "psyq/libgpu.h"

#include "gpu_classic.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* natively defined buffers: ordering tables and primitives in .psxprim */
PRIM_BUF(ot_native, 256);    /* 64 entries */
PRIM_BUF(prim_native, 2048);

/* the same in ps1ram: past the game's own data (these offsets are only ever touched by this program) */
#define OT_RAM_OFF 0x180000
#define PRIM_RAM_OFF 0x181000
#define OT_RAM ((u32 *)(ps1ram + OT_RAM_OFF))
#define PRIM_RAM ((u32 *)(ps1ram + PRIM_RAM_OFF))
#define OT_NATIVE ((u32 *)ot_native)
#define PRIM_NATIVE ((u32 *)prim_native)

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "gputest.c:%d: FAILED: %s\n", line, what);
    }
}

/* the word at arena offset `off` (also one outside it: computed on the integer, so no out-of-bounds pointer arithmetic) */
static u32 *arena_word(int64_t off) {
    return (u32 *)((uintptr_t)g_arena + (uintptr_t)off);
}

static u32 off_of(const void *p) {
    return PS1_ARENA_OFF(p);
}

/* what a sink saw */
typedef struct {
    u32 n;
    const u32 *words[16];
    u32 count[16];
    u32 first[16];
    void *user;
} Seen;

static void collect(const u32 *words, u32 count, void *user) {
    Seen *s = user;

    if (s->n < 16) {
        s->words[s->n] = words;
        s->count[s->n] = count;
        s->first[s->n] = words[0];
    }
    s->n++;
}

static Seen walk(u32 *ot) {
    Seen s;
    GpuPrimSink old;

    memset(&s, 0, sizeof(s));
    old = gpu_set_prim_sink(collect, &s);
    gpu_walk_ot(ot);
    gpu_set_prim_sink(old, NULL);
    return s;
}

/* a primitive of `len` words after its tag: the words are marker | index, the link is unset */
static u32 *mkprim(u32 *p, u32 len, u32 marker) {
    u32 i;

    p[0] = 0;
    setlen(p, len);
    for (i = 1; i <= len; i++) {
        p[i] = marker | (i - 1);
    }
    return p;
}

/* fatal-path helper: runs fn(arg) with the hook installed; 1 if it hit ps1_fatal (message in last_message) */
static jmp_buf fatal_jmp;
static char last_message[200];

static void on_fatal(const char *message) {
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

static int is_fatal(void (*fn)(void *), void *arg) {
    volatile int fatal = 0;
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);

    last_message[0] = 0;
    if (setjmp(fatal_jmp) == 0) {
        fn(arg);
    } else {
        fatal = 1;
    }
    ps1_set_fatal_hook(old);
    return fatal;
}

static int message_has(const char *needle) {
    return strstr(last_message, needle) != NULL;
}

static int message_has_hex(u32 value) {
    char buf[16];

    snprintf(buf, sizeof(buf), "0x%x", value);
    return message_has(buf);
}

/* ---- P_TAG and the single-primitive macros ------------------------------------------------------------------------ */

static void test_tag(void) {
    u32 p[4];
    u32 addrs[] = {0, 1, 0x1234, 0x1FFFFF, 0x800000, 0xFFFFFE, PSX_OT_END};
    u32 lens[] = {0, 1, 4, 9, 255};
    unsigned i, j;

    CHECK(sizeof(P_TAG) == 4);
    CHECK(PSX_TAG_ADDR_MASK == (1u << 24) - 1 && PSX_TAG_LEN_SHIFT == 24 && PSX_OT_END == PSX_TAG_ADDR_MASK);
    for (i = 0; i < sizeof(addrs) / sizeof(addrs[0]); i++) {
        for (j = 0; j < sizeof(lens) / sizeof(lens[0]); j++) {
            u32 raw;

            memset(p, 0, sizeof(p));
            setaddr(p, addrs[i]);
            setlen(p, lens[j]);
            raw = p[0];
            /* the bitfield and the walker's mask and shift agree, both ways */
            CHECK(raw == ((lens[j] << PSX_TAG_LEN_SHIFT) | addrs[i]));
            CHECK((raw & PSX_TAG_ADDR_MASK) == addrs[i] && (raw >> PSX_TAG_LEN_SHIFT) == lens[j]);
            CHECK(getaddr(p) == addrs[i] && getlen(p) == lens[j]);
            p[0] = (lens[j] << PSX_TAG_LEN_SHIFT) | addrs[i];
            CHECK(getaddr(p) == addrs[i] && getlen(p) == lens[j]);
            CHECK(isendprim(p) == (addrs[i] == PSX_OT_END));
        }
    }
    /* setaddr leaves the length alone and the reverse; the next word is not touched */
    p[0] = 0;
    p[1] = 0x11223344;
    setlen(p, 7);
    setaddr(p, 0xABCDEF);
    CHECK(getlen(p) == 7 && getaddr(p) == 0xABCDEF && p[1] == 0x11223344);
    setlen(p, 0);
    CHECK(getaddr(p) == 0xABCDEF);
    /* the command byte is the top byte of the word after the tag (r0, g0, b0, code) */
    p[1] = 0;
    setcode(p, 0x2C);
    CHECK(p[1] == 0x2C000000 && getcode(p) == 0x2C && getaddr(p) == 0xABCDEF);
    p[1] = 0x12345678;
    CHECK(getcode(p) == 0x12);
    termPrim(p);
    CHECK(getaddr(p) == PSX_OT_END && isendprim(p) && getlen(p) == 0);
}

/* ---- ClearOTag / ClearOTagR --------------------------------------------------------------------------------------- */

static void test_clear_chains(u32 *ot, const char *where) {
    Seen s;
    s32 i;

    (void)where;
    memset(ot, 0xA5, 9 * sizeof(u32));
    /* the original's return values (tools/pc/redux_libgpu.py, "cleartag", "cleartag-r"): &ot[n - 1], and ot */
    CHECK(ClearOTag(ot, 8) == &ot[7]);
    CHECK(ClearOTag(ot, 1) == &ot[0]);
    ClearOTag(ot, 8);
    for (i = 0; i < 7; i++) {
        CHECK(getaddr(&ot[i]) == off_of(&ot[i + 1]) && getlen(&ot[i]) == 0);
        CHECK(nextPrim(&ot[i]) == (void *)&ot[i + 1]);
    }
    CHECK(isendprim(&ot[7]) && getlen(&ot[7]) == 0);
    s = walk(ot);
    CHECK(s.n == 0);                        /* entries are skipped */
    ClearOTag(ot, 1);
    CHECK(isendprim(&ot[0]));

    memset(ot, 0xA5, 9 * sizeof(u32));
    CHECK(ClearOTagR(ot, 8) == ot);
    CHECK(ClearOTagR(ot, 1) == ot);
    ClearOTagR(ot, 8);
    CHECK(isendprim(&ot[0]) && getlen(&ot[0]) == 0);
    for (i = 1; i < 8; i++) {
        CHECK(getaddr(&ot[i]) == off_of(&ot[i - 1]) && getlen(&ot[i]) == 0);
        CHECK(nextPrim(&ot[i]) == (void *)&ot[i - 1]);
    }
    s = walk(ot + 7);
    CHECK(s.n == 0);
    ClearOTagR(ot, 1);
    CHECK(isendprim(&ot[0]));
    CHECK(ot[8] == 0xA5A5A5A5);             /* nothing written past n entries */
}

/* ---- primitives in a table ---------------------------------------------------------------------------------------- */

/* p1 (3 words), p2 (1), p3 (9) at ot[2] and p4 (4) at ot[5], the table forward: the walker sees the entries in index
 * order, and inside one entry the last primitive added first */
static void test_forward(u32 *ot, u32 *prims, const char *where) {
    u32 *p1 = mkprim(prims, 3, 0x100);
    u32 *p2 = mkprim(prims + 8, 1, 0x200);
    u32 *p3 = mkprim(prims + 16, 9, 0x300);
    u32 *p4 = mkprim(prims + 32, 4, 0x400);
    Seen s;

    (void)where;
    ClearOTag(ot, 8);
    addPrim(&ot[2], p1);
    addPrim(&ot[2], p2);
    addPrim(&ot[2], p3);
    addPrim(&ot[5], p4);
    CHECK(nextPrim(&ot[2]) == (void *)p3 && nextPrim(p3) == (void *)p2 && nextPrim(p2) == (void *)p1);
    CHECK(nextPrim(p1) == (void *)&ot[3]);
    CHECK(nextPrim(&ot[5]) == (void *)p4 && nextPrim(p4) == (void *)&ot[6]);
    s = walk(ot);
    CHECK(s.n == 4);
    CHECK(s.words[0] == p3 + 1 && s.count[0] == 9 && s.first[0] == 0x300);
    CHECK(s.words[1] == p2 + 1 && s.count[1] == 1 && s.first[1] == 0x200);
    CHECK(s.words[2] == p1 + 1 && s.count[2] == 3 && s.first[2] == 0x100);
    CHECK(s.words[3] == p4 + 1 && s.count[3] == 4 && s.first[3] == 0x400);
    CHECK(s.words[0][8] == 0x308);          /* every word of the longest one is reachable */
    /* walking from the middle of the table starts there */
    s = walk(&ot[3]);
    CHECK(s.n == 1 && s.words[0] == p4 + 1);
    s = walk(p2);                           /* a primitive is a valid start too: p2, p1, then on from ot[3] to p4 */
    CHECK(s.n == 3 && s.words[0] == p2 + 1 && s.words[1] == p1 + 1 && s.words[2] == p4 + 1);
}

/* the reverse table is drawn from its last entry: higher entries first */
static void test_reverse(u32 *ot, u32 *prims) {
    u32 *p1 = mkprim(prims, 6, 0x500);
    u32 *p2 = mkprim(prims + 8, 2, 0x600);
    u32 *p3 = mkprim(prims + 16, 5, 0x700);
    Seen s;

    ClearOTagR(ot, 8);
    addPrim(&ot[2], p1);
    addPrim(&ot[6], p2);
    addPrim(&ot[6], p3);
    s = walk(ot + 7);
    CHECK(s.n == 3);
    CHECK(s.words[0] == p3 + 1 && s.count[0] == 5);
    CHECK(s.words[1] == p2 + 1 && s.count[1] == 2);
    CHECK(s.words[2] == p1 + 1 && s.count[2] == 6 && s.first[2] == 0x500);
    s = walk(ot + 3);                       /* entries below 3: only p1 */
    CHECK(s.n == 1 && s.words[0] == p1 + 1);
}

static void test_prims_and_cats(u32 *ot, u32 *prims) {
    u32 *a = mkprim(prims, 2, 0x10);
    u32 *b = mkprim(prims + 4, 3, 0x20);
    u32 *c = mkprim(prims + 8, 1, 0x30);
    Seen s;

    ClearOTag(ot, 4);
    /* a, b pre-linked as a pair (catPrim), then the pair added to the entry (addPrims: ot -> a -> b -> old) */
    termPrim(b);
    catPrim(a, b);
    CHECK(!isendprim(a) && nextPrim(a) == (void *)b && isendprim(b));
    addPrims(&ot[1], a, b);
    CHECK(nextPrim(&ot[1]) == (void *)a && nextPrim(a) == (void *)b && nextPrim(b) == (void *)&ot[2]);
    addPrim(&ot[1], c);
    s = walk(ot);
    CHECK(s.n == 3 && s.words[0] == c + 1 && s.words[1] == a + 1 && s.words[2] == b + 1);
    /* termPrim cuts the chain: the walker stops at a terminated primitive */
    termPrim(a);
    CHECK(isendprim(a));
    s = walk(ot);
    CHECK(s.n == 2 && s.words[0] == c + 1 && s.words[1] == a + 1);
    /* catPrim to a primitive in the other half of the arena */
    termPrim(c);
    catPrim(c, ot + 3);
    CHECK(nextPrim(c) == (void *)(ot + 3));
}

/* ---- the two halves of the arena link to each other --------------------------------------------------------------- */

static void test_cross_links(void) {
    u32 *ot_n = OT_NATIVE, *ot_r = OT_RAM;
    u32 *pn = mkprim(PRIM_NATIVE + 64, 4, 0x800);
    u32 *pr = mkprim(PRIM_RAM + 64, 2, 0x900);
    Seen s;

    /* the offset of a ps1ram object is its PS1 physical address; a PRIM_BUF buffer's is at or past the end of ps1ram */
    CHECK(off_of(pr) == (u32)((PS1_A(pr) - PS1_KSEG0_BASE)));
    CHECK(off_of(pr) == PRIM_RAM_OFF + 256);
    CHECK(off_of(pn) >= PS1_RAM_SIZE);

    /* an OT in .psxprim with a primitive in ps1ram */
    ClearOTag(ot_n, 4);
    addPrim(&ot_n[1], pr);
    CHECK(getaddr(&ot_n[1]) == PRIM_RAM_OFF + 256 && nextPrim(&ot_n[1]) == (void *)pr);
    s = walk(ot_n);
    CHECK(s.n == 1 && s.words[0] == pr + 1 && s.count[0] == 2 && s.first[0] == 0x900);

    /* an OT in ps1ram with a primitive in .psxprim */
    ClearOTag(ot_r, 4);
    addPrim(&ot_r[2], pn);
    CHECK(getaddr(&ot_r[2]) == off_of(pn) && getaddr(&ot_r[2]) >= PS1_RAM_SIZE);
    s = walk(ot_r);
    CHECK(s.n == 1 && s.words[0] == pn + 1 && s.count[0] == 4 && s.first[0] == 0x800);

    /* one chain across both: ps1ram OT -> .psxprim prim -> ps1ram prim -> back into the ps1ram OT */
    ClearOTag(ot_r, 4);
    termPrim(pr);
    catPrim(pn, pr);
    addPrim(&ot_r[0], pn);                  /* ot_r[0] -> pn -> ot_r[1] */
    s = walk(ot_r);
    CHECK(s.n == 1);
    termPrim(pn);
    catPrim(pn, pr);                        /* pn -> pr (ends) */
    s = walk(pn);
    CHECK(s.n == 2 && s.words[0] == pn + 1 && s.words[1] == pr + 1);
}

/* ---- DrawOTag and the sink ---------------------------------------------------------------------------------------- */

static void test_draw_and_sinks(void) {
    u32 *ot = OT_NATIVE;
    u32 *p1 = mkprim(PRIM_NATIVE, 5, 0xA00);
    u32 *p2 = mkprim(PRIM_NATIVE + 8, 3, 0xB00);
    u32 prims, words;
    Seen s;
    GpuPrimSink old;

    ClearOTag(ot, 16);
    addPrim(&ot[4], p1);
    addPrim(&ot[9], p2);
    /* the default sink counts and drops */
    gpu_default_sink_reset();
    DrawOTag(ot);
    gpu_default_sink_stats(&prims, &words);
    CHECK(prims == 2 && words == 8);
    DrawOTag(ot);
    gpu_default_sink_stats(&prims, &words);
    CHECK(prims == 4 && words == 16);
    gpu_default_sink_reset();
    gpu_default_sink_stats(&prims, &words);
    CHECK(prims == 0 && words == 0);
    CHECK(gpu_walk_ot(ot) == 2);            /* the walker returns the number of primitives */
    /* an installed sink gets them instead, in order; the previous one comes back */
    memset(&s, 0, sizeof(s));
    old = gpu_set_prim_sink(collect, &s);
    CHECK(old == NULL);
    DrawOTag(ot);
    CHECK(s.n == 2 && s.words[0] == p1 + 1 && s.count[0] == 5 && s.words[1] == p2 + 1 && s.count[1] == 3);
    gpu_default_sink_stats(&prims, &words);
    CHECK(prims == 2 && words == 8);        /* the default sink did not see the second DrawOTag */
    old = gpu_set_prim_sink(NULL, NULL);
    CHECK(old == collect);
    CHECK(gpu_set_prim_sink(NULL, NULL) == NULL);
    /* a 255-word primitive, the most a tag can say */
    {
        u32 *big = mkprim(PRIM_NATIVE + 64, 255, 0xC00);

        CHECK(sizeof(prim_native) >= 4 * 64 + 4 * 256);
        ClearOTag(ot, 2);
        addPrim(&ot[0], big);
        s = walk(ot);
        CHECK(s.n == 1 && s.count[0] == 255 && s.words[0][254] == (0xC00 | 254));
    }
}

/* ---- the fatal paths ---------------------------------------------------------------------------------------------- */

typedef struct {
    u32 *ot;
    s32 n;
} Args;

static void do_walk(void *a) {
    gpu_walk_ot(((Args *)a)->ot);
}

static void do_draw(void *a) {
    DrawOTag(((Args *)a)->ot);
}

static void do_clear(void *a) {
    ClearOTag(((Args *)a)->ot, ((Args *)a)->n);
}

static void do_clear_r(void *a) {
    ClearOTagR(((Args *)a)->ot, ((Args *)a)->n);
}

static void test_fatal(void) {
    u32 local[8] = {0};
    Args a;
    u32 *ot = OT_NATIVE;
    u32 arena_size = (u32)(g_arena_end - g_arena);
    u32 *end_word = arena_word(arena_size - 4);
    u32 saved = *end_word;
    u32 *p = PRIM_NATIVE + 100;

    /* an ordering table outside the arena: the stack, the scratchpad, the byte past the arena, the byte before it */
    a.ot = local;
    CHECK(is_fatal(do_walk, &a) && message_has("gpu_walk_ot") && message_has("not a 4-aligned address inside the arena"));
    CHECK(is_fatal(do_draw, &a));
    a.n = 4;
    CHECK(is_fatal(do_clear, &a) && message_has("ClearOTag"));
    CHECK(is_fatal(do_clear_r, &a) && message_has("ClearOTagR"));
    a.ot = (u32 *)g_scratch;
    CHECK(is_fatal(do_walk, &a));
    a.ot = arena_word(arena_size);
    CHECK(is_fatal(do_walk, &a));
    a.ot = arena_word(-4);
    CHECK(is_fatal(do_walk, &a));
    /* misaligned */
    a.ot = (u32 *)((u8 *)ot + 2);
    CHECK(is_fatal(do_walk, &a));
    a.n = 4;
    CHECK(is_fatal(do_clear, &a));
    /* a clear that starts inside the arena and runs out of it, and counts that are no table */
    a.ot = end_word - 3;
    a.n = 4;
    CHECK(!is_fatal(do_clear, &a));         /* exactly to the end: fine */
    a.n = 5;
    CHECK(is_fatal(do_clear, &a) && message_has("5 entries"));
    CHECK(is_fatal(do_clear_r, &a));
    a.ot = ot;
    a.n = 0;
    CHECK(is_fatal(do_clear, &a) && message_has("0 entries"));
    a.n = -3;
    CHECK(is_fatal(do_clear_r, &a));
    *end_word = saved;

    /* a pointer 4 GiB (and 8 GiB) past a valid, well-formed table: its 32-bit offset would be valid, the pointer is not */
    ot[0] = 0;
    termPrim(&ot[0]);
    CHECK(!is_fatal(do_walk, &(Args){ot, 0}));
    for (int64_t k = 1; k <= 2; k++) {
        int64_t far = (k << 32) + (int64_t)off_of(ot);

        a.ot = arena_word(far);
        a.n = 1;
        CHECK(is_fatal(do_walk, &a) && message_has("gpu_walk_ot") && message_has("not a 4-aligned address inside the arena"));
        CHECK(is_fatal(do_draw, &a));
        CHECK(is_fatal(do_clear, &a) && message_has("ClearOTag"));
        CHECK(is_fatal(do_clear_r, &a) && message_has("ClearOTagR"));
    }
    a.ot = arena_word(INT64_C(0x100000000));        /* ... and 4 GiB past the arena's first word */
    CHECK(is_fatal(do_walk, &a));

    /* a bad link: past the arena (and the largest link of all, 24 bits, that is not the terminator) */
    a.ot = ot;
    p[0] = 0;
    setaddr(p, arena_size);
    CHECK(is_fatal(do_walk, &(Args){p, 0}) && message_has("bad link") && message_has_hex(arena_size)
          && message_has_hex(off_of(p)));
    setaddr(p, 0xFFFFFE);
    CHECK(is_fatal(do_walk, &(Args){p, 0}) && message_has_hex(0xFFFFFE));
    /* a misaligned link */
    setaddr(p, off_of(ot) + 2);
    CHECK(is_fatal(do_walk, &(Args){p, 0}) && message_has("bad link") && message_has_hex(off_of(ot) + 2));
    /* a link that is fine, then the next tag is the bad one: the offset named is the tag's */
    ot[0] = 0;
    setaddr(&ot[0], off_of(p));
    setaddr(p, arena_size + 4);
    CHECK(is_fatal(do_walk, &(Args){ot, 0}) && message_has_hex(off_of(p)) && message_has_hex(arena_size + 4));

    /* a primitive whose words run past the arena: a tag in the arena's last word claiming 3 words */
    *end_word = 0;
    setlen(end_word, 3);
    termPrim(end_word);
    CHECK(is_fatal(do_walk, &(Args){end_word, 0}) && message_has("ends outside the arena")
          && message_has_hex(arena_size - 4));
    setlen(end_word, 0);                    /* the same tag as an ordering-table entry: fine */
    CHECK(!is_fatal(do_walk, &(Args){end_word, 0}));
    *end_word = saved;

    /* a cycle: an entry that links to itself; and a two-entry loop; the walker gives up with the offset */
    ot[0] = 0;
    setaddr(&ot[0], off_of(&ot[0]));
    CHECK(is_fatal(do_walk, &(Args){ot, 0}) && message_has("cycle") && message_has_hex(off_of(&ot[0])));
    setaddr(&ot[0], off_of(&ot[1]));
    ot[1] = 0;
    setaddr(&ot[1], off_of(&ot[0]));
    CHECK(is_fatal(do_walk, &(Args){ot, 0}) && message_has("cycle"));
    /* a cycle through primitives (len > 0) calls the sink until the bound: still fatal */
    mkprim(p, 1, 0);
    setaddr(p, off_of(p));
    CHECK(is_fatal(do_draw, &(Args){p, 0}) && message_has("cycle"));
    gpu_default_sink_reset();
}

int main(void) {
    u32 *ot_n = OT_NATIVE;
    u32 *ot_r = OT_RAM;

    test_tag();
    test_clear_chains(ot_n, ".psxprim");
    test_clear_chains(ot_r, "ps1ram");
    test_forward(ot_n, PRIM_NATIVE, ".psxprim");
    test_forward(ot_r, PRIM_RAM, "ps1ram");
    test_forward(ot_n, PRIM_RAM, "ot .psxprim, prims ps1ram");
    test_forward(ot_r, PRIM_NATIVE, "ot ps1ram, prims .psxprim");
    test_reverse(ot_n, PRIM_NATIVE);
    test_reverse(ot_r, PRIM_RAM);
    test_reverse(ot_r, PRIM_NATIVE);
    test_prims_and_cats(ot_n, PRIM_NATIVE);
    test_prims_and_cats(ot_r, PRIM_RAM);
    test_cross_links();
    test_draw_and_sinks();
    test_fatal();
    if (n_failed != 0) {
        printf("pc-gputest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-gputest: PASS (%d checks; arena %ld bytes)\n", n_checks, (long)(g_arena_end - g_arena));
    return 0;
}
