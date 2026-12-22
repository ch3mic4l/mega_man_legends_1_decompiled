/* The memory card's operation model: docs/pc-card.md, "Memory card", "T3: operation model and HLE". Marks: [M] measured in PCSX-Redux (the
 * retained captures, "Measured record", "Measured record, T1"), [P] psx-spx, [A] chosen where both are silent (each one is in the doc's list). */
#include "card_model.h"
#include "card20.h"
#include "../features/play_timer.h"

#include <string.h>

#include "runtime.h"

/* ---- events ------------------------------------------------------------------------------------------------------------------------- */

typedef struct {
    int sw_b;            /* the four software-class resets through the B vector */
    int hw_b;            /* the four hardware-class resets, internal */
    unsigned sw_r;       /* CM_EV_* delivered, software class */
    unsigned hw_r;       /* the same, hardware class */
} EvSet;

static const struct {
    unsigned bit;
    uint32_t spec;
} specs[4] = {
    {CM_EV_IOE, CM_SPEC_IOE}, {CM_EV_ERROR, CM_SPEC_ERROR}, {CM_EV_NEW, CM_SPEC_NEW}, {CM_EV_TIMEOUT, CM_SPEC_TIMEOUT},
};

/* B then R, as the original does a call's work: the resets first, then what the call delivers. An event in neither set keeps its state. */
static void apply(CardModel *m, EvSet s) {
    unsigned i;

    for (i = 0; i < 4; i++) {
        if (s.sw_b && m->sink.reset_vector != NULL) {
            m->sink.reset_vector(CM_CLASS_SW, specs[i].spec);
        }
    }
    for (i = 0; i < 4; i++) {
        if (s.hw_b && m->sink.reset_internal != NULL) {
            m->sink.reset_internal(CM_CLASS_HW, specs[i].spec);
        }
    }
    for (i = 0; i < 4; i++) {
        if ((s.sw_r & specs[i].bit) && m->sink.deliver != NULL) {
            m->sink.deliver(CM_CLASS_SW, specs[i].spec);
        }
    }
    for (i = 0; i < 4; i++) {
        if ((s.hw_r & specs[i].bit) && m->sink.deliver != NULL) {
            m->sink.deliver(CM_CLASS_HW, specs[i].spec);
        }
    }
}

/* ---- slots, names, descriptors ------------------------------------------------------------------------------------------------------ */

void cm_init(CardModel *m, const CardSink *sink) {
    memset(m, 0, sizeof(*m));
    if (sink != NULL) {
        m->sink = *sink;
    }
}

static int slot_of_chan(int chan) {
    if (chan == 0x00) {
        return 0;
    }
    if (chan == 0x10) {
        return 1;
    }
    /* [A] the game passes slot << 4 and nothing else (multitap ports are not modelled) */
    ps1_fatal("card: channel 0x%X is not 0x00 or 0x10", (unsigned)chan);
}

/* "bu00:rest" -> slot 0, "bu10:rest" -> slot 1; any other device (multitap bu01:.., no colon) is not a card of ours: 0 [A]. */
static int parse_dev(const char *s, uint32_t *slot, const char **rest) {
    if (s == NULL || s[0] != 'b' || s[1] != 'u' || (s[2] != '0' && s[2] != '1') || s[3] != '0' || s[4] != ':') {
        return 0;
    }
    *slot = (uint32_t)(s[2] - '0');
    *rest = s + 5;
    return 1;
}

static void close_slot_fds(CardModel *m, uint32_t slot) {
    uint32_t i;

    for (i = 0; i < CARD_FDS; i++) {
        if (m->fd[i].used && m->fd[i].slot == slot) {
            m->fd[i].used = 0;
        }
    }
}

void cm_attach(CardModel *m, uint32_t slot, uint8_t *img) {
    if (slot >= CARD_SLOTS) {
        ps1_fatal("card: slot %u does not exist", (unsigned)slot);
    }
    m->slot[slot].img = img;
    m->slot[slot].changed = img != NULL;
    m->slot[slot].generation = 0;
    m->slot[slot].player_card = 0;
    m->slot[slot].frame0_written = 0;
    m->iter_active = 0;
    if (img == NULL) {
        close_slot_fds(m, slot);
    }
}

