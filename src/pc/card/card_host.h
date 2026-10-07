#ifndef PC_CARD_CARD_HOST_H
#define PC_CARD_CARD_HOST_H

/* The memory cards' host side (M7 task 19, T4; docs/pc-port.md, "Memory card", "T4: host side"): one raw 131,072-byte image file per card, the
 * card in memory while the game runs, written back to its file when a card call has changed it. Plain C and POSIX, no SDL: the program decides
 * the paths (an SDL front end may resolve a platform's preference directory and pass that; this layer takes explicit paths only, and the
 * default of pc_cardhost_default_path is the XDG one).
 *
 * What a card is: slot 0 is card 1, slot 1 card 2. `pc_cardhost_open` makes the image of a slot and attaches it to the card model
 * (pc_card_attach); the image is this layer's own buffer.
 *   - a file that does not exist is created, as a formatted blank card (mcd_make_fresh: what the measured fresh emulator card is), with its
 *     directories; an existing file must be exactly MCD_SIZE bytes and is loaded as it is (an unformatted card is the game's format screen's
 *     business); the foreign formats (.gme, .vmp, .psv: by name, and by their first bytes when the size is wrong) are refused with a message;
 *   - write-back: at the end of each BIOS card call that changed the image (CardSlot.generation, polled from the call hook of libcard.c, so a
 *     `write` of any length is one write-back, not one per sector): a temporary file `<card>.tmp` in the same directory, fsync, rename over the
 *     card, fsync of the directory. A reader (or a crash, or kill -9) sees the old image or the new one, never a mixture. A failed write-back
 *     is reported once per outage, the card stays dirty and is tried again at the next call and at exit;
 *   - exit and signals: pc_cardhost_install registers an exit function that writes back what is still dirty, and handlers for SIGINT, SIGTERM
 *     and SIGHUP that do the same (not inside a card call: they wait for the call's end) and then die of the signal;
 *   - one instance per card: an exclusive advisory flock on `<card>.lock` (a sidecar, because the rename replaces the card's inode); a second
 *     opener is refused with a message naming the card;
 *   - unwritable file or directory: refused at open, the message names the scratch option;
 *   - scratch: the card is played from memory (a copy of the file if it exists, else a blank card), nothing is created, locked or written, the
 *     changes are discarded and the exit function says so.
 * The functions return 0, or -1 with a one-line message in err (no prefix, no newline). */

#include <stddef.h>
#include <stdint.h>

#include "mcd.h"

#define PC_CARDHOST_SLOTS 2u

/* `${XDG_DATA_HOME:-$HOME/.local/share}/mml-port/cards/card1.mcd` (an XDG_DATA_HOME that is not absolute is ignored, as the XDG rules say) */
int pc_cardhost_default_path(char *out, size_t size, char *err, size_t err_size);

/* The card of `slot` (0 or 1). `path` is the file (NULL only with `scratch`: a blank card in memory); `scratch` as above. Opening a slot twice,
 * or two slots on one file, is an error. */
int pc_cardhost_open(uint32_t slot, const char *path, int scratch, char *err, size_t err_size);

/* The hooks into the BIOS calls, the exit function and the signal handlers (idempotent). Call after the cards are open. */
void pc_cardhost_install(void);

/* Writes back every card that is dirty now (what the exit function does). */
void pc_cardhost_flush(void);

/* Forgets every card: closes the lock files (the locks go with them), detaches the cards from the model. For tests; does not write back. */
void pc_cardhost_close_all(void);

/* what the program and the tests may look at */
int pc_cardhost_is_open(uint32_t slot);
const uint8_t *pc_cardhost_image(uint32_t slot);
const char *pc_cardhost_path(uint32_t slot);        /* the resolved path of a file card, "" for a scratch card without a file */
int pc_cardhost_is_scratch(uint32_t slot);
int pc_cardhost_is_dirty(uint32_t slot);
uint32_t pc_cardhost_writes(uint32_t slot);         /* write-backs that completed */
uint32_t pc_cardhost_discarded(uint32_t slot);      /* scratch: calls whose changes were discarded */

/* Test hook: called at the points of a write-back, step 0 after the temporary file was created, 1 in the middle of its data, 2 after the data,
 * 3 after the fsync, 4 after the rename, 5 after the directory's fsync. A test kills the process in it. NULL removes it. */
#define PC_CARDHOST_STEPS 6
void pc_cardhost_set_step_hook(void (*hook)(int step));

#endif /* PC_CARD_CARD_HOST_H */
