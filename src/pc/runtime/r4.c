/* R4: the PS1-address-to-native-function table (docs/pc-port.md, "R4 table"). The table is generated per build
 * (tools/pc/closure.py) and installed by the entry program; without one every lookup aborts, as it did before the table existed. */
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>

static const Ps1FnTable *table;

void pc_r4_install(const Ps1FnTable *t) {
    table = t;
}

/* the index of the last entry whose address is <= addr, -1 when there is none */
static long floor_index(u32 addr) {
    long lo = 0, hi = (long)table->count - 1, found = -1;

    while (lo <= hi) {
        long mid = lo + (hi - lo) / 2;

        if (table->entries[mid].addr <= addr) {
            found = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return found;
}

const char *pc_r4_name(u32 addr) {
    u32 i;
    long k;

    if (table == NULL) {
        return NULL;
    }
    k = floor_index(addr);
    if (k >= 0 && table->entries[k].addr == addr) {
        return table->names[k];
    }
    for (i = 0; i < table->lib_count; i++) {
        if (table->lib[i].addr == addr) {
            return table->lib[i].name;
        }
    }
    return NULL;
}

void (*pc_ps1_fn(u32 addr))(void) {
    long k;
    const char *lib;

    if (table == NULL) {
        ps1_fatal("pc_ps1_fn: R4: no native function registered for PS1 address 0x%08X", addr);
    }
    k = floor_index(addr);
    if (k >= 0 && table->entries[k].addr == addr) {
        return table->entries[k].fn;
    }
    if (addr >= PS1_OVL_WINDOW_FIRST && addr - PS1_KSEG0_BASE < PS1_RAM_SIZE) {
        ps1_fatal("pc_ps1_fn: 0x%08X is in an overlay window: the overlay tables (ovl_<id>_fns) do not exist yet", addr);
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

u32 pc_ps1_fn_addr(void (*fn)(void)) {
    u32 i;

    if (table == NULL) {
        ps1_fatal("pc_ps1_fn_addr: R4: no function table installed (function %p)", (void *)fn);
    }
    for (i = 0; i < table->count; i++) {
        if (table->entries[i].fn == fn) {
            return table->entries[i].addr;
        }
    }
    ps1_fatal("pc_ps1_fn_addr: R4: function %p is not in the table", (void *)fn);
}

const char *pc_r4_host_name(const void *host, u32 *offset) {
    uintptr_t best = 0, h = (uintptr_t)host;
    u32 i, bi = 0;
    int have = 0;

    if (table == NULL) {
        return NULL;
    }
    for (i = 0; i < table->count; i++) {
        uintptr_t f = (uintptr_t)table->entries[i].fn;

        if (f <= h && (!have || f > best)) {
            best = f;
            bi = i;
            have = 1;
        }
    }
    if (!have || h - best > 0x4000) {
        return NULL;
    }
    *offset = (u32)(h - best);
    return table->names[bi];
}