McdResult cm_import_save(CardModel *m, uint32_t port, const uint8_t *source, unsigned from, unsigned to, int overwrite) {
    if (port >= CARD_SLOTS || !m->slot[port].player_card) return MCD_E_ARG;
    CardSlot *c = &m->slot[port];
    McdResult rc = card20_copy(source, from, c->img, to, overwrite);
    if (rc == MCD_OK) c->generation++;
    return rc;
}

/* The new card flag `_new_card` sets is "consumed by the next card call of any kind" [M: _card_info, _card_load, _card_write]. [A] the file calls
 * that operate the hardware consume it as well (not measured); close and nextfile, which never touch the card, do not. Returns whether it was set. */
static int take_pending(CardModel *m) {
    int was = m->pending;

    m->pending = 0;
    return was;
}

/* [M: T6 r2 nfc/nfe and the first trial of newfile; T6 r3 nfcd/nfed] With the change flag set and a `_new_card` still pending, a `firstfile`
 * or an `open` of an existing file is refused: 0 / -1, no descriptor, no search, the ordinary events of a file call. The refused call does
 * card-port traffic (146 transmits in the log) and consumes the pending `_new_card`: the two `_card_info` calls after it, each accepted and
 * waited out (nfcd, nfed: a drained control), answer NEW and NEW, where the control without a file call answers IOE and NEW; so the flag
 * stays set and the pending call is gone. The same calls with the flag set and nothing pending succeed [M: nfb, nfp, nfr], and with the
 * flag already clear a pending `_new_card` does not matter for an open [M: newfile, trial 4]; a `firstfile` with the flag clear and a
 * pending `_new_card`, a create and every other call are not measured [A]: they follow the ordinary rule. */
static int refused_by_pending(const CardModel *m, const CardSlot *c) {
    return c->img != NULL && c->changed && m->pending;
}

/* ---- the card-driver calls ---------------------------------------------------------------------------------------------------------- */

int cm_init_card(CardModel *m, int pad_enable) {
    (void)pad_enable;
    return m->init_calls++ != 0;                 /* [M] 0, and 1 on a second call (infoq) */
}

int cm_start_card(CardModel *m) {
    (void)m;
    return 1;                                    /* [M] */
}

/* [M] with both cards: the last event is slot 2's, HW IOE; with slot 2 empty: only HW TIMEOUT is ready (the HW IOEs of slot 1 are delivered
 * and reset 37 times, net busy, which is the HW reset of the B set), the four software resets pass the vector 75 / 39 times. [A] slot 1 empty
 * and slot 2 present: slot 2's IOE ends it the same way (the end vector is slot 2's alone). The change flag of a present card is cleared
 * (a fresh card gives no NEW after _bu_init and does without it [M]); a pending _new_card is dropped [A]. */
int cm_bu_init(CardModel *m) {
    EvSet s = {1, 1, 0, 0};
    uint32_t i;

    take_pending(m);
    for (i = 0; i < CARD_SLOTS; i++) {
        m->slot[i].changed = 0;
    }
    s.hw_r = m->slot[1].img != NULL ? CM_EV_IOE : CM_EV_TIMEOUT;
    apply(m, s);
    return 0;
}

/* [M] returns 1 at once, always (the original's refusal while an earlier operation runs [A] is not modelled: nothing is ever outstanding).
 * Present: IOE in both classes. A card that is not formatted [M: all-zero frame 0] or whose change flag is set and not waived by _new_card
 * [M: newcard, without _bu_init]: NEW in both classes, the flag stays. The structural test (no "MC") no longer counts once a `_card_write` of
 * sector 0 has completed on the card [M: T5, a header of FF FF + zeros written after a format gives IOE; the all-zero image of `unfmt` is NEW].
 * Absent [M]: TIMEOUT in both classes. No B vector traffic [M]. */
