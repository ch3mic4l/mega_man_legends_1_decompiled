#ifndef CDRING_H
#define CDRING_H

#include "ps1ptr.h"

typedef struct {
    u8 data[0x800];
} CdSector;

PS1_LAYOUT(CdSector, 0x800);

/* The CD reader fills sector slots. The memory-card code reuses the ring
 * as a byte buffer and checksums its save image a word at a time. */
typedef union {
    CdSector sectors[10];
    u8 bytes[10 * sizeof(CdSector)];
    u32 words[10 * sizeof(CdSector) / sizeof(u32)];
} CdSectorRing;

PS1_LAYOUT(CdSectorRing, 0x5000);

extern CdSectorRing Cd_sector_ring;

#endif
