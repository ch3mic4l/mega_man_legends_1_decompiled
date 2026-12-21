/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements and expected values derived by hand from the asm. */
/* Equivalence test of `Moji_draw_D6_text_request` (MATCHING since m7-swfix22; src/main/collide_moji_hud.c, 144 bytes, a message window's text-request draw command, m7-userpath32): one MojiSlot (include/mojislot.h) whose draw
 * position (+0x14) points at the 3-byte command [code, slot number, entry]. The asm is Moji_draw_D6_text_request.s of the matching build's split, in the order of its accesses (b = the slot):
 *
 *   - if the word +0x44 is nonzero: pos = the word +0x14; the byte +0x71 (unsigned); entry = (pos[2] + that) & 0xFF; num = pos[1]; text = the word +0x44;
 *     else: pos = the word +0x14; the byte +0x71 as a SIGNED byte; num = pos[1]; text = the word Moji_script_table[pos[2] + that] (a 32-bit word table, the index may be negative or above 255); entry = 0xFF;
 *   - Moji_start_slot_message(num, text, entry), the text starter: num the unsigned byte, text and entry as computed;
 *   - then the word +0x14 is read AGAIN (the call may have moved it) and stored + 3.
 *
 * Moji_start_slot_message is the **recording double** here (wraps.c: a FUNCTEST_DOUBLES entry, the generic hook ft_gen_hook with the kind FTG_5382C): it logs (num, text, entry), takes a snapshot of the whole
 * RAM and scratchpad (model run) or compares with it (C run) so that a store before the call or a different argument is seen, and **changes what the asm reads afterwards**: it moves the slot's
 * +0x14 word to a scripted value (a C that kept the draw position over the call would store the old position + 3).
 *
 * Expectations: (1) the literal rows `rows`: the whole RAM and scratchpad after the call = the entry image plus the row's one store (the draw position), the call log literal, and the far-store
 * controls (RAM +0x1F0010, scratchpad +0x1F00) rejected; (2) `model()` against the C on seeded random cases (both branches, every entry byte, the signed byte +0x71 from -128 to 127, a text
 * table index from -128 to 382, a hook that moves or keeps the draw position): images, call logs and the images at the call equal; (3) the flawed models F_* (each reads or tests the way a careless reading of the asm
 * would), each differing from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "memmap.h"
#include "mojislot.h"
#include "wraps.h"

/* the function is the handler at D_8008AE1C of the draw table: the one handler type MojiDrawFn */
_Static_assert(FT_SAME_TYPE(Moji_draw_D6_text_request, MojiDrawFn), "Moji_draw_D6_text_request vs MojiDrawFn");

#define OFF_CACC 0x0008CACCu /* Moji_script_table */
#define ROW_SLOT 0x00130000u
#define ROW_CMD 0x00140000u

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_NUM_SIGNED,    /* num as a signed byte */
    F_NUM_FROM_2,    /* num = pos[2] */
    F_B71_SIGNED_A,  /* the first branch adds the signed byte (the mask hides it: equal, not counted) */
    F_B71_UNSIGNED,  /* the second branch adds the unsigned byte */
    F_NO_MASK,       /* entry not masked to a byte */
    F_ENTRY_RAW,     /* entry = pos[2] */
    F_ENTRY_FE,      /* second branch entry 0xFE */
    F_TEXT_SELF,     /* second branch: text = the index (no table) */
    F_TEXT_NO_B71,   /* second branch: index = pos[2] */
    F_TEXT_BYTE1,    /* second branch: index from pos[1] */
    F_TEST_INV,      /* branches swapped */
    F_TEST_EQ,       /* +0x44 == 1 as the test */
    F_W44_TEXT_ADD,  /* first branch: text = +0x44 + 1 */
    F_ADV2,          /* draw += 2 */
    F_ADV4,          /* draw += 4 */
    F_ADV_STALE,     /* draw = the position before the call + 3 */
    F_ADV_NONE,      /* draw not stored */
    F_STORE_EARLY,   /* draw stored before the call */
    F_IDX_U8,        /* the index masked to a byte */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u32 slot, cmd;       /* RAM offsets (cmd = the command's address) */
    u32 w44;             /* the +0x44 word */
    u32 b71;             /* the byte +0x71 */
    u32 c1, c2;          /* the command bytes [1], [2] */
    int hook_move;       /* the double moves the +0x14 word to hook_to */
    u32 hook_to;         /* a PS1 address */
    int idx_set;         /* the table word at the index is set to idx_val (else the pattern's) */
    u32 idx_val;
} Case;

