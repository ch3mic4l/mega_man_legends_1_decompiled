/* The memory-card layer fixture and the model layer (cardfix.h). The model is the card functions of src/main/game_80064060.c as the asm runs
 * them (func_8006491C/func_80064984 the waits, func_800649EC/func_80064A34 the flushes, func_80064A7C ready, func_80064B60 present?,
 * func_80064C08 free blocks, func_80064D74 save, func_80064EA4 load, func_80064F8C format), written again here as a client of the BIOS calls:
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

void func_8006479C(void);
s32 func_80064A7C(s32 slot);
s32 func_80064B60(s32 slot);
s32 func_80064C08(s32 slot);
s32 func_80064D74(s32 slot, const char *name, void *buf, s32 n);
s32 func_80064EA4(s32 slot, const char *name, void *buf, s32 n);
s32 func_80064F8C(s32 slot);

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
    func_8006479C();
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
    o->fds_used = 0;
    for (i = 0; i < (int)CARD_FDS; i++) {
        o->fds_used |= m->fd[i].used << i;
    }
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
    if (a->pending != b->pending || a->init_calls != b->init_calls || a->fds_used != b->fds_used) {
        return "card model state";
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

const CfLayer cf_layer_c = {"C", func_80064A7C, func_80064B60, func_80064C08, func_80064D74, func_80064EA4, func_80064F8C};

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

static int m_free_blocks(int slot) {
    DIRENTRY buf;
    s32 left = 0x1E000;

    FT_CHECK(offsetof(DIRENTRY, size) == 0x18);
    if (t_firstfile(slot ? "bu10:*" : "bu00:*", &buf) == &buf) {
        left -= buf.size;
        while (t_nextfile(&buf) == &buf) {
            left -= buf.size;
        }
    }
    return left >> 13;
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
