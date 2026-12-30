#ifndef PC_R4_H
#define PC_R4_H

#include "common.h"

/* The function table behind pc_ps1_fn / pc_ps1_fn_addr (risk R4; docs/pc-port/closure.md, "R4 table"). tools/pc/closure.py generates the one
 * for main (`pc_r4_main`, build/pc/closure/r4_main.c): every game function of main.elf, its PS1 address and the native function that
 * answers for it (the C definition or the `pc_missing_func` stub), sorted by address. The entry program installs it once; a program
 * that installs none keeps the default: pc_ps1_fn aborts with the address. The overlays' tables (one `Ps1FnTable` per overlay, generated
 * into build/pc/closure/r4_ovl.c) are installed the same way (pc_r4_install_overlays) and chosen by the window an address lies in and by
 * the id of the chunk loaded there ("Overlays" below). */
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

/* Overlays (docs/pc-port/closure.md, "Overlays"). All 44 are linked into the program, their symbols prefixed `<id>__` so that the names the windows
 * share cannot clash; no code is loaded into a window (the chunk's bytes are copied into ps1ram as data, code included). Which overlay an
 * address in a window belongs to is the id of the chunk loaded there: the u32 at the window's first address (a chunk's first word is its
 * id, include/memmap.h PS1_STAGE_WINDOW; SUPPORT's is an address inside its own window, its only occupant), read from ps1ram at the call.
 * The names in an overlay's table carry the overlay: "st01:func_80100030". */
typedef struct {
    const char *id;               /* "st01" */
    u32 tag;                      /* the word at the window's first address while this overlay's chunk is loaded; never 0 */
    const Ps1FnTable *table;      /* its game functions at their window addresses (the C definition or the stub); lib is empty */
} Ps1OvlTable;

typedef struct {
    u32 base;                     /* the window's first address (0x80100000) */
    u32 end;                      /* one past its last: the next window's base, or the end of RAM */
    const Ps1OvlTable *ovl;       /* the overlays linked at `base`, tags distinct */
    u32 count;
} Ps1OvlWindow;

typedef struct {
    const Ps1OvlWindow *windows;  /* sorted by base, disjoint */
    u32 count;
} Ps1OvlSet;

/* A typed twin (include/ps1ptr.h, PS1_FN_KIND): `fn` called through a type of kind `kind` is `twin`, a native function of that type with the same
 * (empty) behaviour. Installed like the tables; none installed, pc_ps1_fn_as is pc_ps1_fn. */
typedef struct {
    void (*fn)(void);
    u32 kind;
    void (*twin)(void);
} Ps1FnTwin;

/* Installs `twins` (count entries, not copied; NULL removes them). */
void pc_r4_install_twins(const Ps1FnTwin *twins, u32 count);

/* Installs the overlay tables (NULL removes them). Like pc_r4_install: explicit, not copied, no weak symbols. Without them every address in an
 * overlay window aborts with a message that says so. */
void pc_r4_install_overlays(const Ps1OvlSet *set);

/* The name of the function at the PS1 address in the installed table (a library function without an HLE included), NULL when
 * there is none or no table. An address in an overlay window is looked up in the table of the overlay loaded there ("st01:func_..."). */
const char *pc_r4_name(u32 addr);

/* Best effort, for the abort messages: the function of the main table or of any overlay's table that most likely holds the native code
 * address `host` (the nearest entry whose function pointer lies below it, at most 16 KiB away), its name and the offset; NULL when none.
 * The native code has no sizes: this can name a neighbour when `host` is in another object's code. */
const char *pc_r4_host_name(const void *host, u32 *offset);

#endif /* PC_R4_H */
