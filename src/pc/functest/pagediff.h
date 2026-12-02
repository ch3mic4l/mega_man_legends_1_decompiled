/* Changed-page images for the whole-memory equivalence tests (no game data; m7-ftcap1). The same value as fullmem.h's FmImg (the complete RAM, ps1ram, 2 MiB, and the complete
 * scratchpad, g_scratch), held as the difference from an entry image: the entry RAM's address, the list of the 4 KiB pages whose bytes differ from it with their contents, and the
 * whole scratchpad. pd_take() replaces the pair fm_save(result) + fm_load(entry): a page of ps1ram that differs from the entry's is copied into the image and put back from the entry,
 * then the scratchpad is copied and put back. Afterwards ps1ram and g_scratch equal the entry again, byte for byte, just as after fm_load(entry).
 *
 * Why two such images are equal exactly when the full images are: both are taken against the same entry bytes (pd_equal() checks the address; the caller keeps the entry unchanged
 * in between). A page in neither list equals the entry in both results; a page in one list only differs from the entry in that result and equals it in the other, so the full
 * images differ there; a page in both lists is compared byte for byte; the scratchpads are compared whole. pd_expand() rebuilds the full image for the cold paths.
 *
 * Which pages pd_take() compares. Without tracking: all 512 (memcmp, every byte of the 2 MiB). With tracking (the default where it is available): only the marked pages, and
 * that is exact too. pd_epoch(ref) makes ps1ram equal to `ref`. With a new `ref` it copies all 2 MiB, makes every page read-only (mprotect; ps1ram is 4096-aligned,
 * runtime/ps1ram.c) and clears the marks. The first store into a read-only page, by any code (the C under test, a model, a double, a fixture, libc's memcpy), faults; the SIGSEGV
 * handler marks the page and makes it writable, and the store is retried. A marked page stays marked and writable until the next new `ref`: pd_epoch() with the same `ref` again
 * copies back only the marked pages that differ from it, and every take compares them. So an unmarked page has not been stored to since the tracking began with this `ref`, and
 * holds `ref`'s bytes, the same bytes as in any entry image copied from ps1ram since (pd_snap(): it records the entry and its epoch, and pd_take() refuses an entry of another
 * epoch); it needs no comparison. A caller that changes `ref`'s bytes calls pd_ref_changed() first; one that changes an image in place that it compares with ps1ram marks those
 * pages (pd_mark). A fault anywhere else is not ours: the handler puts the previous SIGSEGV action back and returns, so the access faults again into it (ASan's report, or the
 * default), and pd_end() fails the test. The controls: every PD_AUDIT-th tracked pd_take() also compares all 512 pages and checks that every page that differs is marked; a new
 * `ref` and every PD_AUDIT-th epoch store into the highest unmarked page (its own value), which must fault and be marked. FT_PAGEDIFF=scan in the environment turns tracking off
 * (the full scan everywhere, for an A/B run); so does an mprotect or sigaction that fails. pd_end() ends tracking (every page writable, the previous action back); a test calls it
 * before it returns. */
#ifndef PAGEDIFF_H
#define PAGEDIFF_H

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "functest.h"

#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#define PD_PAGE 0x1000u
#define PD_NPAGE (PS1_RAM_SIZE / PD_PAGE)
#define PD_AUDIT 64u

typedef struct {
    const u8 *eram; /* the entry RAM image the result is held against */
    u32 n;          /* the number of changed pages */
    u16 pg[PD_NPAGE];
    u8 data[PD_NPAGE][PD_PAGE]; /* data[k]: the result's bytes of page pg[k] */
    u8 scr[PS1_SCRATCH_SIZE];
} PdImg;

/* ---- the write tracking ---- */
static volatile sig_atomic_t pd_on;      /* an epoch is running: unmarked pages are read-only */
static volatile u8 pd_dirty[PD_NPAGE];   /* the pages stored to since the epoch began */
static volatile sig_atomic_t pd_foreign; /* a fault that was not ours was passed on */
static struct sigaction pd_old; /* the SIGSEGV action before ours, while pd_installed */
static int pd_installed;
static int pd_mode = -1; /* -1 not decided, 0 full scans, 1 tracking */
static u32 pd_epoch_no, pd_takes, pd_audits;
static const u8 *pd_snap_ram, *pd_epoch_ref;
static u32 pd_snap_epoch;