int cm_card_info(CardModel *m, int chan) {
    CardSlot *c = &m->slot[slot_of_chan(chan)];
    int waived = take_pending(m);
    EvSet s = {0, 1, 0, 0};

    if (c->img == NULL) {
        s.sw_r = s.hw_r = CM_EV_TIMEOUT;
    } else if ((!mcd_formatted(c->img) && !c->frame0_written) || (c->changed && !waived)) {
        s.sw_r = s.hw_r = CM_EV_NEW;
    } else {
        s.sw_r = s.hw_r = CM_EV_IOE;
    }
    apply(m, s);
    return 1;
}

/* [M] returns 1. Formatted, no flag: SW IOE and HW IOE (the game's wait takes the SW one and the HW one stays ready: the load's end vector is
 * 0x11 less what the game consumed). Not formatted, or the flag set: NEW in both classes instead (the card file is unchanged); with a waiver
 * (_new_card) and the flag set the first sector was read and then the flag refused it: HW IOE, SW NEW and HW NEW, flag still set [M]. No
 * checksum is looked at (a bad header or directory sum still gives IOE [M]). Absent [M]: SW TIMEOUT only; the HW TIMEOUT the kernel delivers
 * is reset again by the load itself, so it is not ready at the end (hw_b, no hw_r). ERROR is never delivered here: no capture saw one. */
int cm_card_load(CardModel *m, int chan) {
    CardSlot *c = &m->slot[slot_of_chan(chan)];
    int waived = take_pending(m);
    EvSet s = {0, 1, 0, 0};

    if (c->img == NULL) {
        s.sw_r = CM_EV_TIMEOUT;
    } else if (!mcd_formatted(c->img)) {
        s.sw_r = s.hw_r = CM_EV_NEW;
    } else if (c->changed && waived) {
        s.sw_r = CM_EV_NEW;
        s.hw_r = CM_EV_IOE | CM_EV_NEW;
    } else if (c->changed) {
        s.sw_r = s.hw_r = CM_EV_NEW;
    } else {
        s.sw_r = s.hw_r = CM_EV_IOE;
    }
    apply(m, s);
    return 1;
}

/* One 128-byte sector. Returns 1 [M]; 0 for a sector above 0x400 [psx-spx: "returns 1=okay, or 0=failed (on invalid sector numbers)"; the range is
 * 0..3FFh and the function "also accepts sector 400h", which is a loud failure here [A]: the game never writes it and the image has no sector 400h].
 * Present, flag clear or waived by _new_card: the sector is written, HW IOE; a waived write clears the flag (of the calls T1 measured the only one; the first successful firstfile/open also drops it, T6 r2).
 * Present, flag set and not waived: nothing is written, HW NEW only, the flag stays [M]. Absent [A]: nothing written, HW TIMEOUT (the same
 * answer every operation on an empty slot gets). */
int cm_card_write(CardModel *m, int chan, int sector, const uint8_t *buf) {
    CardSlot *c = &m->slot[slot_of_chan(chan)];
    EvSet s = {0, 1, 0, 0};
    int waived;

    if (sector < 0 || sector > 0x400) {
        return 0;                                /* [P] failed; no event [A] */
    }
    if (sector == 0x400) {
        ps1_fatal("card: _card_write of sector 0x400 (the original accepts it, the image has no such sector)");
    }
    if (buf == NULL) {
        ps1_fatal("card: _card_write with a NULL buffer");
    }
    waived = take_pending(m);
    if (c->img == NULL) {
        s.hw_r = CM_EV_TIMEOUT;
    } else if (c->changed && !waived) {
        s.hw_r = CM_EV_NEW;
    } else {
        if (mcd_sector_write(c->img, (uint32_t)sector, buf) != MCD_OK) {
            ps1_fatal("card: sector %d refused by the image core", sector);
        }
        c->generation++;
        if (sector == 0) {
            c->frame0_written = 1;
        }
        if (waived) {
            c->changed = 0;
        }
        s.hw_r = CM_EV_IOE;
    }
    apply(m, s);
    return 1;
}

void cm_new_card(CardModel *m) {
    m->pending = 1;                              /* [M] no event, no return value */
}

/* [M] `_card_clear` is `_new_card`, then `_card_write(chan, 63, 0)`: sector 63 gets the 128 bytes at RAM address 0, which the caller passes. */
int cm_card_clear(CardModel *m, int chan, const uint8_t *frame) {
    cm_new_card(m);
    return cm_card_write(m, chan, 63, frame);
}

