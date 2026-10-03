#ifndef PSYQ_LIBC_H
#define PSYQ_LIBC_H

#include "common.h"

/* The libc functions of the Psy-Q C library that the C code calls (docs/PLAN.md section 2.7, C4). The PC build
 * takes the host's own declarations, so a hand declaration cannot disagree with them (host gcc rejects a
 * conflicting prototype of a builtin).
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

#ifdef VERSION_PC
#include <string.h>
#include <stdlib.h> /* rand: the PC build needs the Psy-Q generator behind it (0..32767), not the host's */
#else
void *memcpy(void *, const void *, unsigned int);
int rand(void);
#endif

#endif /* PSYQ_LIBC_H */