static __attribute__((unused)) void pd_handler(int sig, siginfo_t *si, void *uc) {
    uintptr_t a = (uintptr_t)si->si_addr, lo = (uintptr_t)ps1ram;

    (void)uc;
    if (pd_on && a >= lo && a < lo + PS1_RAM_SIZE) {
        u32 p = (u32)((a - lo) / PD_PAGE);

        if (!pd_dirty[p] && mprotect(ps1ram + p * PD_PAGE, PD_PAGE, PROT_READ | PROT_WRITE) == 0) {
            pd_dirty[p] = 1;
            return;
        }
    }
    pd_foreign = 1;
    pd_installed = 0;
    sigaction(sig, &pd_old, NULL); /* not ours: the access faults again into the previous action */
}

static __attribute__((unused)) int pd_tracking(void) {
    if (pd_mode < 0) {
        const char *e = getenv("FT_PAGEDIFF");

        pd_mode = (e != NULL && strcmp(e, "scan") == 0) ? 0 : 1;
    }
    return pd_mode == 1;
}

/* every page writable, the previous SIGSEGV action back */
static __attribute__((unused)) void pd_end(void) {
    if (pd_on) {
        pd_on = 0;
        FT_CHECK(mprotect(ps1ram, PS1_RAM_SIZE, PROT_READ | PROT_WRITE) == 0);
    }
    if (pd_installed) {
        sigaction(SIGSEGV, &pd_old, NULL);
        pd_installed = 0;
    }
    pd_epoch_ref = NULL;
    FT_CHECK(pd_foreign == 0);
}

/* a new epoch with ps1ram equal to `ref` (the pages that differ are copied from it) */
static __attribute__((unused)) void pd_epoch(const u8 *ref) {
    u32 p;

    pd_epoch_no++;
    if (pd_on && ref == pd_epoch_ref) {
        /* the same `ref` as the running tracking: the unmarked pages still equal it; a marked page that differs is copied back and stays marked and writable (it is compared
         * on every take, so it needs no new fault) */
        for (p = 0; p < PD_NPAGE; p++) {
            if (pd_dirty[p] && memcmp(ps1ram + p * PD_PAGE, ref + p * PD_PAGE, PD_PAGE) != 0) {
                memcpy(ps1ram + p * PD_PAGE, ref + p * PD_PAGE, PD_PAGE);
            }
        }
        if (pd_epoch_no % PD_AUDIT != 1) {
            return;
        }
    } else {
        if (pd_on) {
            FT_CHECK(mprotect(ps1ram, PS1_RAM_SIZE, PROT_READ | PROT_WRITE) == 0);
            pd_on = 0;
        }
        memcpy(ps1ram, ref, PS1_RAM_SIZE);
        pd_epoch_ref = ref;
        if (!pd_tracking()) {
            return;
        }
        if (!pd_installed) {
            struct sigaction sa;

            memset(&sa, 0, sizeof(sa));
            sa.sa_sigaction = pd_handler;
            sa.sa_flags = SA_SIGINFO | SA_NODEFER | SA_ONSTACK;
            sigemptyset(&sa.sa_mask);
            if (sigaction(SIGSEGV, &sa, &pd_old) != 0) {
                pd_mode = 0;
                return;
            }
            pd_installed = 1;
        }
        if (mprotect(ps1ram, PS1_RAM_SIZE, PROT_READ) != 0) {
            pd_mode = 0;
            return;
        }
        memset((void *)pd_dirty, 0, sizeof(pd_dirty));
        pd_on = 1;
    }
    /* the live control (at a new `ref` and every PD_AUDIT-th epoch): a store into an unmarked page faults and is marked; the highest unmarked page, stored with its own value
     * and then read-only and unmarked again */
    for (p = PD_NPAGE; p-- > 0;) {
        if (!pd_dirty[p]) {
            volatile u8 *b = ps1ram + p * PD_PAGE;

            *b = *b;
            FT_CHECK(pd_dirty[p] == 1 && mprotect(ps1ram + p * PD_PAGE, PD_PAGE, PROT_READ) == 0);
            pd_dirty[p] = 0;
            break;
        }
    }
}

/* the pages of RAM [off, off + len) marked (and writable) for the rest of the tracking: for an image the caller changes in place there (screenfix.h's shadow), so that
 * the unmarked pages keep equal in ps1ram and the image */