typedef struct {
    unsigned n;
    s32 num[2];
    u32 text[2];
    s32 entry[2];
} Log;

static Log lg;
static Case cur;
static int snapmode; /* 0 none, 1 save the image at the call, 2 compare with it */
static unsigned entry_bad, n_entry_checks;
static FmImg im_base, im_entry, im_c, im_m, im_want, im_call, im_now, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static unsigned st_w44, st_idx_neg, st_idx_big, st_move, st_big_num;

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void w32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static long long hook(int kind, long long a, long long b, long long c) {
    (void)kind;
    if (lg.n < 2) {
        lg.num[lg.n] = (s32)a;
        lg.text[lg.n] = (u32)b;
        lg.entry[lg.n] = (s32)c;
    }
    lg.n++;
    if (snapmode == 1) {
        fm_save(&im_call);
    } else if (snapmode == 2) {
        fm_save(&im_now);
        n_entry_checks++;
        if (!fm_equal(&im_now, &im_call)) {
            if (entry_bad == 0)
                (void)fm_cmp("Moji_draw_D6_text_request", "the image at the call", &im_call, &im_now);
            entry_bad++;
        }
    }
    if (cur.hook_move)
        w32(cur.slot + 0x14, cur.hook_to);
    return 0;
}

/* the model: the asm in its order of access, on the RAM image */
static void model(void) {
    u32 s = cur.slot, w44 = rd32(s + 0x44), pos, text, num, entry, draw;
    int first = FL(F_TEST_INV) ? w44 == 0 : FL(F_TEST_EQ) ? w44 == 1 : w44 != 0;

    pos = rd32(s + 0x14) & 0x1FFFFFu;
    if (first) {
        u32 b71 = FL(F_B71_SIGNED_A) ? (u32)(s32)(s8)ps1ram[s + 0x71] : (u32)ps1ram[s + 0x71];

        entry = FL(F_ENTRY_RAW) ? ps1ram[pos + 2] : (ps1ram[pos + 2] + b71);
        if (!FL(F_NO_MASK))
            entry &= 0xFF;
        num = FL(F_NUM_FROM_2) ? ps1ram[pos + 2] : ps1ram[pos + 1];
        text = FL(F_W44_TEXT_ADD) ? w44 + 1 : w44;
    } else {
        s32 b71 = FL(F_B71_UNSIGNED) ? (s32)ps1ram[s + 0x71] : (s32)(s8)ps1ram[s + 0x71];
        s32 idx = (s32)(FL(F_TEXT_BYTE1) ? ps1ram[pos + 1] : ps1ram[pos + 2]) + (FL(F_TEXT_NO_B71) ? 0 : b71);

        if (FL(F_IDX_U8))
            idx &= 0xFF;
        num = FL(F_NUM_FROM_2) ? ps1ram[pos + 2] : ps1ram[pos + 1];
        text = FL(F_TEXT_SELF) ? (u32)idx : rd32(OFF_CACC + 4u * (u32)idx);
        entry = FL(F_ENTRY_FE) ? 0xFE : 0xFF;
    }
    if (FL(F_NUM_SIGNED))
        num = (u32)(s32)(s8)num;
    if (FL(F_STORE_EARLY))
        w32(s + 0x14, rd32(s + 0x14) + 3);
    (void)hook(0, (long long)(s32)num, (long long)text, (long long)(s32)entry);
    draw = rd32(s + 0x14);
    if (FL(F_ADV_STALE))
        draw = PS1(pos);
    if (FL(F_STORE_EARLY))
        return;
    if (!FL(F_ADV_NONE))
        w32(s + 0x14, draw + (FL(F_ADV2) ? 2 : FL(F_ADV4) ? 4 : 3));
}

