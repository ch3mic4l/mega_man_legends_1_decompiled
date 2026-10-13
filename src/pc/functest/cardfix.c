/* The memory-card layer fixture and the model layer (cardfix.h). The model is the card functions of src/main/game_80064060.c as the asm runs
 * them (Card_wait_sw_event/Card_wait_hw_event the waits, Card_flush_sw_events/Card_flush_hw_events the flushes, func_80064A7C ready, Card_probe present?,
 * func_80064C08 free blocks, Card_file_write save, Card_file_read load, Card_format format), written again here as a client of the BIOS calls:
 * ready follows the asm's basic blocks (labels = the asm's branch targets) and not the C's loop; the others follow their call order. */
#include "cardfix.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "functest.h"
#include "memmap.h"
#include "psyq/libapi.h"
#include "psyq/libcard.h"
#include "psyq/libetc.h"
#include "ps1ptr.h"

#include "clock.h"
#include "kernel.h"
#include "pc_card.h"
#include "runtime.h"

/* the game's data words and tables */
extern s32 D_80098708, D_8009870C, D_80098710, D_80098714, D_80098718, D_8009871C, D_80098720, D_80098724;
extern u32 D_8008FA5C[];
extern u8 D_8008F9BC[], D_8008FA3C[], D_8009808C[], D_80098094[];

void Card_init(void);
s32 func_80064A7C(s32 slot);
s32 Card_probe(s32 slot);
s32 func_80064C08(s32 slot);
s32 Card_file_write(s32 slot, const char *name, void *buf, s32 n);
s32 Card_file_read(s32 slot, const char *name, void *buf, s32 n);
s32 Card_format(s32 slot);

CfRec cf_rec[CF_MAXREC];
int cf_nrec;
uint8_t cf_img0[MCD_SIZE], cf_img1[MCD_SIZE];
unsigned cf_wrong;
unsigned cf_cov[CF_COV_N];
static int hang;
static uint64_t clock0;                  /* the clock when the world was made: pc_clock_reset does not bring the tick count to zero */

static const uint32_t spec_of[4] = {CM_SPEC_IOE, CM_SPEC_ERROR, CM_SPEC_NEW, CM_SPEC_TIMEOUT};
static int fault_to[8], dup_to[8];

int32_t cf_handle(int ev) {
    switch (ev) {
    case 0: return D_80098708;
    case 1: return D_8009870C;
    case 2: return D_80098714;
    case 3: return D_80098710;
    case 4: return D_80098718;
    case 5: return D_8009871C;
    case 6: return D_80098724;
    default: return D_80098720;
    }
}

static void log_rec(int kind, uint32_t cls, uint32_t spec) {
    FT_CHECK(cf_nrec < CF_MAXREC);
    if (cf_nrec < CF_MAXREC) {
        cf_rec[cf_nrec].kind = kind;
        cf_rec[cf_nrec].cls = cls;
        cf_rec[cf_nrec].spec = spec;
        cf_nrec++;
    }
}

static void s_deliver(uint32_t cls, uint32_t spec) {
    int i, ev = -1;

    for (i = 0; i < 4; i++) {
        if (spec == spec_of[i]) {
            ev = i + (cls == CM_CLASS_HW ? 4 : 0);
        }
    }
    if (ev >= 0 && fault_to[ev] >= 0) {
        spec = spec_of[fault_to[ev] & 3];
    }
    log_rec(0, cls, spec);
    DeliverEvent(cls, spec);
    if (ev >= 0 && dup_to[ev] >= 0) {            /* a second event of the same class delivered along with it: the waits' order shows */
        spec = spec_of[dup_to[ev] & 3];
        log_rec(0, cls, spec);
        DeliverEvent(cls, spec);
    }
}

static void s_vector(uint32_t cls, uint32_t spec) {
    log_rec(1, cls, spec);
    UnDeliverEvent(cls, spec);
}

static void s_internal(uint32_t cls, uint32_t spec) {
    log_rec(2, cls, spec);
    pc_kernel_undeliver_internal(cls, spec);
}

static const CardSink rec_sink = {s_deliver, s_vector, s_internal};

void cf_fault_clear(void) {
    int i;

    for (i = 0; i < 8; i++) {
        fault_to[i] = -1;
        dup_to[i] = -1;
    }
}