/* ---- the file calls ----------------------------------------------------------------------------------------------------------------- */

/* The file calls' event sets: a call that operates the card does the four software resets (the vector), the four hardware resets, then delivers
 * its HW completion; `close`, `nextfile` and a refused read or write do the software resets alone [M: the kb lines, and no HW store at all in the
 * refused read/write steps]. The SW IOE a create and a write deliver along the way ends busy again (the resets at the end of the call), so it is
 * in no R set [M]. */
static EvSet file_op(const CardSlot *c) {
    EvSet s = {1, 1, 0, CM_EV_IOE};

    if (c->img == NULL) {
        s.hw_r = CM_EV_TIMEOUT;
    }
    return s;
}

static const EvSet sw_only = {1, 0, 0, 0};

static int alloc_fd(CardModel *m) {
    uint32_t i;

    for (i = CARD_FD_FIRST; i < CARD_FDS; i++) {
        if (!m->fd[i].used) {
            return (int)i;
        }
    }
    return -1;
}

int cm_open(CardModel *m, const char *name, uint32_t flags) {
    uint32_t slot;
    const char *rest;
    CardSlot *c;
    int fd, ret = -1;
    EvSet s;

    if (!parse_dev(name, &slot, &rest)) {
        return -1;                               /* [A] not one of our devices: nothing happens */
    }
    if (flags & 0x8000u) {
        ps1_fatal("card: open with the asynchronous flag (0x8000) is not modelled; the game does not use it");
    }
    c = &m->slot[slot];
    s = file_op(c);
    if (!(flags & 0x200u) && refused_by_pending(m, c)) {
        take_pending(m);                         /* [M: nfed] the refused call used the waiver up */
        apply(m, s);
        return -1;                               /* [M] refused, the flag stays */
    }
    take_pending(m);
    if (c->img != NULL) {
        fd = alloc_fd(m);
        if (flags & 0x200u) {
            uint32_t first;

            /* create: `blocks` in the high half; a full descriptor table is checked first so nothing is created that cannot be opened [A] */
            if (fd >= 0 && mcd_create(c->img, rest, flags >> 16, &first) == MCD_OK) {
                /* Reallocation must not inherit a deleted slot's metadata. */
                if (c->player_card && card20_save_block(c->img, first))
                    memset(c->img + first * MCD_BLOCK + CARD20_IMAGE, 0, MCD_BLOCK - CARD20_IMAGE);
                c->generation++;
                m->fd[fd] = (CardFd){1, slot, first, 0, (flags & 3u) != 0 ? (flags & 3u) : 2u};
                ret = fd;
            }
        } else if (fd >= 0) {
            McdEntry e;

            if (mcd_find(c->img, rest, &e) == MCD_OK) {
                m->fd[fd] = (CardFd){1, slot, e.block, 0, flags & 3u};
                ret = fd;
                c->changed = 0;                  /* [M: nfp, nfr] the first successful open of an existing file drops the change flag */
            }
        }
    }
    apply(m, s);
    return ret;
}

static CardFd *fd_of(CardModel *m, int fd) {
    if (fd < (int)CARD_FD_FIRST || fd >= (int)CARD_FDS || !m->fd[fd].used) {
        return NULL;
    }
    return &m->fd[fd];
}

/* [M] returns the descriptor; no hardware, the four software resets. A descriptor that is not open: -1 and nothing at all (no event, no reset). */
int cm_close(CardModel *m, int fd) {
    CardFd *f = fd_of(m, fd);

    if (f == NULL) {
        return -1;
    }
    f->used = 0;
    apply(m, sw_only);
    return fd;
}

/* [M] n on success, with the card operated (HW IOE). A read that starts at or after the file's end is -1, with the software resets alone (no HW
 * store); a read that starts inside and runs past the end is refused the same way (the documented deviation of the core: the original returns
 * the full count and runs on into other blocks). A bad descriptor: -1 and nothing. The position advances by the bytes moved. [A] a negative
 * count is refused like the past-the-end case; the mode the file was opened with is not enforced. */
