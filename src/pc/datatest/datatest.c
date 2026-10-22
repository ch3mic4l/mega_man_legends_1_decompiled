/* Test of the chunk loader and the C walks (`make pc-test`; docs/pc-data-model.md, "Data model", "The C walk"), on archives built
 * here from a formula: no game data, no disc image, no SDL3. The synthetic archive has the shape of tests/test_datawalk.py's
 * (an IDX, MDT, STG, HED, EBD and PBD chunk and a type-9 chunk); the walk lines, checksums and findings expected below were
 * derived by hand (counts, node addresses) and cross-checked against tools/pc/datawalk.py on the same bytes
 * (`pc_datatest DIR` writes every archive the walk cases build, and tests/test_pc_data.py runs pc_datacheck and datawalk.py on each
 * and compares them line for line, so a wrong expectation here shows up there too). Prints one summary line
 * `pc-datatest: PASS (N checks)`; exit 0 if every check passed, 1 otherwise. */
#include "chunk.h"
#include "datawalk.h"

#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "sha1.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "datatest.c:%d: FAILED: %s\n", line, what);
    }
}

static void on_fatal(const char *message) {
    fprintf(stderr, "datatest.c: unexpected ps1_fatal: %s\n", message);
    printf("pc-datatest: FAIL (unexpected fatal: %s)\n", message);
    exit(1);
}

#define A(off) (PS1_KSEG0_BASE + (off))
#define IDX_BASE A(0x15C000)
#define MDT_BASE A(0x164000)
#define EBD_BASE A(0x16C000)
#define STG_BASE A(0x194000)
#define HED_BASE A(0x13A000)
#define HD2_BASE A(0x139F00)
#define PBD_BASE A(0xE0000)
#define NODE1_KEY A(0xB0042)       /* an address-like key, which the HED record of node 1 carries too */
#define PACKED(tag, addr) (((u32)(tag) << 24) | ((addr) & ((1u << 24) - 1)))

/* ---- the archive builder ---- */
#define MAX_ARCHIVE 0x20000
static u8 arch[MAX_ARCHIVE];
static u32 alen;

static void put32(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
    p[2] = (u8)(v >> 16);
    p[3] = (u8)(v >> 24);
}

/* one chunk: a 0x800 header (type, size, declared sectors, load address at +0xC, path at +0x40) and `payload_sectors`
 * sectors of payload, of which `len` bytes are written (the rest zero) */
static void raw_chunk(u32 type, u32 size, u32 sectors, u32 base, const char *path, const void *payload, u32 len,
                      u32 payload_sectors) {
    u8 *h = arch + alen;

    memset(h, 0, (size_t)(1 + payload_sectors) * PC_DATA_SECTOR);
    put32(h, type);
    put32(h + 4, size);
    put32(h + 8, sectors);
    put32(h + 12, base);
    strcpy((char *)h + 0x40, path);
    if (len != 0) {
        memcpy(h + PC_DATA_SECTOR, payload, len);
    }
    alen += (1 + payload_sectors) * PC_DATA_SECTOR;
}

/* a type-0 chunk of `nwords` words, the payload rounded to whole sectors */
static void data_chunk(u32 base, const char *path, const u32 *words, u32 nwords) {
    u32 sectors = (nwords * 4 + PC_DATA_SECTOR - 1) / PC_DATA_SECTOR;

    raw_chunk(0, nwords * 4, 1 + sectors, base, path, words, nwords * 4, sectors);
}

static void sentinel(void) {
    raw_chunk(0xFFFFFFFFu, 0, 0, 0, "", NULL, 0, 0);
}

/* ---- the synthetic stage archive (the words are patched by the cases) ---- */
static u32 w_idx[6], w_mdt[7], w_stg[40], w_hed[4], w_ebd[9], w_pbd[4];
static u32 n_idx, n_mdt, n_stg, n_hed, n_ebd, n_pbd;
static int overlap_extra;