void cf_fault_dup(int from_ev, int extra_ev) {
    dup_to[from_ev] = extra_ev;
}

void cf_fault_set(int from_ev, int to_ev) {
    fault_to[from_ev] = to_ev;
}

unsigned cf_drain(void) {
    unsigned i, m = 0;

    for (i = 0; i < 8; i++) {
        if (TestEvent(cf_handle((int)i))) {
            m |= 1u << i;
        }
    }
    return m;
}

void cf_set_ready(unsigned mask) {
    unsigned i;

    cf_drain();
    for (i = 0; i < 8; i++) {
        if (mask & (1u << i)) {
            DeliverEvent(i < 4 ? CM_CLASS_SW : CM_CLASS_HW, spec_of[i & 3]);
        }
    }
    cf_nrec = 0;
}

/* the game's data the card layer reads, in ps1ram: the device prefixes behind the table D_8008FA5C (PS1 addresses), the two search patterns in
 * .sdata (7 bytes each: a word, a halfword, a byte), the icon and the palette of the save header */
#define PREFIX_OFF 0x1F8000u

static void put_game_data(void) {
    unsigned i;

    memcpy(ps1ram + PREFIX_OFF, "bu00:", 6);
    memcpy(ps1ram + PREFIX_OFF + 8, "bu10:", 6);
    D_8008FA5C[0] = PS1_KSEG0_BASE + PREFIX_OFF;
    D_8008FA5C[1] = PS1_KSEG0_BASE + PREFIX_OFF + 8;
    memcpy(D_8009808C, "bu00:*", 7);
    memcpy(D_80098094, "bu10:*", 7);
    for (i = 0; i < 0x80; i++) {
        D_8008F9BC[i] = (u8)(i * 5 + 3);
    }
    for (i = 0; i < 0x20; i++) {
        D_8008FA3C[i] = (u8)(0xA0 + i * 3);
    }
}

void cf_world(int slot0, int slot1) {
    memset(ps1ram, 0, PS1_RAM_SIZE);
    pc_kernel_init();
    pc_clock_reset();
    pc_card_reset();
    pc_card_set_sink(&rec_sink);
    cf_fault_clear();
    if (slot0) {
        mcd_make_fresh(cf_img0);
        pc_card_attach(0, cf_img0);
    }
    if (slot1) {
        mcd_make_fresh(cf_img1);
        pc_card_attach(1, cf_img1);
    }
    put_game_data();
    clock0 = pc_clock_now();
    Card_init();
    cf_nrec = 0;
}

/* ---- the observation ---------------------------------------------------------------------------------------------------------------- */

void cf_obs_init(CfObs *o) {
    memset(o, 0, sizeof(*o));
    o->ram = malloc(PS1_RAM_SIZE);
    FT_CHECK(o->ram != NULL);
}

void cf_obs_free(CfObs *o) {
    free(o->ram);
    o->ram = NULL;
}

void cf_note(CfObs *o, int64_t v) {
    FT_CHECK(o->n < 512);
    if (o->n < 512) {
        o->clk[o->n] = pc_clock_now() - clock0;
        o->v[o->n++] = v;
    }
}

void cf_capture(CfObs *o) {
    const CardModel *m = pc_card_model();
    int i;

    o->drain = cf_drain();
    memcpy(o->rec, cf_rec, sizeof(CfRec) * (size_t)cf_nrec);
    o->nrec = cf_nrec;
    o->clock = pc_clock_now() - clock0;
    o->vblanks = pc_clock_vblanks();
    for (i = 0; i < 2; i++) {
        o->changed[i] = m->slot[i].changed;
        o->gen[i] = (int)m->slot[i].generation;
        o->frame0[i] = m->slot[i].frame0_written;
    }
    o->pending = m->pending;
    o->init_calls = (int)m->init_calls;
    for (i = 0; i < 2; i++) {
        o->present[i] = m->slot[i].img != NULL;
    }
    for (i = 0; i < (int)CARD_FDS; i++) {
        o->fd[i].used = m->fd[i].used;
        o->fd[i].slot = m->fd[i].slot;
        o->fd[i].first_block = m->fd[i].first_block;
        o->fd[i].pos = m->fd[i].pos;
        o->fd[i].mode = m->fd[i].mode;
    }
    o->iter_active = m->iter_active;
    o->iter_slot = m->iter_slot;
    o->iter_next = m->iter.next;
    memcpy(o->iter_pattern, m->iter.pattern, sizeof(o->iter_pattern));
    memcpy(o->img0, cf_img0, MCD_SIZE);
    memcpy(o->img1, cf_img1, MCD_SIZE);
    memcpy(o->ram, ps1ram, PS1_RAM_SIZE);
}

