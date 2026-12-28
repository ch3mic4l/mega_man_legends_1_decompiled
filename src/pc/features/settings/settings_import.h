#ifndef PC_SETTINGS_IMPORT_H
#define PC_SETTINGS_IMPORT_H

#include <stddef.h>
#include <stdio.h>

/* 2.0 keeps its settings in a file of its own, which starts as a copy of the 1.0 one. Copies `source` to `dest` when `dest` does not
 * exist: 1 copied, 0 nothing to do (`dest` exists or there is no `source`), 2 not copied, with a message (the file system has no step
 * that refuses an existing file: 2.0 starts with its defaults), -1 an error, with a message. `source` is only read, and an existing
 * `dest` is never replaced, also when two programs start at once. Only a regular file that reads as settings (pc_user_config_damaged)
 * is copied, opened without waiting (a pipe or another special file at the name is an error at once, never a wait), and never more than
 * PC_SETTINGS_IMPORT_MAX bytes of it. Both lie in one folder, so relative paths in the file keep their meaning.
 * Windows: a card or disc path in the old code page of 1.0.1 becomes marked UTF-8 in the copy (../../game/old_path.h). */
int pc_settings_import(const char *source, const char *dest, char *err, size_t size);
#define PC_SETTINGS_IMPORT_MAX (1024 * 1024) /* the settings reader's own limit */

/* Opens `path` for reading when it is a regular file, checked on the opened file; never waits for a pipe's writer. NULL with errno
 * (EISDIR a folder, EINVAL another kind of file). A link is followed. */
FILE *pc_settings_open_regular(const char *path);

/* Gives the file or folder `tmp` the name `dest`, in one step that refuses an existing `dest`: 0 done, -1 with errno (EEXIST: `dest`
 * exists), 1 the file system has no such step. */
int pc_settings_publish(const char *tmp, const char *dest);

#endif
