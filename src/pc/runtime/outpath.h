#ifndef PC_OUTPATH_H
#define PC_OUTPATH_H

#include <stdio.h>

/* Where a PC program may write what it derives from the user's disc (docs/pc-port.md, "Output confinement"): under <repository root>/build,
 * never through a symbolic link. Shared by `pc_xacheck` (the decoded PCM) and `pc_game` (the --ramhash file); each passes the absolute
 * repository root tools/pc/configure_pc.py bakes in as PC_REPO_ROOT, so a copy of the program run from elsewhere cannot be pointed at
 * another tree's build/. */

/* `dir` is made absolute (a relative one is relative to `root`, not the current directory) and normalised lexically into `normal`; it
 * must lie under <root>/build (the root as written or as realpath() names it), build/ itself must be a plain directory (not a symbolic
 * link) and so must every component below it, and the result must resolve to a place under the real <root>/build. 0, or -1 with a
 * message in err (no prefix, no newline). */
int pc_out_confine_dir(const char *root, const char *dir, char *normal, size_t size, char *err, size_t err_size);

/* `dir` + "/" + `name` into `dst`, or -1 if it does not fit (no truncation) */
int pc_out_join(char *dst, size_t size, const char *dir, const char *name);

/* An output file in a confined directory: opened without following a symbolic link, only a plain file with a single hard link, and
 * truncated after those checks. NULL with a message in err. */
FILE *pc_out_open(const char *path, char *err, size_t err_size);

#endif /* PC_OUTPATH_H */