const char *cf_obs_diff(const CfObs *a, const CfObs *b) {
    static char text[160];
    int i;

    if (a->n != b->n) {
        snprintf(text, sizeof(text), "transcript length %d vs %d", a->n, b->n);
        return text;
    }
    for (i = 0; i < a->n; i++) {
        if (a->v[i] != b->v[i]) {
            snprintf(text, sizeof(text), "transcript #%d: %lld vs %lld", i, (long long)a->v[i], (long long)b->v[i]);
            return text;
        }
        if (a->clk[i] != b->clk[i]) {
            snprintf(text, sizeof(text), "clock at transcript #%d: %llu vs %llu", i, (unsigned long long)a->clk[i], (unsigned long long)b->clk[i]);
            return text;
        }
    }
    if (a->nrec != b->nrec) {
        snprintf(text, sizeof(text), "event records %d vs %d", a->nrec, b->nrec);
        return text;
    }
    for (i = 0; i < a->nrec; i++) {
        if (a->rec[i].kind != b->rec[i].kind || a->rec[i].cls != b->rec[i].cls || a->rec[i].spec != b->rec[i].spec) {
            snprintf(text, sizeof(text), "event record #%d", i);
            return text;
        }
    }
    if (a->clock != b->clock || a->vblanks != b->vblanks) {
        snprintf(text, sizeof(text), "clock %llu/%llu vs %llu/%llu", (unsigned long long)a->clock, (unsigned long long)a->vblanks,
                 (unsigned long long)b->clock, (unsigned long long)b->vblanks);
        return text;
    }
    if (a->drain != b->drain) {
        snprintf(text, sizeof(text), "ready events 0x%02x vs 0x%02x", a->drain, b->drain);
        return text;
    }
    for (i = 0; i < 2; i++) {
        if (a->changed[i] != b->changed[i] || a->gen[i] != b->gen[i] || a->frame0[i] != b->frame0[i]) {
            snprintf(text, sizeof(text), "card model slot %d state", i);
            return text;
        }
    }
    if (a->pending != b->pending || a->init_calls != b->init_calls) {
        return "card model state";
    }
    for (i = 0; i < 2; i++) {
        if (a->present[i] != b->present[i]) {
            snprintf(text, sizeof(text), "card present in slot %d", i);
            return text;
        }
    }
    for (i = 0; i < (int)CARD_FDS; i++) {
        if (a->fd[i].used != b->fd[i].used) {
            snprintf(text, sizeof(text), "descriptor %d open", i);
            return text;
        }
        if (a->fd[i].used && (a->fd[i].slot != b->fd[i].slot || a->fd[i].first_block != b->fd[i].first_block || a->fd[i].pos != b->fd[i].pos ||
                              a->fd[i].mode != b->fd[i].mode)) {
            snprintf(text, sizeof(text), "descriptor %d: slot/first block/position/mode %u/%u/%u/%u vs %u/%u/%u/%u", i, a->fd[i].slot,
                     a->fd[i].first_block, a->fd[i].pos, a->fd[i].mode, b->fd[i].slot, b->fd[i].first_block, b->fd[i].pos, b->fd[i].mode);
            return text;
        }
    }
    if (a->iter_active != b->iter_active) {
        return "directory search active";
    }
    if (a->iter_active && (a->iter_slot != b->iter_slot || a->iter_next != b->iter_next || strcmp(a->iter_pattern, b->iter_pattern) != 0)) {
        snprintf(text, sizeof(text), "directory search: slot %u cursor %u vs slot %u cursor %u (or the pattern)", a->iter_slot, a->iter_next,
                 b->iter_slot, b->iter_next);
        return text;
    }
    if (memcmp(a->img0, b->img0, MCD_SIZE) != 0) {
        return "card image 0";
    }
    if (memcmp(a->img1, b->img1, MCD_SIZE) != 0) {
        return "card image 1";
    }
    if (memcmp(a->ram, b->ram, PS1_RAM_SIZE) != 0) {
        for (i = 0; i < PS1_RAM_SIZE && a->ram[i] == b->ram[i]; i++) {
        }
        snprintf(text, sizeof(text), "ps1ram differs, first at offset 0x%x", i);
        return text;
    }
    return NULL;
}