static void setup(const Case *c) {
    fm_load(&im_base);
    cur = *c;
    w32(c->slot + 0x14, PS1(c->cmd));
    w32(c->slot + 0x44, c->w44);
    ps1ram[c->slot + 0x71] = (u8)c->b71;
    ps1ram[c->cmd + 1] = (u8)c->c1;
    ps1ram[c->cmd + 2] = (u8)c->c2;
}

static int same_log(const Log *a, const Log *b) {
    return memcmp(a, b, sizeof(Log)) == 0;
}

typedef struct {
    const char *name;
    Case c;
    u32 table_idx, table_val;     /* a table word the row sets (0: none) */
    Log want;
    u32 draw_end;                 /* the +0x14 word at the end (a PS1 address) */
} Row;

static const Row rows[] = {
    {"+0x44 set: that text, the entry plus the byte", {ROW_SLOT, ROW_CMD, PS1(0x00101234u), 0x05, 3, 0x10, 0, 0, 0, 0}, 0, 0, {1, {3}, {PS1(0x00101234u)}, {0x15}}, PS1(ROW_CMD + 3)},
    {"+0x44 set: the entry wraps at 0x100", {ROW_SLOT, ROW_CMD, PS1(0x00101234u), 0xFB, 7, 0xFE, 0, 0, 0, 0}, 0, 0, {1, {7}, {PS1(0x00101234u)}, {0xF9}}, PS1(ROW_CMD + 3)},
    {"+0x44 clear: the table word, entry 0xFF", {ROW_SLOT, ROW_CMD, 0, 0x03, 2, 4, 0, 0, 0, 0}, 7, PS1(0x00100200u), {1, {2}, {PS1(0x00100200u)}, {0xFF}}, PS1(ROW_CMD + 3)},
    {"+0x44 clear: the signed byte is negative", {ROW_SLOT, ROW_CMD, 0, 0xFE, 2, 4, 0, 0, 0, 0}, 2, PS1(0x00100300u), {1, {2}, {PS1(0x00100300u)}, {0xFF}}, PS1(ROW_CMD + 3)},
    {"+0x44 clear: an index above 255", {ROW_SLOT, ROW_CMD, 0, 0x7F, 4, 0xFF, 0, 0, 0, 0}, 382, PS1(0x00100400u), {1, {4}, {PS1(0x00100400u)}, {0xFF}}, PS1(ROW_CMD + 3)},
    {"the slot byte 0xFF is passed as 255", {ROW_SLOT, ROW_CMD, PS1(0x00101234u), 0, 0xFF, 1, 0, 0, 0, 0}, 0, 0, {1, {255}, {PS1(0x00101234u)}, {1}}, PS1(ROW_CMD + 3)},
    {"the call moves the draw position: the new one + 3", {ROW_SLOT, ROW_CMD, PS1(0x00101234u), 0, 1, 1, 1, PS1(0x00150000u), 0, 0}, 0, 0, {1, {1}, {PS1(0x00101234u)}, {1}}, PS1(0x00150003u)},
};

static void put32(FmImg *im, u32 off, u32 v) {
    memcpy(im->ram + off, &v, 4);
}

