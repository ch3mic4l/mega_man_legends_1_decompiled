#ifndef PC_OUTPATH_H
#define PC_OUTPATH_H

#include <limits.h>
#include <stdio.h>

/* Where a PC program may write what it derives from the user's disc (docs/pc-port.md, "Output confinement"): under <repository root>/build,
 * never through a symbolic link. Shared by `pc_xacheck` (the decoded PCM) and `pc_game` (the --ramhash/--ramlines files, the PNG dumps); each passes the absolute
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

/* The same checks and the same descriptor, nothing truncated: the file is created if absent (empty) and an existing one keeps its bytes
 * until the caller truncates it (ftruncate(fileno(f), 0)), so a writer with two destinations can open both before it changes either. */
FILE *pc_out_open_keep(const char *path, char *err, size_t err_size);

/* ---- publishing a file through a unique temporary (used by the PNG frame dumps and the RAM hash writers) ---- */

/* Temporary files are named PC_OUT_TMP_PREFIX + 6 random characters and made with O_EXCL, so one can never be an existing file, a
 * symbolic link or a requested destination; a destination whose name starts with the prefix is therefore refused up front
 * (pc_out_name_reserved), which keeps the two name spaces apart whatever order the files are written in. */
#define PC_OUT_TMP_PREFIX ".pcout-"

/* 1 if the file name `base` starts with PC_OUT_TMP_PREFIX */
int pc_out_name_reserved(const char *base);

/* Creates a new, uniquely named, exclusively created file (mode 0644) in the already confined directory `dir`; `tmp` receives its path.
 * The file is the caller's to unlink. Returns the descriptor, or -1 with a message in err. */
int pc_out_tmp_create(const char *dir, char *tmp, size_t tmp_size, char *err, size_t err_size);

/* What an existing destination was when it was first looked at: it must be absent or a regular file with a single hard link
 * (anything else, a symbolic link included, is refused), and it must still be that very file before it is replaced. */
typedef struct {
    int exists;
    unsigned long long dev, ino;
} PcOutState;

/* Looks at `path` with lstat and records it in `s`. 0, or -1 with a message. */
int pc_out_final_state(const char *path, PcOutState *s, char *err, size_t err_size);

/* Looks again: the same rules, and the same device and inode as recorded (absent stays absent). 0, or -1 with a message. */
int pc_out_final_unchanged(const char *path, const PcOutState *s, char *err, size_t err_size);

/* ---- one run's outputs, compared together ---- */

/* A file name an output writer will create, truncate or rename over, as two spellings of it: `path` (the confined directory, lexically
 * normalised, plus the base name) and `real` (the same behind realpath() of the directory). Two names are the same file when either pair
 * is equal. Both buffers have room for a few bytes more than PATH_MAX. */
typedef struct {
    char path[PATH_MAX + 8];
    char real[PATH_MAX + 8];
} PcOutName;

/* 1 if the two names are the same file by either spelling */
int pc_out_name_same(const PcOutName *a, const PcOutName *b);

/* 1 if `path`/`real` (a destination's two spellings) is one of the `n` names in `list` */
int pc_out_name_listed(const char *path, const char *real, const PcOutName *list, int n);

/* 1 if `name` is, by either spelling, `stem` + a decimal number + `suffix`: one of the files a writer numbers as the run goes */
int pc_out_name_numbered(const PcOutName *name, const PcOutName *stem, const char *suffix);

#endif /* PC_OUTPATH_H */