const char *cf_run_both(CfScenario sc, unsigned arg, CfObs *c_obs, CfObs *m_obs) {
    /* the model first: it is bounded, so a world in which a wait can never end is found there and the production C (whose waits spin) is not run */
    hang = 0;
    m_obs->n = 0;
    c_obs->n = 0;
    sc(&cf_layer_model, m_obs, arg);
    if (hang) {
        return "the model's wait found no event (the scenario is not one the game could meet)";
    }
    sc(&cf_layer_c, c_obs, arg);
    return cf_obs_diff(c_obs, m_obs);
}

/* ---- the production C layer --------------------------------------------------------------------------------------------------------- */

const CfLayer cf_layer_c = {"C", func_80064A7C, Card_probe, func_80064C08, Card_file_write, Card_file_read, Card_format};

/* ---- the model layer: the asm as a client of the BIOS calls -------------------------------------------------------------------------- */

/* every card call checks the clock did not move: the only time that passes is the game's own VSync calls */
#define TICKED(ret, name, params, args)                                                                      \
    static ret t_##name params {                                                                             \
        uint64_t t = pc_clock_now();                                                                         \
        ret r = name args;                                                                                   \
        FT_CHECK(pc_clock_now() == t);                                                                       \
        return r;                                                                                            \
    }

TICKED(s32, _card_info, (s32 chan), (chan))
TICKED(s32, _card_load, (s32 chan), (chan))
TICKED(s32, _card_clear, (s32 chan), (chan))
TICKED(s32, open, (const char *n, u32 f), (n, f))
TICKED(s32, read, (s32 fd, void *b, s32 n), (fd, b, n))
TICKED(s32, write, (s32 fd, void *b, s32 n), (fd, b, n))
TICKED(s32, close, (s32 fd), (fd))
TICKED(s32, format, (const char *d), (d))
TICKED(DIRENTRY *, firstfile, (const char *p, DIRENTRY *e), (p, e))
TICKED(DIRENTRY *, nextfile, (DIRENTRY *e), (e))

/* one wait: the events in `order`, polled in turn, the first hit is returned by its position and consumed; bounded, so a wait nothing ends is a
 * failure and not a hang */
static int wait_order(const int order[4]) {
    int polls, k;

    for (polls = 0; polls < 1000; polls++) {
        for (k = 0; k < 4; k++) {
            if (TestEvent(cf_handle(order[k]))) {
                return k;
            }
        }
    }
    FT_CHECK(!"a wait that nothing ends");
    hang = 1;
    return -1;
}

static int m_wait_sw(void) {                     /* IOE, TIMEOUT, NEW, ERROR -> 0, 1, 2, 3 */
    static const int order[4] = {0, 3, 2, 1};
    static const int wrong12[4] = {0, 2, 3, 1};  /* control 12: NEW before TIMEOUT */

    return wait_order(cf_wrong == 12 ? wrong12 : order);
}

static int m_wait_hw(void) {                     /* IOE, TIMEOUT, ERROR, NEW -> 0, 1, 2, 3 */
    static const int order[4] = {4, 7, 5, 6};

    return wait_order(order);
}

static void flush(int base) {                    /* IOE, TIMEOUT, ERROR, NEW within a class */
    static const int off[4] = {0, 3, 1, 2};
    int i;

    for (i = 0; i < 4; i++) {
        TestEvent(cf_handle(base + off[i]));
    }
}