static void reset_words(void) {
    static const u32 stg[40] = {0};
    u32 i;

    /* IDX: two 12-byte records; record 0 is null, record 1 = {1, 2, 3, 4, node 1} */
    w_idx[0] = w_idx[1] = w_idx[2] = 0;
    w_idx[3] = 1 | (2u << 16);
    w_idx[4] = 3 | (4u << 16);
    w_idx[5] = STG_BASE + 0x30;
    n_idx = 6;
    /* MDT: two entries (the first run is the end of the header, 4 + 8 * 2 = 20), then two cell words */
    w_mdt[0] = 2;
    w_mdt[1] = 0x11111111;
    w_mdt[2] = MDT_BASE + 20;
    w_mdt[3] = 0x22222222;
    w_mdt[4] = MDT_BASE + 22;
    w_mdt[5] = A(0x8000);
    w_mdt[6] = A(0xC800C);
    n_mdt = 7;
    /* STG: two nodes (0x60 bytes), a type-1 sublist at +0x60 (one header word, one pair of packed pointers into the
     * pair-target region [+0x70, +0x80)), the region (4 words), the record array at +0x80 (node 1's pA): one record
     * {colour word, colour word, pointer to +0x90, 0} and 16 more bytes */
    memcpy(w_stg, stg, sizeof(w_stg));
    w_stg[0] = 0xFFFFFFFFu;
    for (i = 6; i < 12; i++) {
        w_stg[i] = STG_BASE + 0x60;
    }
    w_stg[12] = NODE1_KEY;
    w_stg[13] = STG_BASE + 0x80;
    w_stg[18] = STG_BASE + 0x60;
    w_stg[24] = 0x00000101;
    w_stg[25] = 0x7C00001D;
    w_stg[26] = PACKED(0x40, STG_BASE + 0x70);
    w_stg[27] = PACKED(0x08, STG_BASE + 0x78);
    w_stg[32] = A(0x8000);
    w_stg[33] = A(0xC800C);
    w_stg[34] = STG_BASE + 0x90;
    n_stg = 40;
    /* HED: {NODE1_KEY, node 1}, then the {0, 0} terminator */
    w_hed[0] = NODE1_KEY;
    w_hed[1] = STG_BASE + 0x30;
    w_hed[2] = w_hed[3] = 0;
    n_hed = 4;
    /* EBD: one record {kind 0xE0, p0 = end of the header (4 + 16), 0, 0}, then the body: a pointer table (a pointer to +28
     * and a zero) and a leaf */
    w_ebd[0] = 1;
    w_ebd[1] = 0xE0;
    w_ebd[2] = EBD_BASE + 20;
    w_ebd[3] = w_ebd[4] = 0;
    w_ebd[5] = EBD_BASE + 28;
    w_ebd[6] = 0;
    w_ebd[7] = A(0x50000);
    w_ebd[8] = 5;
    n_ebd = 9;
    /* PBD: a header of two words (a pointer to +8 and a zero), then a leaf */
    w_pbd[0] = PBD_BASE + 8;
    w_pbd[1] = 0;
    w_pbd[2] = 1;
    w_pbd[3] = 2;
    n_pbd = 4;
    overlap_extra = 0;
}

static void build_archive(void) {
    static const u32 extra[2] = {5, 6};

    alen = 0;
    data_chunk(IDX_BASE, "..\\MAP\\DATA\\X_MAP.IDX", w_idx, n_idx);
    data_chunk(MDT_BASE, "..\\MAP\\DATA\\X_MAP.MDT", w_mdt, n_mdt);
    data_chunk(STG_BASE, "..\\SCR\\DATA\\X.STG", w_stg, n_stg);
    data_chunk(HED_BASE, "..\\SCR\\DATA\\X.HED", w_hed, n_hed);
    data_chunk(EBD_BASE, "..\\EMBIN\\X.EBD", w_ebd, n_ebd);
    data_chunk(PBD_BASE, "..\\PLBIN\\X.PBD", w_pbd, n_pbd);
    raw_chunk(9, 0, 1, 0, "..\\OBJ\\X.TIM", NULL, 0, 0);       /* a header-only chunk */
    if (overlap_extra) {
        data_chunk(PBD_BASE + 4, "..\\PLBIN\\Y.PBD", extra, 2);
    }
    sentinel();
}

/* ---- running the walks ---- */
#define MAX_LINES 16
typedef struct {
    char lines[MAX_LINES][400];
    int n_lines;
    PcFindings findings;
    PcWalkTotals totals;
    PcDataArchive archive;
    char err[PC_DATA_ERR_SIZE];
} Run;

