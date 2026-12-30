#ifndef PSYQ_LIBC_H
#define PSYQ_LIBC_H

#include "common.h"

/* The libc functions of the Psy-Q C library that the C code calls (docs/PLAN.md section 2.7, C4). The PC build takes the host's own
 * declarations for the string functions, so a hand declaration cannot disagree with them (host gcc rejects a conflicting prototype of a
 * builtin).
 * `rand` is not libc's on the PC: the Psy-Q one is the BIOS call A(2Fh), a 32-bit generator the game's stage behaviour depends on
 * (docs/pc-port/bios-random-generator.md, "BIOS random generator"). The game keeps calling `rand`; under VERSION_PC the call is the native name psyq_rand,
 * which no host library exports, and tools/pc/closure.py knows it as the library function's alias (the `ccos` pattern of libgte.h).
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */
#ifdef VERSION_PC
#include <string.h>
#define rand psyq_rand
#else
void *memcpy(void *, const void *, unsigned int);
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
#endif
int rand(void);
int abs(int); /* a builtin of both compilers (inline on the PS1: bgez, negu), not a library call; the host prototype is the same */

#endif /* PSYQ_LIBC_H */