static int m_ready(int slot) {
    int chan = slot << 4, r;

    if (cf_wrong == 13) {
        chan = (slot ^ 1) << 4;
    }
    if (cf_wrong != 5) {
        VSync(0);
    }
a3c:
    if (cf_wrong != 1) {
        flush(0);
    }
    t__card_info(chan);                          /* the return is not read */
    r = m_wait_sw();
    if (r == 3) {
        cf_cov[CF_COV_INFO_ERROR]++;
        return cf_wrong == 14 ? 1 : 3;
    }
    if (r == 1) {
        cf_cov[CF_COV_INFO_TIMEOUT]++;
        return cf_wrong == 7 ? 3 : 1;
    }
    if (r != 2) {
        cf_cov[CF_COV_INFO_IOE]++;
        goto aa4;
    }
    cf_cov[CF_COV_INFO_NEW]++;
    if (cf_wrong != 2) {
        flush(4);
    }
    if (cf_wrong == 10) {
        t__card_info(chan);
    }
    if (t__card_clear(chan) != 1) {
        cf_cov[CF_COV_RESTART]++;
        goto a3c;
    }
    r = m_wait_hw();
    if (r != 0) {
        cf_cov[CF_COV_HW_NONZERO + (r > 3 ? 3 : r)]++;
        return cf_wrong == 3 ? 1 : 3;
    }
    cf_cov[CF_COV_HW_IOE]++;
aa4:
    if (cf_wrong != 8) {
        flush(0);
    }
    t__card_load(cf_wrong == 11 ? chan ^ 0x10 : chan);   /* the return is not read */
    VSync(cf_wrong == 4 ? 71 : 72);
    r = m_wait_sw();
    if (r == 2) {
        cf_cov[CF_COV_LOAD_NEW]++;
        return cf_wrong == 6 ? 3 : 4;
    }
    if (r == 0) {
        cf_cov[CF_COV_LOAD_IOE]++;
        return 0;
    }
    cf_cov[CF_COV_LOAD_OTHER + (r == 1 ? 0 : 1)]++;
    return cf_wrong == 9 && r == 1 ? 1 : 3;
}

static int m_present(int slot) {                 /* TIMEOUT 0, NEW 1, IOE 1, ERROR -1; no flush before it */
    int r;

    t__card_info(slot << 4);
    r = m_wait_sw();
    return r == 1 ? 0 : (r == 2 ? 1 : (r == 0 ? 1 : -1));
}

/* the asm of func_80064C08: the 7-byte pattern is copied to the stack from three symbols per slot (lw the word, lh the halfword, lb the byte; sw/sh/sb
 * into the buffer), the slot test is `bnez a0` (nonzero = the second set), the size is subtracted as a 32-bit word (subu) from 0x1E000 and the result
 * is shifted with srl (logical) */
extern u8 D_80098090[], D_80098092[], D_80098098[], D_8009809A[];

static int m_free_blocks(int slot) {
    DIRENTRY buf;
    char pat[7];
    const u8 *w = slot ? D_80098094 : D_8009808C;
    const u8 *h = slot ? D_80098098 : D_80098090;
    const u8 *b = slot ? D_8009809A : D_80098092;
    u32 left = 0x1E000;

    FT_CHECK(offsetof(DIRENTRY, size) == 0x18);
    memcpy(pat, w, 4);
    memcpy(pat + 4, h, 2);
    memcpy(pat + 6, b, 1);
    if (cf_wrong == 15) {                        /* control 15: the pattern taken as the literal of the real data, not read from the symbols */
        memcpy(pat, slot ? "bu10:*" : "bu00:*", 7);
    }
    if (cf_wrong == 17) {                        /* control 17: the word from the symbol, the halfword and the byte as the literal */
        memcpy(pat + 4, ":*", 3);
    }
    if (t_firstfile(pat, &buf) == &buf) {
        left -= (u32)buf.size;
        while (t_nextfile(&buf) == &buf) {
            left -= (u32)buf.size;
        }
    }
    if (cf_wrong == 16) {                        /* control 16: an arithmetic shift of the signed word */
        return (s32)left >> 13;
    }
    return (int)(left >> 13);
}

static const char *const prefix[2] = {"bu00:", "bu10:"};

static void join(char *path, size_t n, int slot, const char *name) {
    snprintf(path, n, "%s%s", prefix[slot], name);
}

