/* Windows implementation of the existing backtrace API. No Win32 headers leak into game-facing units. */
#ifndef PC_WIN_EXECINFO_H
#define PC_WIN_EXECINFO_H
#include <stddef.h>
int backtrace(void **frames, int depth);
/* Best effort symbol name, including displacement; 0 means unavailable. */
int pc_win_backtrace_name(void *frame, char *name, size_t size);
#endif
