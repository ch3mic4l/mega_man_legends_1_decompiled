#ifndef PC_R4_H
#define PC_R4_H

#include "common.h"

/* The function table behind pc_ps1_fn / pc_ps1_fn_addr (risk R4; docs/pc-port.md, "R4 table"). tools/pc/closure.py generates the one
 * for main (`pc_r4_main`, build/pc/closure/r4_main.c): every game function of main.elf, its PS1 address and the native function that
 * answers for it (the C definition or the `pc_missing_func` stub), sorted by address. The entry program installs it once; a program
 * that installs none keeps the default: pc_ps1_fn aborts with the address. Overlay tables (`ovl_<id>_fns`) are a later task; an address in
 * an overlay window aborts with a message that says so. */
typedef struct {
    u32 addr;
    void (*fn)(void);
} Ps1FnEntry;

/* a library function of main without an HLE: not callable here, named so that a miss on its address can say what it is */
typedef struct {
    u32 addr;
    const char *name;
} Ps1FnLib;

typedef struct {
    const Ps1FnEntry *entries;    /* sorted by addr, no repeats */
    const char *const *names;     /* names[i] is entries[i]'s function */
    u32 count;
    const Ps1FnLib *lib;          /* sorted by addr; may be NULL with lib_count 0 */
    u32 lib_count;
} Ps1FnTable;

/* Installs `table` (NULL removes it). The table must outlive the program's use of it; it is not copied. */
void pc_r4_install(const Ps1FnTable *table);

/* The name of the function at the PS1 address in the installed table (a library function without an HLE included), NULL when
 * there is none or no table. */
const char *pc_r4_name(u32 addr);

/* Best effort, for the abort messages: the table's function that most likely holds the native code address `host` (the nearest entry
 * whose function pointer lies below it, at most 16 KiB away), its name and the offset; NULL when none. The native code has no sizes: this
 * can name a neighbour when `host` is in another object's code. */
const char *pc_r4_host_name(const void *host, u32 *offset);

#endif /* PC_R4_H */