static int m_save(int slot, const char *name, void *buf, int n) {
    char path[64];
    int r, fd;
    u32 blocks, left;

    r = m_ready(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = (u32)m_free_blocks(slot);
    join(path, sizeof(path), slot, name);
    fd = t_open(path, 2);
    if (fd == -1) {
        fd = t_open(path, (blocks << 16) | 0x200);
        if (fd == -1) {
            return left < blocks ? 2 : -1;
        }
        if (t_close(fd) == -1) {
            return -1;
        }
        fd = t_open(path, 2);
        if (fd == -1) {
            return -1;
        }
    }
    if (t_write(fd, buf, n) == -1) {
        return -1;                               /* a failed write bypasses the close */
    }
    t_close(fd);
    return 0;
}

static int m_load(int slot, const char *name, void *buf, int n) {
    char path[64];
    int r, fd;
    u32 blocks, left;

    r = m_ready(slot);
    if (r != 0) {
        return r;
    }
    blocks = (u32)(n + 0x1FFF) >> 13;
    left = (u32)m_free_blocks(slot);
    join(path, sizeof(path), slot, name);
    fd = t_open(path, 1);
    if (fd == -1) {
        return left < blocks ? 2 : -1;
    }
    if (t_read(fd, buf, n) == -1) {
        return 3;                                /* a failed read bypasses the close */
    }
    t_close(fd);
    return 0;
}

static int m_format(int slot) {
    if (m_ready(slot) == 1) {
        return -1;
    }
    t_format(prefix[slot]);                      /* the return is ignored */
    return m_ready(slot) == 1 ? -1 : 0;
}

const CfLayer cf_layer_model = {"model", m_ready, m_present, m_free_blocks, m_save, m_load, m_format};

/* ---- the controls of the observation ------------------------------------------------------------------------------------------------ */

static CfObs sel_a, sel_b;

/* a capture with nothing but the native state to show: the events drained and the records cleared first, so two captures of a world in which one
 * call changed one field differ in that field only */
static void snap(CfObs *o) {
    cf_drain();
    cf_nrec = 0;
    o->n = 0;
    cf_capture(o);
}

static void expect_diff(const char *what) {
    const char *d = cf_obs_diff(&sel_a, &sel_b);

    if (d == NULL || strstr(d, what) == NULL) {
        fprintf(stderr, "cf_obs_selftest: wanted a difference naming \"%s\", got \"%s\"\n", what, d ? d : "none");
        FT_CHECK(!"the observation shows the changed native state");
    }
}

/* two files on both cards, nothing open, no search, the events drained */
static void sel_world(void) {
    uint32_t first;

    cf_world(1, 1);
    FT_CHECK(mcd_create(cf_img0, "CTL", 1, &first) == MCD_OK);
    FT_CHECK(mcd_create(cf_img0, "CT2", 1, &first) == MCD_OK);
    FT_CHECK(mcd_create(cf_img1, "CTL", 1, &first) == MCD_OK);
    FT_CHECK(mcd_create(cf_img1, "CT2", 1, &first) == MCD_OK);
}

void cf_obs_selftest(void) {
    static uint8_t zeros[256];
    DIRENTRY ent;
    int fd;

    cf_obs_init(&sel_a);
    cf_obs_init(&sel_b);

    /* two captures of one state are equal (the base of every control below) */
    sel_world();
    snap(&sel_a);
    snap(&sel_b);
    FT_CHECK(cf_obs_diff(&sel_a, &sel_b) == NULL);
    FT_CHECK(sel_a.present[0] == 1 && sel_a.present[1] == 1 && sel_a.fd[2].used == 0 && sel_a.iter_active == 0);

    /* a card taken out of slot 2 (no descriptor, no search there): only the slot's presence differs */
    pc_card_attach(1, NULL);
    snap(&sel_b);
    FT_CHECK(sel_b.present[0] == 1 && sel_b.present[1] == 0);
    expect_diff("present in slot 1");

    /* a descriptor's position: open a one-block file, capture, read 128 bytes of its zeros into a zero buffer (no event, no tick, nothing in
     * ps1ram or either image changes), capture: the position went 0 -> 128 and that is all */
    sel_world();
    fd = t_open("bu00:CTL", 1);
    FT_CHECK(fd == 2);
    snap(&sel_a);
    FT_CHECK(sel_a.fd[2].used == 1 && sel_a.fd[2].slot == 0 && sel_a.fd[2].mode == 1 && sel_a.fd[2].pos == 0);
    FT_CHECK(t_read(fd, zeros, 128) == 128);
    snap(&sel_b);
    FT_CHECK(sel_b.fd[2].pos == 128);
    expect_diff("descriptor 2");
    /* ... and the same position moved by hand, as in the review: only the model's field changes */
    sel_world();
    fd = t_open("bu00:CTL", 1);
    snap(&sel_a);
    pc_card_model()->fd[fd].pos = 8192;
    snap(&sel_b);
    FT_CHECK(sel_b.fd[2].pos == 8192);
    expect_diff("descriptor 2");

    /* a descriptor's mode: the same file opened for reading and for writing */
    sel_world();
    fd = t_open("bu00:CTL", 1);
    snap(&sel_a);
    FT_CHECK(t_close(fd) == fd && t_open("bu00:CTL", 2) == 2);
    snap(&sel_b);
    FT_CHECK(sel_a.fd[2].mode == 1 && sel_b.fd[2].mode == 2 && sel_a.fd[2].first_block == sel_b.fd[2].first_block);
    expect_diff("descriptor 2");
    /* its first block: another file of the same card */
    sel_world();
    fd = t_open("bu00:CTL", 1);
    snap(&sel_a);
    FT_CHECK(t_close(fd) == fd && t_open("bu00:CT2", 1) == 2);
    snap(&sel_b);
    FT_CHECK(sel_a.fd[2].first_block != sel_b.fd[2].first_block && sel_a.fd[2].slot == sel_b.fd[2].slot);
    expect_diff("descriptor 2");
    /* its slot: the same file of the other card (the same blocks) */
    sel_world();
    fd = t_open("bu00:CTL", 1);
    snap(&sel_a);
    FT_CHECK(t_close(fd) == fd && t_open("bu10:CTL", 1) == 2);
    snap(&sel_b);
    FT_CHECK(sel_a.fd[2].slot == 0 && sel_b.fd[2].slot == 1 && sel_a.fd[2].first_block == sel_b.fd[2].first_block);
    expect_diff("descriptor 2");
    /* open or closed */
    sel_world();
    fd = t_open("bu00:CTL", 1);
    snap(&sel_a);
    FT_CHECK(t_close(fd) == fd);
    snap(&sel_b);
    expect_diff("descriptor 2 open");

    /* the search: a cursor (nextfile steps it), its end (active -> 0), its pattern ("*" and "CT*" find the same first file) and its slot (the
     * same file on the other card); the DIRENTRY lives in host memory, so ps1ram and the images are equal in each pair */
    sel_world();
    FT_CHECK(t_firstfile("bu00:*", &ent) == &ent);
    snap(&sel_a);
    FT_CHECK(sel_a.iter_active == 1 && sel_a.iter_slot == 0 && strcmp(sel_a.iter_pattern, "*") == 0);
    FT_CHECK(t_nextfile(&ent) == &ent);
    snap(&sel_b);
    FT_CHECK(sel_b.iter_active == 1 && sel_b.iter_next != sel_a.iter_next);
    expect_diff("directory search");
    FT_CHECK(t_nextfile(&ent) == NULL);
    snap(&sel_b);
    FT_CHECK(sel_b.iter_active == 0);
    expect_diff("directory search active");
    sel_world();
    FT_CHECK(t_firstfile("bu00:*", &ent) == &ent);
    snap(&sel_a);
    FT_CHECK(t_firstfile("bu00:CT*", &ent) == &ent);
    snap(&sel_b);
    FT_CHECK(strcmp(sel_b.iter_pattern, "CT*") == 0 && sel_a.iter_next == sel_b.iter_next && sel_a.iter_slot == sel_b.iter_slot);
    expect_diff("directory search");
    sel_world();
    FT_CHECK(t_firstfile("bu00:*", &ent) == &ent);
    snap(&sel_a);
    FT_CHECK(t_firstfile("bu10:*", &ent) == &ent);
    snap(&sel_b);
    FT_CHECK(sel_b.iter_slot == 1 && sel_a.iter_next == sel_b.iter_next && strcmp(sel_a.iter_pattern, sel_b.iter_pattern) == 0);
    expect_diff("directory search");

    /* a stale search (ended) is not compared: its cursor and pattern cannot be seen by a later call, which finds nothing */
    sel_world();
    FT_CHECK(t_firstfile("bu00:*", &ent) == &ent && t_nextfile(&ent) == &ent && t_nextfile(&ent) == NULL);
    snap(&sel_a);
    snap(&sel_b);
    sel_b.iter_next ^= 5;
    sel_b.iter_pattern[0] ^= 1;
    FT_CHECK(cf_obs_diff(&sel_a, &sel_b) == NULL);

    cf_obs_free(&sel_a);
    cf_obs_free(&sel_b);
}
