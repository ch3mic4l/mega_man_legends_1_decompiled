#ifndef PC_GPU_FRAMEDUMP_H
#define PC_GPU_FRAMEDUMP_H

#include "display.h"
#include "outpath.h"

#include <limits.h>
#include <stddef.h>

/* A PNG of the display area written to a confined path (docs/pc-port.md, "Video"; the rules of src/pc/runtime/outpath.h: under
 * <repository root>/build, no symbolic link, no truncating a link or a hard-linked file). A destination is looked at when it is made
 * (a problem is a setup error before the game starts: it must be absent or a plain file with one link) and again when it is written
 * (twice: before the temporary file is made and just before the rename), and must still be the same file. Nothing but the destination
 * itself is ever replaced: the picture goes to a uniquely named, exclusively created temporary file in the destination's directory
 * (outpath.h), fsync'd, then renamed over it; a failed write removes that temporary and leaves the destination. */

typedef struct {
    char path[PATH_MAX];
    char dir[PATH_MAX];
    char root[PATH_MAX];
    PcOutState state;           /* the destination as first seen, then as last written */
} PcFrameTarget;

/* The `n` destinations `files` (each absolute, or relative to `root`, the repository's), all validated before anything is created, opened,
 * truncated or removed; then no two may be the same normalised path (names starting with PC_OUT_TMP_PREFIX are refused, so no destination
 * can be a temporary); then each directory is tried with a file made and removed again. 0, or -1 with a message, and *which the index of
 * the destination at fault (the later one of a duplicate pair). */
int pc_frametargets_open(PcFrameTarget *t, int n, const char *root, const char *const *files, int *which, char *err, size_t err_size);

/* One destination: pc_frametargets_open with n == 1. */
int pc_frametarget_open(PcFrameTarget *t, const char *root, const char *file, char *err, size_t err_size);

/* Writes the area `a` of `vram` as `t`->path. 0, or -1 with a message. */
int pc_frametarget_write(PcFrameTarget *t, const u16 *vram, const PcDisplayArea *a, char *err, size_t err_size);

#endif /* PC_GPU_FRAMEDUMP_H */
