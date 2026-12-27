#ifndef PC_SETTINGS_IMPORT_H
#define PC_SETTINGS_IMPORT_H

#include <stddef.h>

/* 2.0 keeps its settings in a file of its own, which starts as a copy of the 1.0 one. Copies `source` to `dest` when `dest` does not
 * exist: 1 copied, 0 nothing to do (`dest` exists or there is no `source`), 2 not copied, with a message (the file system has no step
 * that refuses an existing file: 2.0 starts with its defaults), -1 an error, with a message. `source` is only read, and an existing
 * `dest` is never replaced, also when two programs start at once. Both lie in one folder, so relative paths in the file keep their meaning.
 * Windows: a card or disc path in the old code page of 1.0.1 becomes marked UTF-8 in the copy (../../game/old_path.h). */
int pc_settings_import(const char *source, const char *dest, char *err, size_t size);

/* Gives the file or folder `tmp` the name `dest`, in one step that refuses an existing `dest`: 0 done, -1 with errno (EEXIST: `dest`
 * exists), 1 the file system has no such step. */
int pc_settings_publish(const char *tmp, const char *dest);

#endif
