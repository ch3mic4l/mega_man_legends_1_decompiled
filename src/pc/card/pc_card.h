#ifndef PC_CARD_PC_CARD_H
#define PC_CARD_PC_CARD_H

/* The memory-card HLE's own interface (src/pc/psyq/libcard.c; docs/pc-port.md, "Memory card", "T3: operation model and HLE"): what the
 * program, the tests and (T4) the host layer see. The game goes through include/psyq/libapi.h and libcard.h only. */

#include "card_model.h"

/* The card model the BIOS calls run on. Static; pc_card_reset gives it no card in either slot, nothing open and the kernel as its event sink. */
void pc_card_reset(void);
CardModel *pc_card_model(void);

/* A card (an image of MCD_SIZE bytes, the caller's: it must outlive the run) into slot 0 or 1, or out (NULL). See cm_attach. Until T4 the program
 * attaches an in-memory fresh card to slot 0 and nothing to slot 1; no card is ever read from or written to a host file. */
void pc_card_attach(uint32_t slot, uint8_t *img);

/* The event sink: the kernel's DeliverEvent, UnDeliverEvent and internal reset by default. A test installs a recording sink that forwards to
 * pc_card_default_sink()'s functions; pc_card_set_sink(NULL) restores the default. */
const CardSink *pc_card_default_sink(void);
void pc_card_set_sink(const CardSink *sink);

#endif /* PC_CARD_PC_CARD_H */
