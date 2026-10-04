#ifndef PC_GPU_FRAMEDUMP_H
#define PC_GPU_FRAMEDUMP_H

#include "display.h"

#include <limits.h>
#include <stddef.h>

/* A PNG of the display area written to a confined path (docs/pc-port.md, "Video"; the rules of src/pc/runtime/outpath.h: under
 * <repository root>/build, no symbolic link, no truncating a link or a hard-linked file). The target is checked when it is made
 * (a problem is a setup error before the game starts) and again, as a plain file, when it is written. */

typedef struct {
    char path[PATH_MAX];
    char tmp[PATH_MAX + 8];
} PcFrameTarget;

/* Resolves `file` (absolute, or relative to `root`, which is the repository's) and creates and removes the temporary file once, so an
 * unwritable directory, a name that is a link or a directory, or a path outside build/ is reported now. 0, or -1 with a message. */
int pc_frametarget_open(PcFrameTarget *t, const char *root, const char *file, char *err, size_t err_size);

/* Writes the area `a` of `vram` as `t`->path: the temporary file, flushed and fsync'd, then renamed over the result. 0, or -1 with a message. */
int pc_frametarget_write(const PcFrameTarget *t, const u16 *vram, const PcDisplayArea *a, char *err, size_t err_size);

#endif /* PC_GPU_FRAMEDUMP_H */