static int load_run(Run *r, const u8 *bytes, u32 size) {
    memset(r, 0, sizeof(*r));
    memset(ps1ram, 0, PS1_RAM_SIZE);
    pc_walk_totals_init(&r->totals);
    return pc_data_load_bytes("X.BIN", bytes, size, &r->archive, r->err, sizeof(r->err));
}

/* every walk in datawalk.py's order, the overlaps first among the findings */
static void walk_all(Run *r) {
    PcWalker *w = pc_walker_new(&r->archive);
    int k;
    u32 c, o;

    for (o = 0; o < r->archive.n_overlaps; o++) {
        char text[160];

        snprintf(text, sizeof(text), "X.BIN: type-0 chunks %u and %u overlap in RAM", (unsigned)r->archive.overlaps[o].first,
                 (unsigned)r->archive.overlaps[o].second);
        pc_findings_add(&r->findings, text);
    }
    for (k = 0; k < PC_WALKS; k++) {
        for (c = 0; c < r->archive.n_chunks; c++) {
            const PcDataChunk *ch = &r->archive.chunks[c];
            PcWalkResult res;

            if (ch->kind != pc_walk_data_kind((PcWalkKind)k)) {
                continue;
            }
            pc_walk_chunk(w, ch, &r->findings, &res);
            pc_walk_format(&r->archive, ch, &res, r->lines[r->n_lines++], sizeof(r->lines[0]));
            pc_walk_totals_add(&r->totals, &res);
        }
    }
    pc_walker_free(w);
}

static void run_free(Run *r) {
    pc_findings_free(&r->findings);
    pc_data_free(&r->archive);
}

static int has_line(const Run *r, const char *line) {
    int i;

    for (i = 0; i < r->n_lines; i++) {
        if (strcmp(r->lines[i], line) == 0) {
            return 1;
        }
    }
    return 0;
}

static int has_finding(const Run *r, const char *text) {
    size_t i;

    for (i = 0; i < r->findings.n; i++) {
        if (strcmp(r->findings.text[i], text) == 0) {
            return 1;
        }
    }
    return 0;
}

/* with a directory argument every archive the walk cases build is also written there (case-NN.bin), for
 * tests/test_pc_data.py, which runs pc_datacheck and tools/pc/datawalk.py on each and compares them */
static const char *dump_dir;
static int dump_count;

static void dump_archive(void) {
    char path[512];
    FILE *f;

    if (dump_dir == NULL) {
        return;
    }
    snprintf(path, sizeof(path), "%s/case-%02d.bin", dump_dir, dump_count++);
    f = fopen(path, "wb");
    if (f == NULL || fwrite(arch, 1, alen, f) != alen) {
        fprintf(stderr, "datatest.c: cannot write %s\n", path);
        exit(2);
    }
    fclose(f);
}

/* builds and walks the current words; the caller frees */
static void build_and_walk(Run *r) {
    build_archive();
    dump_archive();
    CHECK(load_run(r, arch, alen) == 0);
    walk_all(r);
}

/* ---- the checks ---- */
static void test_checksum_and_vectors(void) {
    /* FNV-1a 32 test vectors (the same as tests/test_datawalk.py: "", "a", "foobar") */
    CHECK(pc_fnv1a32("", 0, PC_FNV_BASIS) == 0x811C9DC5u);
    CHECK(pc_fnv1a32("a", 1, PC_FNV_BASIS) == 0xE40C292Cu);
    CHECK(pc_fnv1a32("foobar", 6, PC_FNV_BASIS) == 0xBF9CF968u);
    {
        /* sorted distinct RAM offsets as little-endian u32: 0x4 and 0x10 */
        static const u8 le[8] = {4, 0, 0, 0, 0x10, 0, 0, 0};
        u32 addrs[3] = {A(0x10), A(0x4), A(0x4)};
        u32 high[2] = {A(0x100010), A(0x4)};
        static const u8 le2[8] = {4, 0, 0, 0, 0x10, 0, 0x10, 0};

        CHECK(pc_walk_checksum(addrs, 3) == pc_fnv1a32(le, 8, PC_FNV_BASIS));
        CHECK(pc_walk_checksum(high, 2) == pc_fnv1a32(le2, 8, PC_FNV_BASIS));
        CHECK(pc_walk_checksum(addrs, 0) == PC_FNV_BASIS);
    }
}

