#ifndef PC_CARD20_H
#define PC_CARD20_H

#include "mcd.h"

#define CARD20_IMAGE 0x1F00u
#define CARD20_IMPORTED 1u
#define CARD20_MENU 2u

typedef struct {
    uint32_t flags;
    uint64_t milliseconds;
} Card20Extra;

/* One 8192-byte block. Invalid or stale records return zero and clear out. */
int card20_read(const uint8_t *block, Card20Extra *out);
void card20_seal(uint8_t *block, Card20Extra extra);
int card20_slot_time(const uint8_t *img, unsigned slot, Card20Extra *out);
int card20_save_block(const uint8_t *img, uint32_t block);
void card20_mark_imports(uint8_t *img);

/* Slots 0..4, distinct raw card buffers. No mutation on error. The caller
 * publishes the changed destination as one card, just like a game write. */
McdResult card20_copy(const uint8_t *src, unsigned from, uint8_t *dst, unsigned to, int overwrite);

/* The configured path always names the import source. */
int card20_path(const char *source, char *dest, size_t size);

#endif
