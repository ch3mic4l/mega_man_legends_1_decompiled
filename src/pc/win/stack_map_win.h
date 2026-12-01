/* Guarded stack mapping for runtime/coro.c. Win32 types stay in src/pc/win. */
#ifndef PC_STACK_MAP_WIN_H
#define PC_STACK_MAP_WIN_H
#include <stddef.h>
size_t pc_win_stack_page(void);
void *pc_win_stack_map(size_t size, size_t page);
void pc_win_stack_unmap(void *map);
#endif