static void test_kinds(void) {
    char name[16];

    CHECK(pc_data_kind_of("..\\MAP\\DATA\\ST05_MAP.IDX", name, sizeof(name)) == PC_KIND_IDX && strcmp(name, "IDX") == 0);
    CHECK(pc_data_kind_of("..\\progbin\\r3_sup.bin", name, sizeof(name)) == PC_KIND_BIN && strcmp(name, "BIN") == 0);
    CHECK(pc_data_kind_of("..\\SCR\\DATA\\X.hd2", name, sizeof(name)) == PC_KIND_HD2 && strcmp(name, "HD2") == 0);
    CHECK(pc_data_kind_of("..\\OBJ\\X.TIM", name, sizeof(name)) == PC_KIND_OTHER && strcmp(name, "TIM") == 0);
    CHECK(pc_data_kind_of("noext", name, sizeof(name)) == PC_KIND_OTHER && strcmp(name, "NONE") == 0);
    CHECK(pc_data_kind_of("a.b\\noext", name, sizeof(name)) == PC_KIND_OTHER && strcmp(name, "NONE") == 0);
    CHECK(pc_data_kind_of("dir/.hidden", name, sizeof(name)) == PC_KIND_OTHER && strcmp(name, "NONE") == 0);
    CHECK(pc_data_kind_of("trailing.", name, sizeof(name)) == PC_KIND_OTHER && strcmp(name, "NONE") == 0);
}

static void test_base_archive(void) {
    Run r;
    PcSha1 sha;
    uint8_t digest[20];
    char hex[41];

    reset_words();
    build_and_walk(&r);
    CHECK(r.archive.n_chunks == 6 && r.archive.n_chain == 8 && r.archive.n_overlaps == 0);
    /* the chain index counts every chunk (the type-9 chunk is index 6, the sentinel 7); offsets step by sectors */
    CHECK(r.archive.chunks[0].index == 0 && r.archive.chunks[0].offset == 0);
    CHECK(r.archive.chunks[1].index == 1 && r.archive.chunks[1].offset == 2 * PC_DATA_SECTOR);
    CHECK(r.archive.chunks[5].index == 5 && r.archive.chunks[5].base == PBD_BASE && r.archive.chunks[5].size == 16);
    /* loaded verbatim: the true size, the load address; the hash is that of the bytes read */
    CHECK(memcmp(ps1_to_host(STG_BASE), w_stg, sizeof(w_stg)) == 0);
    CHECK(memcmp(ps1_to_host(EBD_BASE), w_ebd, sizeof(w_ebd)) == 0);
    pc_sha1_init(&sha);
    pc_sha1_update(&sha, w_pbd, sizeof(w_pbd));
    pc_sha1_final(&sha, digest);
    pc_sha1_hex(digest, hex);
    CHECK(strcmp(r.archive.chunks[5].sha1, hex) == 0);
    /* nothing but the chunks was written: the word after the PBD chunk and the type-9 chunk's load address are zero */
    CHECK(*PS1_P(const u32, PBD_BASE + 16) == 0 && *PS1_P(const u32, A(0)) == 0);

    CHECK(r.n_lines == 6);
    CHECK(has_line(&r, "X.BIN IDX@8015C000 idx-rec=1 stg-node=1 stg-sublist=1 nodes=3 fnv1a32=0x230BB344"));
    CHECK(has_line(&r, "X.BIN EBD@8016C000 ebd-leaf=1 ebd-ptrtab=1 ebd-rec=1 nodes=3 fnv1a32=0x5ADDEFDF"));
    CHECK(has_line(&r, "X.BIN HED@8013A000 hed-rec=1 stg-node=1 nodes=2 fnv1a32=0xAC968FAF"));
    CHECK(has_line(&r, "X.BIN STG@80194000 stg-node=2 stg-recarr=1 stg-sublist=1 nodes=4 fnv1a32=0xEC6FA935"));
    CHECK(has_line(&r, "X.BIN MDT@80164000 mdt-hdr=1 mdt-run=2 nodes=3 fnv1a32=0x4BAAE451"));
    CHECK(has_line(&r, "X.BIN PBD@800E0000 pbd-hdr=1 pbd-leaf=1 nodes=2 fnv1a32=0x5B14EAAD"));
    CHECK(r.findings.n == 0);
    CHECK(r.totals.walks == 6 && r.totals.nodes == 17 && r.totals.all_fnv1a32 == 0x69DE340Au);
    /* the walk-name order (the order of datawalk.py's WALKS) and the sorted node-type names */
    CHECK(strncmp(r.lines[0], "X.BIN IDX@", 10) == 0 && strncmp(r.lines[1], "X.BIN EBD@", 10) == 0 &&
          strncmp(r.lines[2], "X.BIN HED@", 10) == 0 && strncmp(r.lines[3], "X.BIN STG@", 10) == 0 &&
          strncmp(r.lines[4], "X.BIN MDT@", 10) == 0 && strncmp(r.lines[5], "X.BIN PBD@", 10) == 0);
    run_free(&r);
}

