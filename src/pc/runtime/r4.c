/* R4: the PS1-address-to-native-function table (docs/pc-port/closure.md, "R4 table"). The table is generated per build
 * (tools/pc/closure.py) and installed by the entry program; without one every lookup aborts, as it did before the table existed.
 * The overlays' tables (docs/pc-port/closure.md, "Overlays") are a second, optional install: an address in a window is looked up in the table of
 * the overlay whose id is the word at the window's first address. */
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>

static const Ps1FnTable *table;
static const Ps1OvlSet *overlays;
static const Ps1FnTwin *twins;
static u32 ntwins;

void pc_r4_install(const Ps1FnTable *t) {
    table = t;
}

void pc_r4_install_overlays(const Ps1OvlSet *set) {
    overlays = set;
}

/* the index of the last entry of `t` whose address is <= addr, -1 when there is none */
static long floor_index(const Ps1FnTable *t, u32 addr) {
    long lo = 0, hi = (long)t->count - 1, found = -1;

    while (lo <= hi) {
        long mid = lo + (hi - lo) / 2;

        if (t->entries[mid].addr <= addr) {
            found = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return found;
}

/* the overlay window that holds addr, or NULL (no overlay tables installed, or an address in none of the windows) */
static const Ps1OvlWindow *window_of(u32 addr) {
    u32 i;

    if (overlays == NULL) {
        return NULL;
    }
    for (i = 0; i < overlays->count; i++) {
        if (addr >= overlays->windows[i].base && addr < overlays->windows[i].end) {
            return &overlays->windows[i];
        }
    }
    return NULL;
}

/* the word at the window's first address: the id of the chunk whose bytes are resident there (0: nothing). It identifies the resident
 * bytes; it does not prove that a load completed or that the contents are current: [A] the game calls into a window only after the
 * load of the chunk there has finished (docs/pc-port/closure.md, "Overlays"). */
static u32 loaded_word(const Ps1OvlWindow *w) {
    return *PS1_P(const u32, w->base);
}

static const Ps1OvlTable *loaded_overlay(const Ps1OvlWindow *w, u32 word) {
    u32 i;

    for (i = 0; i < w->count; i++) {
        if (w->ovl[i].tag == word) {
            return &w->ovl[i];
        }
    }
    return NULL;
}

const char *pc_r4_name(u32 addr) {
    u32 i;
    long k;
    const Ps1OvlWindow *w;

    if (table == NULL) {
        return NULL;
    }
    k = floor_index(table, addr);
    if (k >= 0 && table->entries[k].addr == addr) {
        return table->names[k];
    }
    w = window_of(addr);
    if (w != NULL) {
        const Ps1OvlTable *o = loaded_overlay(w, loaded_word(w));

        if (o != NULL) {
            k = floor_index(o->table, addr);
            if (k >= 0 && o->table->entries[k].addr == addr) {
                return o->table->names[k];
            }
        }
        return NULL;
    }
    for (i = 0; i < table->lib_count; i++) {
        if (table->lib[i].addr == addr) {
            return table->lib[i].name;
        }
    }
    return NULL;
}

/* an address in an overlay window that the main table does not know: finds the table of the overlay loaded there, or aborts saying why not */
static void (*overlay_fn(const Ps1OvlWindow *w, u32 addr))(void) {
    u32 word = loaded_word(w), i;
    const Ps1OvlTable *o;
    long k;

    if (word == 0) {
        ps1_fatal("pc_ps1_fn: 0x%08X is in the overlay window 0x%08X, which has nothing loaded (its first word is 0)", addr, w->base);
    }
    o = loaded_overlay(w, word);
    if (o == NULL) {
        ps1_fatal("pc_ps1_fn: 0x%08X is in the overlay window 0x%08X, which holds the id 0x%08X: no overlay table has that id "
                  "(%u overlay(s) are linked there; the first is %s, id 0x%08X)", addr, w->base, word, w->count,
                  w->count ? w->ovl[0].id : "-", w->count ? w->ovl[0].tag : 0u);
    }
    k = floor_index(o->table, addr);
    if (k >= 0 && o->table->entries[k].addr == addr) {
        return o->table->entries[k].fn;
    }
    i = (u32)(k + 1);
    {
        const char *below = k >= 0 ? o->table->names[k] : "-";
        const char *above = i < o->table->count ? o->table->names[i] : "-";

        ps1_fatal("pc_ps1_fn: R4: 0x%08X is not a function entry of overlay %s (id 0x%08X, window 0x%08X; nearest: %s below, %s above)", addr,
                  o->id, word, w->base, below, above);
    }
}

void (*pc_ps1_fn(u32 addr))(void) {
    long k;
    const char *lib;
    const Ps1OvlWindow *w;

    if (table == NULL) {
        ps1_fatal("pc_ps1_fn: R4: no native function registered for PS1 address 0x%08X", addr);
    }
    k = floor_index(table, addr);
    if (k >= 0 && table->entries[k].addr == addr) {
        return table->entries[k].fn;
    }
    if (addr >= PS1_OVL_WINDOW_FIRST && addr - PS1_KSEG0_BASE < PS1_RAM_SIZE) {
        if (overlays == NULL) {
            ps1_fatal("pc_ps1_fn: 0x%08X is in an overlay window: no overlay tables are installed (pc_r4_install_overlays)", addr);
        }
        w = window_of(addr);
        if (w == NULL) {
            ps1_fatal("pc_ps1_fn: 0x%08X is above the first overlay window (0x%08X) but in none of the %u windows", addr,
                      PS1_OVL_WINDOW_FIRST, overlays->count);
        }
        return overlay_fn(w, addr);
    }
    lib = pc_r4_name(addr);
    if (lib != NULL) {
        ps1_fatal("pc_ps1_fn: 0x%08X is the Psy-Q library function %s, which has no HLE", addr, lib);
    }
    {
        const char *below = k >= 0 ? table->names[k] : "-";
        const char *above = k + 1 < (long)table->count ? table->names[k + 1] : "-";

        ps1_fatal("pc_ps1_fn: R4: 0x%08X is not a function entry (nearest: %s below, %s above)", addr, below, above);
    }
}

void pc_r4_install_twins(const Ps1FnTwin *t, u32 count) {
    twins = t;
    ntwins = t != NULL ? count : 0;
}

void (*pc_ps1_fn_as(u32 addr, u32 kind))(void) {
    void (*fn)(void) = pc_ps1_fn(addr);
    u32 i;

    if (kind != 0) {
        for (i = 0; i < ntwins; i++) {
            if (twins[i].fn == fn && twins[i].kind == kind) {
                return twins[i].twin;
            }
        }
    }
    return fn;
}

static long find_fn(const Ps1FnTable *t, void (*fn)(void)) {
    u32 i;

    for (i = 0; i < t->count; i++) {
        if (t->entries[i].fn == fn) {
            return (long)i;
        }
    }
    return -1;
}

u32 pc_ps1_fn_addr(void (*fn)(void)) {
    long i;
    u32 w, o;

    if (table == NULL) {
        ps1_fatal("pc_ps1_fn_addr: R4: no function table installed (function %p)", (void *)fn);
    }
    i = find_fn(table, fn);
    if (i >= 0) {
        return table->entries[i].addr;
    }
    /* an overlay's function: its prefixed definition is its own, so the pointer says which overlay it is, loaded or not */
    for (w = 0; overlays != NULL && w < overlays->count; w++) {
        for (o = 0; o < overlays->windows[w].count; o++) {
            const Ps1FnTable *t = overlays->windows[w].ovl[o].table;

            i = find_fn(t, fn);
            if (i >= 0) {
                return t->entries[i].addr;
            }
        }
    }
    ps1_fatal("pc_ps1_fn_addr: R4: function %p is not in the table", (void *)fn);
}

/* the entry of `t` whose function pointer is the nearest at or below h, if nearer than `best` */
static void nearest(const Ps1FnTable *t, uintptr_t h, uintptr_t *best, const char **name, int *have) {
    u32 i;

    for (i = 0; i < t->count; i++) {
        uintptr_t f = (uintptr_t)t->entries[i].fn;

        if (f <= h && (!*have || f > *best)) {
            *best = f;
            *name = t->names[i];
            *have = 1;
        }
    }
}

const char *pc_r4_host_name(const void *host, u32 *offset) {
    uintptr_t best = 0, h = (uintptr_t)host;
    const char *name = NULL;
    u32 w, o;
    int have = 0;

    if (table == NULL) {
        return NULL;
    }
    nearest(table, h, &best, &name, &have);
    for (w = 0; overlays != NULL && w < overlays->count; w++) {
        for (o = 0; o < overlays->windows[w].count; o++) {
            nearest(overlays->windows[w].ovl[o].table, h, &best, &name, &have);
        }
    }
    if (!have || h - best > 0x4000) {
        return NULL;
    }
    *offset = (u32)(h - best);
    return name;
}
