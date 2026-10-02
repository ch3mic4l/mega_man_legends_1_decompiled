#ifndef PS1PTR_H
#define PS1PTR_H

#include "common.h"

/* PS1 addresses in data (docs/PLAN.md section 2.7, conventions C1-C2). An address that the game reads verbatim
 * from the disc or the EXE (a field of a chunk, a table entry) is a `u32` field on both platforms, never a
 * `T *`: on the PC build a pointer is 8 bytes and the data keeps its PS1 layout. Code follows such an address
 * with PS1_P(T, v), and turns a pointer to an object in the PS1 RAM image back into the 4-byte address with
 * PS1_A(p).
 *
 * PS1 (the build `make check` proves): exactly the casts the code has today, so a macro costs no byte.
 * VERSION_PC: through ps1_to_host / ps1_from_host, declared here and defined by the PC build skeleton (M6 task
 * 2, src/pc/): they map a PS1 RAM or scratchpad address into the host-side image and back. */

#ifdef VERSION_PC

void *ps1_to_host(u32 addr);
u32 ps1_from_host(const void *p);

#define PS1_P(T, v) ((T *)ps1_to_host((u32)(v)))
#define PS1_A(p) ps1_from_host((const void *)(p))

#else

#define PS1_P(T, v) ((T *)(v))
#define PS1_A(p) ((u32)(p))

#endif

#endif /* PS1PTR_H */