static void test_node_names_sorted(void) {
    int t;

    for (t = 1; t < PC_NODE_TYPES; t++) {
        CHECK(strcmp(pc_node_type_name((PcNodeType)(t - 1)), pc_node_type_name((PcNodeType)t)) < 0);
    }
    CHECK(strcmp(pc_walk_name(PC_WALK_IDX), "idx") == 0 && strcmp(pc_walk_name(PC_WALK_PBD), "pbd") == 0);
    {
        PcWalkKind k;

        CHECK(pc_walk_parse("hd2", &k) == 0 && k == PC_WALK_HD2);
        CHECK(pc_walk_parse("tim", &k) == -1 && pc_walk_parse("", &k) == -1);
    }
}

/* ---- the loader's stride rule and its loud failures ---- */
static void test_stride_rule(void) {
    Run r;
    static const u32 two[2] = {1, 2};

    /* type 1: one sector fewer than declared (3 declared: header + 1 payload); with the param word 0xFFFFFFFF, the declared
     * count (3: header + 2); types 4, 9 and 10: exactly one; the declared 7 sectors are not on the disc */
    alen = 0;
    raw_chunk(1, 0x100, 3, 5, "..\\A.TIM", NULL, 0, 1);
    raw_chunk(1, 0x100, 3, 0xFFFFFFFFu, "..\\B.TIM", NULL, 0, 2);
    raw_chunk(4, 0, 7, 0, "..\\C.CLT", NULL, 0, 0);
    raw_chunk(9, 0, 7, 0, "..\\D.TIM", NULL, 0, 0);
    raw_chunk(10, 0, 7, 0, "..\\E.TIM", NULL, 0, 0);
    raw_chunk(3, 0, 2, 0, "..\\F.DAT", NULL, 0, 1);
    data_chunk(IDX_BASE, "..\\MAP\\DATA\\X_MAP.IDX", two, 2);
    sentinel();
    CHECK(load_run(&r, arch, alen) == 0);
    CHECK(r.archive.n_chain == 8 && r.archive.n_chunks == 1);
    CHECK(r.archive.chunks[0].index == 6 && r.archive.chunks[0].offset == (2 + 3 + 1 + 1 + 1 + 2) * PC_DATA_SECTOR);
    run_free(&r);
}

static int load_fails(const char *needle) {
    Run r;
    int rc = load_run(&r, arch, alen);

    if (rc == 0) {
        run_free(&r);
        return 0;
    }
    if (strstr(r.err, needle) == NULL) {
        fprintf(stderr, "datatest.c: loader message \"%s\" lacks \"%s\"\n", r.err, needle);
        return 0;
    }
    CHECK(r.archive.chunks == NULL && r.archive.overlaps == NULL);   /* nothing left to free after a failure */
    return 1;
}