static int row_run(const Row *r, unsigned idx) {
    Case c = r->c;
    int ok;

    setup(&c);
    if (r->table_val != 0) {
        u32 at = OFF_CACC + 4u * r->table_idx;

        w32(at, r->table_val);
    }
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    entry_bad = 0;
    snapmode = 1;
    model();
    snapmode = 0;
    fm_save(&im_m);
    Log log_m = lg;
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    Moji_draw_D6_text_request(PS1_P(MojiSlot, PS1(c.slot)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    put32(&im_want, c.slot + 0x14, r->draw_end);
    if (c.hook_move)
        put32(&im_want, c.slot + 0x14, r->draw_end);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && same_log(&lg, &r->want) && same_log(&log_m, &r->want) && entry_bad == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Moji_draw_D6_text_request: row %u (%s) failed (calls %u: num %d text 0x%X entry 0x%X)\n", idx + 1, r->name, lg.n, lg.num[0], lg.text[0], lg.entry[0]);
    }
    FT_CHECK(ok);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    return ok;
}

/* ---- the random cases ---- */
static void gen_case(Case *c) {
    memset(c, 0, sizeof(*c));
    c->slot = 0x2000u + (rng() % (0x1E0000u / 4)) * 4;
    c->cmd = 0x2000u + (rng() % (0x1E0000u - 8));
    if (c->cmd + 4 > c->slot && c->cmd < c->slot + 0xC4)
        c->cmd += 0x400;
    if (c->slot + 0xC4 > OFF_CACC && c->slot < OFF_CACC + 4 * 400)
        c->slot += 0x800;
    if (c->cmd + 4 > OFF_CACC - 4 * 128 && c->cmd < OFF_CACC + 4 * 400)
        c->cmd += 0x800;
    c->w44 = rng() % 2 ? 0 : (rng() % 4 == 0 ? 1u : PS1(rng() & 0x1FFFFCu));
    c->b71 = rng() % 3 == 0 ? (rng() % 2 ? 0xFFu : 0x80u) : rng() & 0xFF;
    c->c1 = rng() % 4 == 0 ? (rng() % 2 ? 0xFFu : 0x80u) : rng() % 8;
    c->c2 = rng() & 0xFF;
    if (rng() % 3 == 0) {
        /* a table index above 255 (a large entry byte, a positive offset) or below 0 (a small one, a negative offset) */
        if (rng() % 2) {
            c->c2 = 0x80 + rng() % 0x80;
            c->b71 = 0x40 + rng() % 0x40;
        } else {
            c->c2 = rng() % 0x40;
            c->b71 = 0x80 + rng() % 0x80;
        }
    }
    c->hook_move = rng() % 2;
    c->hook_to = PS1(0x2000u + (rng() % 0x1E0000u));
}

static void run_case(void) {
    Case c;
    Log log_m;
    int ok, f;
    long idx;

    gen_case(&c);
    setup(&c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    snapmode = 1;
    model();
    snapmode = 0;
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    Moji_draw_D6_text_request(PS1_P(MojiSlot, PS1(c.slot)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    ok = fm_equal(&im_c, &im_m) && same_log(&lg, &log_m) && lg.n == 1;
    if (!ok) {
        fprintf(stderr, "Moji_draw_D6_text_request: random case %u (w44 0x%X b71 0x%X c1 0x%X c2 0x%X): the C and the model differ (calls %u/%u)\n", n_cases, c.w44, c.b71, c.c1, c.c2, lg.n, log_m.n);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    st_w44 += c.w44 != 0;
    st_move += c.hook_move;
    st_big_num += c.c1 >= 0x80;
    idx = (long)c.c2 + (long)(s8)c.b71;
    if (c.w44 == 0) {
        st_idx_neg += idx < 0;
        st_idx_big += idx > 255;
    }
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        Log log_f;
        int diff;

        fm_load(&im_entry);
        memset(&lg, 0, sizeof(lg));
        flaw = f;
        snapmode = 0;
        model();
        flaw = F_NONE;
        log_f = lg;
        diff = !same_log(&log_f, &log_m) || memcmp(ps1ram + c.slot, im_c.ram + c.slot, 0xC4) != 0;
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Moji_draw_D6_text_request(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x564C8u);
    for (i = 0; i < 3000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "800564C8 counts: cases %u w44 %u move %u big_num %u idx_neg %u idx_big %u entry checks %u\n", n_cases, st_w44, st_move, st_big_num, st_idx_neg, st_idx_big, n_entry_checks);
    FT_CHECK(n_bad == 0 && entry_bad == 0);
    FT_CHECK(st_w44 > 1000 && st_move > 1000 && st_big_num > 300 && st_idx_neg > 300 && st_idx_big > 200);
    FT_CHECK(n_far > 100 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (f == F_B71_SIGNED_A)
            continue; /* equal by construction: the entry is masked to a byte */
        if (rej[f] < 3)
            fprintf(stderr, "Moji_draw_D6_text_request: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_draw_D6_text_request: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
