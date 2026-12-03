/* Synthetic-only backing for gtetest.c's invented eight-byte memory-form input.
 * No game loader, RAM snapshot, arena or runtime implementation is linked. */
#include "runtime.h"

u8 ps1ram[PS1_RAM_SIZE];