static void test_loader_failures(void) {
    static const u32 w[4] = {1, 2, 3, 4};
    u32 i;

    /* a header leaves the archive: truncated, and an archive without its sentinel */
    alen = 0;
    data_chunk(PBD_BASE, "..\\A.PBD", w, 4);
    CHECK(load_fails("truncated chunk header"));
    alen = 0x400;
    memset(arch, 0, alen);
    CHECK(load_fails("truncated chunk header"));
    /* a chunk whose declared sectors run past the archive */
    alen = 0;
    raw_chunk(0, 16, 5, PBD_BASE, "..\\A.PBD", w, 16, 1);
    sentinel();
    CHECK(load_fails("overruns the archive"));
    /* a path without a NUL in the header */
    alen = 0;
    raw_chunk(0, 16, 2, PBD_BASE, "..\\A.PBD", w, 16, 1);
    memset(arch + 0x40, 'A', PC_DATA_SECTOR - 0x40);
    sentinel();
    CHECK(load_fails("no NUL-terminated path"));
    /* a non-positive stride: type 1 declaring one sector (stride 0), type 3 declaring none */
    alen = 0;
    raw_chunk(1, 0, 1, 5, "..\\A.TIM", NULL, 0, 0);
    sentinel();
    CHECK(load_fails("non-positive stride"));
    alen = 0;
    raw_chunk(3, 0, 0, 0, "..\\A.DAT", NULL, 0, 0);
    sentinel();
    CHECK(load_fails("non-positive stride"));
    /* bytes after the sentinel */
    alen = 0;
    data_chunk(PBD_BASE, "..\\A.PBD", w, 4);
    sentinel();
    memset(arch + alen, 0, PC_DATA_SECTOR);
    alen += PC_DATA_SECTOR;
    CHECK(load_fails("unexplained bytes after the sentinel"));
    /* a size that exceeds the payload */
    alen = 0;
    raw_chunk(0, 0x900, 2, PBD_BASE, "..\\A.PBD", w, 16, 1);
    sentinel();
    CHECK(load_fails("exceeds its payload"));
    /* a load address outside the RAM image: KSEG1, below KSEG0, the last words of RAM with too large a size */
    {
        static const u32 bad[3] = {PS1_KSEG1_BASE + 0x1000, 0x1000, PS1_KSEG0_BASE + PS1_RAM_SIZE - 0x10};
        static const u32 sizes[3] = {16, 16, 0x20};

        for (i = 0; i < 3; i++) {
            alen = 0;
            raw_chunk(0, sizes[i], 2, bad[i], "..\\A.PBD", w, 16, 1);
            sentinel();
            CHECK(load_fails("does not fit the 2 MiB image"));
        }
    }
    /* a load address that is not word-aligned (the one rule datawalk.py does not have) */
    alen = 0;
    raw_chunk(0, 16, 2, PBD_BASE + 2, "..\\A.PBD", w, 16, 1);
    sentinel();
    CHECK(load_fails("not 4-aligned"));
    /* control: the last word of RAM is a valid place for a 4-byte chunk */
    {
        Run r;

        alen = 0;
        raw_chunk(0, 4, 2, PS1_KSEG0_BASE + PS1_RAM_SIZE - 4, "..\\A.PBD", w, 4, 1);
        sentinel();
        CHECK(load_run(&r, arch, alen) == 0);
        CHECK(*PS1_P(const u32, PS1_KSEG0_BASE + PS1_RAM_SIZE - 4) == 1);
        run_free(&r);
    }
}

static void test_small_chunk_does_not_overwrite_the_next(void) {
    static const u32 hd2[4] = {0x10, 0, 0, 0};
    static const u32 hed[4] = {0x20, 0, 0, 0};
    Run r;

    /* HD2 sits 0x100 below HED: a loader that copied the sector-rounded payload would zero the first HED words */
    alen = 0;
    data_chunk(HED_BASE, "..\\SCR\\DATA\\X.HED", hed, 4);
    data_chunk(HD2_BASE, "..\\SCR\\DATA\\X.HD2", hd2, 4);
    sentinel();
    CHECK(load_run(&r, arch, alen) == 0);
    CHECK(*PS1_P(const u32, HED_BASE) == 0x20 && *PS1_P(const u32, HD2_BASE) == 0x10);
    CHECK(r.archive.n_overlaps == 0);
    run_free(&r);
    /* the other order: HED first, then HD2 (the later chunk's rounded payload would cover HED's start) */
    alen = 0;
    data_chunk(HD2_BASE, "..\\SCR\\DATA\\X.HD2", hd2, 4);
    data_chunk(HED_BASE, "..\\SCR\\DATA\\X.HED", hed, 4);
    sentinel();
    CHECK(load_run(&r, arch, alen) == 0);
    CHECK(*PS1_P(const u32, HED_BASE) == 0x20);
    run_free(&r);
}

static void test_overlap_is_recorded_and_reported(void) {
    Run r;

    reset_words();
    overlap_extra = 1;
    build_and_walk(&r);
    CHECK(r.archive.n_overlaps == 1 && r.archive.overlaps[0].first == 5 && r.archive.overlaps[0].second == 7);
    CHECK(has_finding(&r, "X.BIN: type-0 chunks 5 and 7 overlap in RAM"));
    run_free(&r);
}

