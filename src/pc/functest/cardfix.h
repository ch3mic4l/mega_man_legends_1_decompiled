/* The fixture of the memory-card layer tests (card_layer.c, func_80064A7C.c, func_80064C08.c; docs/pc-card.md, "T7: card layer in C"): a fresh
 * program with the kernel, the clock and the card HLE on formula images, the game's eight events opened by the production boot function
 * `func_8006479C`, and a recording sink that sees every delivery and every reset the HLE makes. A "layer" is the game's card functions behind
 * one table, once as the production C (Group A of src/main/game_80064060.c) and once as the model: the asm's call sequences written as a
 * client of the BIOS calls (card_model.c, the same one cardtest's part 2 uses, written again here from the asm and not from the C). A scenario
 * runs against both from the same fresh world; what is compared is every return, every event record, the clock, the model's state, the card
 * images and all of ps1ram. Nothing here is game data. */
#ifndef FUNCTEST_CARDFIX_H
#define FUNCTEST_CARDFIX_H

#include <stddef.h>
#include <stdint.h>

#include "common.h"
#include "card_model.h"
#include "mcd.h"

/* ---- the world ---------------------------------------------------------------------------------------------------------------------- */

typedef struct {
    int kind;                    /* 0 delivery, 1 reset through the vector, 2 internal reset */
    uint32_t cls, spec;
} CfRec;

#define CF_MAXREC 8192
extern CfRec cf_rec[CF_MAXREC];
extern int cf_nrec;

extern uint8_t cf_img0[MCD_SIZE], cf_img1[MCD_SIZE];

/* the event i, in the CM_EV_* bit order of the model: 0 IOE, 1 ERROR, 2 NEW, 3 TIMEOUT; 4 + i the hardware class */
#define CF_SW(x) ((unsigned)(x))
#define CF_HW(x) ((unsigned)(x) << 4)

/* A fresh world: ps1ram zero, the kernel and the clock reset, the card HLE reset with the recording sink, the cards attached (a fresh formatted
 * image per slot that has one), the production `func_8006479C` run (it opens and enables the eight events and runs InitCARD/StartCARD/_bu_init),
 * the records cleared. The ready events it left are as the game finds them. */
void cf_world(int slot0, int slot1);

/* the ready events as a mask (CF_SW | CF_HW), taking them */
unsigned cf_drain(void);
/* make exactly the events of `mask` ready (the others busy) */
void cf_set_ready(unsigned mask);

/* a fault: every delivery of (cls, spec) is delivered as `to_spec` instead (0 = none; indices as the event numbers, 0..7 -> 0..7 or -1) */
void cf_fault_clear(void);
void cf_fault_set(int from_ev, int to_ev);
/* a second delivery: whenever (cls, spec) of event `from_ev` is delivered, the event `extra_ev` of the same class is delivered after it */
void cf_fault_dup(int from_ev, int extra_ev);

/* the 8 events' game handles (the words func_8006479C stored) by event index */
int32_t cf_handle(int ev);

/* ---- layers ------------------------------------------------------------------------------------------------------------------------- */

typedef struct {
    const char *name;
    int (*ready)(int slot);
    int (*present)(int slot);
    int (*free_blocks)(int slot);
    int (*save)(int slot, const char *name, void *buf, int n);
    int (*load)(int slot, const char *name, void *buf, int n);
    int (*format)(int slot);
} CfLayer;

extern const CfLayer cf_layer_c;        /* the production C: func_80064A7C, func_80064B60, func_80064C08, func_80064D74, func_80064EA4, func_80064F8C */
extern const CfLayer cf_layer_model;    /* the asm, written as a client of the BIOS calls */

/* how often each branch of the model's ready ran (reset by the test that counts) */
enum {
    CF_COV_INFO_ERROR, CF_COV_INFO_TIMEOUT, CF_COV_INFO_IOE, CF_COV_INFO_NEW, CF_COV_RESTART, CF_COV_HW_IOE,
    CF_COV_HW_NONZERO,                   /* + 1 TIMEOUT, + 2 ERROR, + 3 NEW of the hardware wait after the clear */
    CF_COV_HW_NONZERO_END = CF_COV_HW_NONZERO + 3,
    CF_COV_LOAD_IOE, CF_COV_LOAD_NEW,
    CF_COV_LOAD_OTHER,                   /* + 0 TIMEOUT, + 1 ERROR of the software wait after the load */
    CF_COV_N = CF_COV_LOAD_OTHER + 2
};
extern unsigned cf_cov[CF_COV_N];

/* a model-only control for flawed-model runs: 0 = the faithful model, 1..CF_WRONG_MAX a defect in the ready sequence */
extern unsigned cf_wrong;
#define CF_WRONG_MAX 14
/* defects of the free-blocks model (func_80064C08's test), numbered after the ready's: 15 the pattern taken as a literal and not read from its
 * symbols, 16 the signed (arithmetic) shift, 17 the pattern's tail (halfword, byte) taken as a literal */
#define CF_WRONG_FREE_MAX 17

/* ---- the observation ---------------------------------------------------------------------------------------------------------------- */

typedef struct {
    int64_t v[512];                      /* the transcript: what the scenario recorded (returns, drains) in order */
    uint64_t clk[512];                   /* the clock when each entry was recorded */
    int n;
    CfRec rec[CF_MAXREC];
    int nrec;
    uint64_t clock, vblanks;
    unsigned drain;                      /* the ready events left at the end */
    int changed[2], gen[2], frame0[2], pending, init_calls;
    int present[2];                      /* a card attached in the slot */
    struct {
        int used;                        /* every descriptor's fields are compared only while it is open */
        uint32_t slot, first_block, pos, mode;
    } fd[CARD_FDS];
    int iter_active;                     /* the directory search firstfile starts and nextfile continues: compared only while it is active */
    uint32_t iter_slot, iter_next;       /* its slot and its cursor (the next directory frame) */
    char iter_pattern[MCD_PAT_MAX + 1];
    uint8_t img0[MCD_SIZE], img1[MCD_SIZE];
    uint8_t *ram;                        /* a copy of ps1ram */
} CfObs;

void cf_obs_init(CfObs *o);
void cf_obs_free(CfObs *o);
void cf_note(CfObs *o, int64_t v);       /* append to the transcript */
/* capture the world after the scenario ran (drains the events: call it last) */
void cf_capture(CfObs *o);
/* the controls of the observation itself: that each kind of native card state the model keeps (the attached slot, a descriptor's slot, first
 * block, position and mode, the search's pattern, cursor, slot and activity) is captured and compared. Real state changes through the BIOS calls
 * where a call changes only that field, and a changed field of the capture for the rest. */
void cf_obs_selftest(void);
/* compare two observations: 0 equal, else the first difference as a short text (no card or RAM bytes, offsets only) */
const char *cf_obs_diff(const CfObs *a, const CfObs *b);

/* a scenario: `argc`-free; it receives the layer and the observation to fill and must be deterministic */
typedef void (*CfScenario)(const CfLayer *layer, CfObs *obs, unsigned arg);

/* run `sc` on both layers from the same fresh world (`cf_world` is the scenario's own call) and compare. Returns the difference text or NULL. The
 * C side is observed first, then the model. */
const char *cf_run_both(CfScenario sc, unsigned arg, CfObs *c_obs, CfObs *m_obs);

#endif
