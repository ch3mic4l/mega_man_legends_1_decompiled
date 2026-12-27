#ifndef PC_SETTINGS_OPEN_H
#define PC_SETTINGS_OPEN_H

#include "../../game/user_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The player's settings at the start of the program. No state of the settings file or its folder is a reason not to start:
 *
 *   no file                the 1.0 file is copied once (settings_import.h), else the defaults; with `created` the template is written
 *   a file that is damaged (pc_user_config_damaged: unreadable, a folder, not text, no line a setting)
 *                          it gets another name beside itself (PATH.damaged, .damaged-2, ...: never over an existing file), the game
 *                          starts as with no file, and `notice` says so. The next start finds no damaged file and says nothing.
 *   a damaged file that cannot be moved, or a folder that cannot take a file
 *                          the defaults, in memory only; `notice` says that nothing can be saved, at every start
 *   a 1.0 file that cannot be copied
 *                          the defaults; `notice` says so
 *
 * `config` is always filled. `created` as in pc_user_config_load (NULL: make no file). `*imported`: pc_settings_import's 1 or 2, else 0;
 * for 2 `import_note` holds its message. `notice` is empty or one or two short sentences for the player, to be shown once by the caller.
 * Returns 0 when the settings file can be used, 1 when the game runs on defaults that cannot be saved. */
int pc_settings_open(const PcUserPaths *paths, PcUserConfig *config, int *created, int *imported, char *import_note, size_t note_size,
                     char *notice, size_t size);

#ifdef __cplusplus
}
#endif

#endif