/* ---- the walks on patched words: each finding is a rule of the decoders (texts as datawalk.py prints them) ---- */
static void test_idx_findings(void) {
    Run r;

    reset_words();
    w_idx[5] = STG_BASE + 0x34;      /* off the node grid */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN IDX@8015C000: record 1: pointer 0x80194034 is not on the STG node grid"));
    CHECK(has_line(&r, "X.BIN IDX@8015C000 idx-rec=1 nodes=1 fnv1a32=0x57D38CC4"));
    run_free(&r);

    reset_words();
    w_idx[5] = STG_BASE + 0x60;      /* on the grid of the second node's end: node index 2 of 2 */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN IDX@8015C000: record 1: pointer 0x80194060 is not on the STG node grid"));
    run_free(&r);

    reset_words();
    w_idx[5] = A(0x80000);           /* in no STG chunk */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN IDX@8015C000: record 1: pointer 0x80080000 is not in an STG chunk"));
    CHECK(has_line(&r, "X.BIN IDX@8015C000  nodes=0 fnv1a32=0x811C9DC5"));
    run_free(&r);
}

static void test_stg_findings(void) {
    Run r;

    reset_words();
    w_stg[24] = 0x00001F01;          /* a sublist that claims 31 pairs: it runs past the chunk */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN STG@80194000: sublist 0x80194060 runs past the chunk"));
    /* the IDX walk reaches the STG chunk's findings and does not follow the untiled sublist */
    CHECK(has_finding(&r, "X.BIN IDX@8015C000: record 1: sublist 0x80194060 of node 0x80194030 is not a tiled sublist of the STG chunk"));
    run_free(&r);

    reset_words();
    w_stg[13] = STG_BASE + 0x82;     /* pA unaligned */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN STG@80194000: node 1: pointer 0x80194082 is unaligned or leaves the chunk"));
    run_free(&r);

    reset_words();
    w_stg[13] = STG_BASE + 0x64;     /* pA before the end of the sublists (0x70) */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN STG@80194000: pointer 0x80194064 at 0x80194034 lies before the end of the sublists"));
    run_free(&r);

    reset_words();
    w_stg[27] = PACKED(0x08, STG_BASE + 0x7C);   /* a packed pointer off the 8-byte step of the region */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN STG@80194000: packed pointer 0x0819407C at 0x8019406C is outside the pair-target region or off "
                          "its 8-byte step"));
    run_free(&r);

    reset_words();
    w_stg[2] = w_stg[1] = 0;
    w_stg[6] = w_stg[7] = w_stg[8] = w_stg[9] = w_stg[10] = w_stg[11] = 0;   /* node 0 names no sublist */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN STG@80194000: node 0 has no sublist pointer"));
    /* with no node count the IDX record is not on any grid */
    CHECK(has_finding(&r, "X.BIN IDX@8015C000: record 1: pointer 0x80194030 is not on the STG node grid"));
    CHECK(has_finding(&r, "X.BIN HED@8013A000: record 0: pointer 0x80194030 is not on the STG node grid"));
    run_free(&r);
}

static void test_hed_mdt_findings(void) {
    Run r;

    reset_words();
    w_hed[0] = NODE1_KEY + 1;        /* a key the node does not carry */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN HED@8013A000: record 0: key 0x800B0043 differs from the key 0x800B0042 of node 0x80194030"));
    run_free(&r);

    reset_words();
    w_hed[1] = STG_BASE;             /* node 0 is the root: never a record's target */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN HED@8013A000: record 0: pointer 0x80194000 is not on the STG node grid"));
    run_free(&r);

    reset_words();
    w_hed[3] = 1;                    /* the second record is {0, 1}: not the terminator */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN HED@8013A000: record 1: pointer 0x00000001 is not in an STG chunk"));
    CHECK(has_finding(&r, "X.BIN HED@8013A000: no {0,0} terminator"));
    run_free(&r);

    reset_words();
    n_hed = 2;                       /* no room for the terminator */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN HED@8013A000: no {0,0} terminator"));
    run_free(&r);

    reset_words();
    w_mdt[2] = MDT_BASE + 16;        /* the first run lies before the end of the header */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN MDT@80164000: entry 0: pointer 0x80164010 is outside the cell data"));
    run_free(&r);

    reset_words();
    w_mdt[2] = MDT_BASE + 24;        /* in the cell data, but not the end of the header */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN MDT@80164000: entry 0: pointer 0x80164018 is not the end of the header"));
    CHECK(has_line(&r, "X.BIN MDT@80164000 mdt-hdr=1 mdt-run=2 nodes=3 fnv1a32=0xE665CB9D"));
    run_free(&r);

    reset_words();
    w_mdt[0] = 100;                  /* more entries than the chunk holds */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN MDT@80164000: count 100 overruns the chunk"));
    CHECK(has_line(&r, "X.BIN MDT@80164000 mdt-hdr=1 nodes=1 fnv1a32=0x19657993"));
    run_free(&r);

    /* a valid 4-byte MDT with count 0 at the top of the image: no entry, so nothing past the image is translated */
    {
        static const u32 top[1] = {0};

        alen = 0;
        data_chunk(A(0x1FFFFC), "..\\MAP\\DATA\\TOP.MDT", top, 1);
        sentinel();
        dump_archive();
        CHECK(load_run(&r, arch, alen) == 0);
        walk_all(&r);
        CHECK(r.findings.n == 0);
        CHECK(has_line(&r, "X.BIN MDT@801FFFFC mdt-hdr=1 nodes=1 fnv1a32=0x403778CB"));
        run_free(&r);
    }
}