int cm_read(CardModel *m, int fd, uint8_t *dst, int n) {
    CardFd *f = fd_of(m, fd);
    CardSlot *c;

    if (f == NULL) {
        return -1;
    }
    c = &m->slot[f->slot];
    if (n < 0 || dst == NULL || c->img == NULL || mcd_file_read(c->img, f->first_block, f->pos, dst, (uint32_t)n) != MCD_OK) {
        apply(m, sw_only);
        return -1;
    }
    if (!f->pos && n == CARD20_IMAGE && card20_save_block(c->img, f->first_block)) {
        pc_timer_stage(dst, c->player_card ? c->img + f->first_block * MCD_BLOCK : NULL);
    }
    f->pos += (uint32_t)n;
    take_pending(m);
    apply(m, file_op(c));
    return n;
}

int cm_write(CardModel *m, int fd, const uint8_t *src, int n) {
    CardFd *f = fd_of(m, fd);
    CardSlot *c;

    if (f == NULL) {
        return -1;
    }
    c = &m->slot[f->slot];
    Card20Extra extra;
    uint8_t *save = NULL;
    if (c->player_card && c->img && !f->pos && n == CARD20_IMAGE && card20_save_block(c->img, f->first_block)) {
        save = c->img + f->first_block * MCD_BLOCK;
    }
    if (n < 0 || src == NULL || c->img == NULL || mcd_file_write(c->img, f->first_block, f->pos, src, (uint32_t)n) != MCD_OK) {
        apply(m, sw_only);
        return -1;
    }
    if (save) {
        if (pc_timer_save(&extra)) card20_seal(save, extra);
        else memset(save + CARD20_IMAGE, 0, MCD_BLOCK - CARD20_IMAGE);
    }
    c->generation++;
    f->pos += (uint32_t)n;
    take_pending(m);
    apply(m, file_op(c));
    return n;
}

/* [M] returns 1, also for an empty slot (it takes 108 vblanks and delivers HW TIMEOUT there). Writes frames 0..35 and nothing else, so the
 * data blocks keep what they held (the core's mcd_format). The change flag and the open descriptors are left alone [A]. */
int cm_format(CardModel *m, const char *dev) {
    uint32_t slot;
    const char *rest;
    CardSlot *c;
    EvSet s;

    if (!parse_dev(dev, &slot, &rest)) {
        return 0;                                /* [A] */
    }
    c = &m->slot[slot];
    s = file_op(c);
    take_pending(m);
    if (c->img != NULL) {
        mcd_format(c->img);
        c->generation++;
    }
    apply(m, s);
    return 1;
}

int cm_firstfile(CardModel *m, const char *pattern, uint8_t *entry) {
    uint32_t slot;
    const char *rest;
    CardSlot *c;
    McdEntry e;
    int found = 0;
    EvSet s;

    m->iter_active = 0;
    if (!parse_dev(pattern, &slot, &rest)) {
        return 0;                                /* [A] */
    }
    c = &m->slot[slot];
    s = file_op(c);
    if (refused_by_pending(m, c)) {
        take_pending(m);                         /* [M: nfcd] the refused call used the waiver up */
        apply(m, s);
        return 0;                                /* [M] refused, the flag stays */
    }
    take_pending(m);
    if (c->img != NULL && mcd_first(c->img, rest, &m->iter, &e) == MCD_OK) {
        mcd_direntry(entry, &e);
        m->iter_slot = slot;
        m->iter_active = 1;
        found = 1;
        c->changed = 0;                          /* [M: nfb] the first successful firstfile drops the change flag */
    }
    apply(m, s);
    return found;
}

/* [M] no hardware, the four software resets, also for the call that finds nothing; a call that returns 0 leaves the buffer as it was. There is one
 * search, started by the last firstfile that found something [A] (an ended search, or one on a card that was taken out, finds nothing). */
int cm_nextfile(CardModel *m, uint8_t *entry) {
    McdEntry e;
    int found = 0;

    if (m->iter_active) {
        const CardSlot *c = &m->slot[m->iter_slot];

        if (c->img != NULL && mcd_next(c->img, &m->iter, &e) == MCD_OK) {
            mcd_direntry(entry, &e);
            found = 1;
        } else {
            m->iter_active = 0;
        }
    }
    apply(m, sw_only);
    return found;
}
