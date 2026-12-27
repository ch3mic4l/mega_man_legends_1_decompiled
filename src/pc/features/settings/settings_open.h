#ifndef PC_SETTINGS_OPEN_H
#define PC_SETTINGS_OPEN_H

#include "../../game/user_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The player's settings at the start of the program. No state of the settings file or its folder is a reason not to start, and there
 * is one decision:
 *
 *   a regular file that reads well     as always: read, and saved to later (also through a link to such a file elsewhere)
 *   no file                            the 1.0 file is copied once (settings_import.h), else the defaults; with `created` the template
 *                                      is written
 *   a damaged regular file (pc_user_config_damaged), not a link, that one start alone holds and that a step which refuses an existing
 *   name can move                      it gets another name beside itself (PATH.damaged, .damaged-2, ...), a fresh file is made at once
 *                                      (as with no file, also without `created`), and `notice` says so. The next start says nothing.
 *   anything else                      NOTHING on the disk is touched, now or later in this program: no move, no new file, and no save
 *                                      of settings (pc_user_config_no_writes). The game plays with what could be read, else the
 *                                      defaults, and `notice` says so, at every start. These are: the 2.0 and the 1.0 name are one
 *                                      file (a link in either direction, a second name) or cannot be told apart; a folder, a pipe or
 *                                      another special file at the name; a file that may not be read; a link to nothing; a damaged
 *                                      file that is a link, that another start is busy with, that changed meanwhile, or for which
 *                                      there is no free name or no safe move; a folder that takes no settings file.
 *
 * A 1.0 file that cannot be taken over (not a regular file, not settings, too large) is never changed: the defaults, a fresh 2.0 file at
 * once, and `notice` says so, once.
 *
 * `config` is always filled. `created` as in pc_user_config_load (NULL: make no file). `*imported`: pc_settings_import's 1 or 2, else 0;
 * for 2 `import_note` holds its message. `notice` is empty or a few short sentences for the player, to be shown once by the caller.
 * Returns 0 when the settings file can be used, 1 when this session saves no settings. */
int pc_settings_open(const PcUserPaths *paths, PcUserConfig *config, int *created, int *imported, char *import_note, size_t note_size,
                     char *notice, size_t size);

/* Are two files one? Each side: whether its identity is known, its volume and its whole file index (never a folded one). 1 the same,
 * 0 different, -1 not known, which a caller treats as "maybe the same". */
int pc_settings_same_identity(int known_a, unsigned long long volume_a, unsigned long long index_a, int known_b,
                              unsigned long long volume_b, unsigned long long index_b);

#ifdef __cplusplus
}
#endif

#endif
