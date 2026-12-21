#ifndef PC_CARD_MODEL_H
#define PC_CARD_MODEL_H

/* The memory card's operation model (M7 task 19, T3; docs/pc-card.md, "Memory card", "T3: operation model and HLE"): what each BIOS card call
 * returns and which events it leaves ready, over the image core (mcd.h). Pure C with native types: no ps1ram, no kernel, no clock. The events
 * leave through a CardSink, so the HLE (src/pc/psyq/libcard.c) can wire them to the kernel's event table and a test can record them.
 *
 * Timing is instant by decision (2026-10-06): every call completes inside itself, at the tick it was made, and delivers its events before it
 * returns. The model reads no event state (the kernel's table is the only place a ready/busy flag lives), so it is correct for any subset of
 * ready flags a game leaves behind.
 *
 * One call = a B set of resets (ready -> busy), then an R set of deliveries (busy -> ready):
 *   - sw_b: the four software-class pairs through the B vector (UnDeliverEvent), in the order IOE, ERROR, NEW, TIMEOUT. The BIOS makes these
 *     calls in every file call and in `_bu_init` (measured: kb 32 lines), never in the asynchronous card calls.
 *   - hw_b: the four hardware-class pairs, which the kernel resets by the same routine without crossing the vector (measured: no HW-class
 *     vector call in any capture, the reset is seen as status stores). Every call that operates on the card hardware does it (T1's stale-ready
 *     trials: a stale HW TIMEOUT or HW NEW is gone after firstfile/open/read/write/format/_card_info/_card_load, the stale HW IOE of an
 *     absent-slot call too); `close`, `nextfile` and a refused read or write never touch the hardware, so HW flags stay as they were.
 *   - sw_r, hw_r: the specs delivered, as a CM_EV_* mask (one delivery per spec).
 * Everything the measurements and psx-spx leave open is marked [A] in card_model.c and listed in the doc. */

#include <stddef.h>
#include <stdint.h>

#include "mcd.h"

/* the event specs as a mask (delivery order: IOE, ERROR, NEW, TIMEOUT) */
#define CM_EV_IOE 1u
#define CM_EV_ERROR 2u
#define CM_EV_NEW 4u
#define CM_EV_TIMEOUT 8u

/* the classes and specs the game opens them with (the C boot function: software class 0xF4000001, hardware class 0xF0000011) */
#define CM_CLASS_SW 0xF4000001u
#define CM_CLASS_HW 0xF0000011u
#define CM_SPEC_IOE 0x0004u
#define CM_SPEC_ERROR 0x8000u
#define CM_SPEC_NEW 0x2000u
#define CM_SPEC_TIMEOUT 0x0100u

/* where the events go. `deliver` is DeliverEvent; `reset_vector` is a UnDeliverEvent through the B vector (a software-class pair); `reset_internal`
 * is the kernel's own call of the same routine (a hardware-class pair). */
typedef struct {
    void (*deliver)(uint32_t cls, uint32_t spec);
    void (*reset_vector)(uint32_t cls, uint32_t spec);
    void (*reset_internal)(uint32_t cls, uint32_t spec);
} CardSink;

#define CARD_SLOTS 2u
#define CARD_FDS 16u               /* descriptors 0 and 1 are never handed out [A: the BIOS's table size is not known] */
#define CARD_FD_FIRST 2u           /* measured: the first open returns 2, then the lowest free one */

typedef struct {
    uint8_t *img;                  /* the caller's MCD_SIZE bytes; NULL = no card in the slot */
    int changed;                   /* the card-change flag: set when a card is attached, cleared by _bu_init, by a _card_write that follows _new_card and by the first successful firstfile or open of an existing file (T6 r2) */
    uint32_t generation;           /* counts the calls that changed the image (the host write-back, T4, polls it) */
    int player_card;               /* 2.0 extension enabled only on the player attach path */
    int frame0_written;            /* a `_card_write` of sector 0 completed since the card was attached: `_card_info` then no longer calls a header
                                    * without "MC" a new card [M: T5 replay, `present` after the format's header-write step: FF FF + zeros gives IOE] */
} CardSlot;

typedef struct {
    int used;
    uint32_t slot;
    uint32_t first_block;
    uint32_t pos;
    uint32_t mode;                 /* flags & 3 (not enforced [A]) */
} CardFd;

typedef struct {
    CardSlot slot[CARD_SLOTS];
    int pending;                   /* _new_card was called and no card call has consumed it yet */
    unsigned init_calls;
    CardFd fd[CARD_FDS];
    McdIter iter;                  /* the one search firstfile starts and nextfile continues */
    uint32_t iter_slot;
    int iter_active;
    CardSink sink;
} CardModel;

/* A model with no card in either slot, nothing open, and the given sink (NULL members are skipped). */
void cm_init(CardModel *m, const CardSink *sink);

/* Puts a card (an image of exactly MCD_SIZE bytes, the caller's) into slot 0 or 1, or removes it (img NULL). An attach sets the change flag
 * (a card the BIOS has not seen) and ends the search; a removal also closes the slot's descriptors. No event: what the game sees comes with its
 * next call. */
void cm_attach(CardModel *m, uint32_t slot, uint8_t *img);

/* Between card calls, import one slot from a read-only snapshot into a
 * mounted player card. Flush and check pc_cardhost_is_dirty before reporting
 * persistence to the player. */
McdResult cm_import_save(CardModel *m, uint32_t port, const uint8_t *source, unsigned from, unsigned to, int overwrite);

/* The calls. Returns are the BIOS's (docs/pc-card.md "T3" table). `chan` is 0x00 (slot 1) or 0x10 (slot 2); anything else is a loud failure [A]. */
int cm_init_card(CardModel *m, int pad_enable);                 /* 0, then 1 on every later call [M] */
int cm_start_card(CardModel *m);                                /* 1 */
int cm_bu_init(CardModel *m);                                   /* 0 */
int cm_card_info(CardModel *m, int chan);                       /* 1 */
int cm_card_load(CardModel *m, int chan);                       /* 1 */
int cm_card_write(CardModel *m, int chan, int sector, const uint8_t *buf);   /* 1, or 0 for a sector above 0x400 [psx-spx] */
int cm_card_clear(CardModel *m, int chan, const uint8_t *frame);             /* _new_card, then _card_write(chan, 63, frame) */
void cm_new_card(CardModel *m);

/* file calls; `name` is "bu00:" / "bu10:" and, for open, the file name after the colon. */
int cm_open(CardModel *m, const char *name, uint32_t flags);    /* a descriptor (2, ...) or -1 */
int cm_close(CardModel *m, int fd);                             /* the descriptor, or -1 */
int cm_read(CardModel *m, int fd, uint8_t *dst, int n);         /* n or -1 */
int cm_write(CardModel *m, int fd, const uint8_t *src, int n);  /* n or -1 */
int cm_format(CardModel *m, const char *dev);                   /* 1 (0 for a device name that is not bu00:/bu10:) */
/* `entry` has MCD_DIRENTRY_SIZE bytes; 1 = found and written (the caller returns its pointer), 0 = none, entry untouched */
int cm_firstfile(CardModel *m, const char *pattern, uint8_t *entry);
int cm_nextfile(CardModel *m, uint8_t *entry);

#endif /* PC_CARD_MODEL_H */
