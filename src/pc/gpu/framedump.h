#ifndef PC_GPU_FRAMEDUMP_H
#define PC_GPU_FRAMEDUMP_H

#include "display.h"
#include "outpath.h"

#include <limits.h>
#include <stddef.h>

/* A PNG of the display area written to a confined path (docs/pc-port/video.md, "Video"; the rules of src/pc/runtime/outpath.h: under
 * <repository root>/build, no symbolic link, no truncating a link or a hard-linked file). A destination is looked at when it is made
 * (a problem is a setup error before the game starts: it must be absent or a plain file with one link) and again when it is written
 * (twice: before the temporary file is made and just before the rename), and must still be the same file. Nothing but the destination
 * itself is ever replaced: the picture goes to a uniquely named, exclusively created temporary file in the destination's directory
 * (outpath.h), fsync'd, then renamed over it; a failed write removes that temporary and leaves the destination. */

typedef struct {
    char path[PATH_MAX];
    char dir[PATH_MAX];
    char root[PATH_MAX];
    char real[PATH_MAX];        /* the destination behind realpath() of its directory */
    PcOutState state;           /* the destination as first seen, then as last written */
} PcFrameTarget;

/* The `n` destinations `files` (each absolute, or relative to `root`, the repository's), all validated before anything is created, opened,
 * truncated or removed: confined, no names starting with PC_OUT_TMP_PREFIX (so no destination can be a temporary of ours), no two the
 * same file (by either spelling, outpath.h's PcOutName), and none of the `navoid` names in `avoid` (another writer's results,
 * e.g. pc_ramhash_names: a dump must never be one of them, whatever order the writers run in). pc_frametargets_check
 * does exactly that and nothing more; pc_frametargets_open does it, then tries each directory with a file made and removed again.
 * 0, or -1 with a message, and *which the index of the destination at fault (the later one of a duplicate pair). */
int pc_frametargets_check(PcFrameTarget *t, int n, const char *root, const char *const *files, const PcOutName *avoid, int navoid,
                          int *which, char *err, size_t err_size);
int pc_frametargets_open(PcFrameTarget *t, int n, const char *root, const char *const *files, const PcOutName *avoid, int navoid,
                         int *which, char *err, size_t err_size);

/* One destination: pc_frametargets_open with n == 1. */
int pc_frametarget_open(PcFrameTarget *t, const char *root, const char *file, char *err, size_t err_size);

/* Writes the area `a` of `vram` as `t`->path. 0, or -1 with a message. */
int pc_frametarget_write(PcFrameTarget *t, const u16 *vram, const PcDisplayArea *a, char *err, size_t err_size);

/* Writes any file through the same steps (the looks at the directory and the destination, the unique temporary, fsync, the rename): `fill`
 * writes the body to the temporary's stream, 0 or -1 with a message in err. Used by the GPU input capture (gpucap.h). */
typedef int (*PcFrameFill)(FILE *f, void *user, char *err, size_t err_size);
int pc_frametarget_write_with(PcFrameTarget *t, PcFrameFill fill, void *user, char *err, size_t err_size);

#endif /* PC_GPU_FRAMEDUMP_H */