static __attribute__((unused)) void pd_mark(u32 off, u32 len) {
    u32 p;

    if (!pd_on || len == 0) {
        return;
    }
    for (p = off / PD_PAGE; p <= (off + len - 1u) / PD_PAGE && p < PD_NPAGE; p++) {
        if (!pd_dirty[p]) {
            FT_CHECK(mprotect(ps1ram + p * PD_PAGE, PD_PAGE, PROT_READ | PROT_WRITE) == 0);
            pd_dirty[p] = 1;
        }
    }
}

/* the next pd_epoch() copies all 2 MiB: the caller changed the bytes of the image it passes as `ref` */
static __attribute__((unused)) void pd_ref_changed(void) {
    pd_epoch_ref = NULL;
}

/* the entry image: ps1ram and g_scratch copied into eram/escr, in the current epoch */
static __attribute__((unused)) void pd_snap(u8 *eram, u8 *escr) {
    memcpy(eram, ps1ram, PS1_RAM_SIZE);
    memcpy(escr, g_scratch, PS1_SCRATCH_SIZE);
    pd_snap_ram = eram;
    pd_snap_epoch = pd_epoch_no;
}

static __attribute__((unused)) void pd_take_page(PdImg *d, u32 p, const u8 *eram) {
    u8 *live = ps1ram + p * PD_PAGE;
    const u8 *ent = eram + p * PD_PAGE;

    if (memcmp(live, ent, PD_PAGE) != 0) {
        d->pg[d->n] = (u16)p;
        memcpy(d->data[d->n], live, PD_PAGE);
        memcpy(live, ent, PD_PAGE);
        d->n++;
    }
}

/* the result in ps1ram/g_scratch into `d` (against the entry `eram`/`escr`), and both put back to the entry */
static __attribute__((unused)) void pd_take(PdImg *d, const u8 *eram, const u8 *escr) {
    u32 p;

    d->eram = eram;
    d->n = 0;
    if (pd_on) {
        if (eram != pd_snap_ram || pd_snap_epoch != pd_epoch_no) { /* the entry was copied in this epoch (checked on every take; counted as a check only when it fails) */
            FT_CHECK(eram == pd_snap_ram && pd_snap_epoch == pd_epoch_no);
        }
        if (++pd_takes % PD_AUDIT == 1) {
            /* the audit: the pages that differ, found by the full scan, are all marked */
            int unmarked = 0;

            for (p = 0; p < PD_NPAGE; p++) {
                if (!pd_dirty[p] && memcmp(ps1ram + p * PD_PAGE, eram + p * PD_PAGE, PD_PAGE) != 0) {
                    unmarked++;
                }
            }
            FT_CHECK(unmarked == 0);
            pd_audits++;
        }
        for (p = 0; p < PD_NPAGE; p++) {
            if (pd_dirty[p]) {
                pd_take_page(d, p, eram);
            }
        }
    } else {
        for (p = 0; p < PD_NPAGE; p++) {
            pd_take_page(d, p, eram);
        }
    }
    memcpy(d->scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(g_scratch, escr, PS1_SCRATCH_SIZE);
}

/* 1 when the two full images are equal (see the header for why this is exact) */
static __attribute__((unused)) int pd_equal(const PdImg *a, const PdImg *b) {
    if (a->eram != b->eram) {
        FT_CHECK(a->eram == b->eram);
        return 0;
    }
    return a->n == b->n && memcmp(a->pg, b->pg, a->n * sizeof(a->pg[0])) == 0 && memcmp(a->data, b->data, (size_t)a->n * PD_PAGE) == 0 &&
           memcmp(a->scr, b->scr, PS1_SCRATCH_SIZE) == 0;
}

/* the full RAM image of `d` into `ram` (2 MiB) and its scratchpad into `scr` */
static __attribute__((unused)) void pd_expand(u8 *ram, u8 *scr, const PdImg *d) {
    u32 k;

    if (ram != d->eram) {
        memcpy(ram, d->eram, PS1_RAM_SIZE);
    }
    for (k = 0; k < d->n; k++) {
        memcpy(ram + (u32)d->pg[k] * PD_PAGE, d->data[k], PD_PAGE);
    }
    memcpy(scr, d->scr, PS1_SCRATCH_SIZE);
}

#endif