static void test_ebd_pbd(void) {
    Run r;

    /* a cycle: the second node points back at the first. The closure terminates, the first becomes a pointer table and
     * the second a mixed node (a pointer and a constant) */
    reset_words();
    w_ebd[7] = EBD_BASE + 20;
    build_and_walk(&r);
    CHECK(has_line(&r, "X.BIN EBD@8016C000 ebd-mixed=1 ebd-ptrtab=1 ebd-rec=1 nodes=3 fnv1a32=0x5ADDEFDF"));
    CHECK(r.findings.n == 0);
    run_free(&r);

    reset_words();
    w_ebd[0] = 100;                  /* a count that overruns the chunk */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN EBD@8016C000: count 100 overruns the chunk"));
    CHECK(has_line(&r, "X.BIN EBD@8016C000  nodes=0 fnv1a32=0x811C9DC5"));
    run_free(&r);

    reset_words();
    w_ebd[2] = 0;                    /* p0 null */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN EBD@8016C000: record 0: p0 is null"));
    run_free(&r);

    reset_words();
    w_ebd[1] = 0x100000E0;           /* a head with a non-zero top byte */
    w_ebd[3] = EBD_BASE + 28;        /* and a second slot on a one-slot kind */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN EBD@8016C000: record 0: head 0x100000E0 has a non-zero top byte"));
    CHECK(has_finding(&r, "X.BIN EBD@8016C000: record 0: kind 224 has a pointer in slot 1"));
    run_free(&r);

    reset_words();
    w_ebd[3] = EBD_BASE + 2;         /* a slot that is not 4-aligned: outside the body */
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN EBD@8016C000: record 0 slot 1: pointer 0x8016C002 is outside the body"));
    run_free(&r);

    reset_words();
    w_ebd[1] = 0x20;                 /* a kind that may fill p1; the lowest slot is not the end of the header */
    w_ebd[2] = EBD_BASE + 28;
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN EBD@8016C000: the lowest slot 0x8016C01C is not the end of the header"));
    run_free(&r);

    reset_words();
    w_pbd[0] = 1;                    /* no in-chunk pointer */
    w_pbd[1] = 0;
    build_and_walk(&r);
    CHECK(has_finding(&r, "X.BIN PBD@800E0000: no in-chunk pointer"));
    run_free(&r);
}

int main(int argc, char **argv) {
    if (argc > 2) {
        fprintf(stderr, "usage: pc_datatest [DUMPDIR]\n");
        return 2;
    }
    dump_dir = argc == 2 ? argv[1] : NULL;
    ps1_set_fatal_hook(on_fatal);
    test_checksum_and_vectors();
    test_kinds();
    test_node_names_sorted();
    test_base_archive();
    test_stride_rule();
    test_loader_failures();
    test_small_chunk_does_not_overwrite_the_next();
    test_overlap_is_recorded_and_reported();
    test_idx_findings();
    test_stg_findings();
    test_hed_mdt_findings();
    test_ebd_pbd();
    if (n_failed != 0) {
        printf("pc-datatest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-datatest: PASS (%d checks)\n", n_checks);
    return 0;
}
