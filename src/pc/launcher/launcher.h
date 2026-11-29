#ifndef PC_LAUNCHER_H
#define PC_LAUNCHER_H

#include "../game/user_config.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PC_LAUNCHER_QUIT = 0,
    PC_LAUNCHER_START = 1,
};

/* Edits the supplied in-memory settings. The caller owns the config and any save.
 * config_path provides the base directory for a relative disc path.
 * Returns PC_LAUNCHER_START, PC_LAUNCHER_QUIT, or -1 with an error message. */
int pc_launcher_run(PcUserConfig *config, const char *config_path, char *err, size_t size);

#ifdef __cplusplus
}
#endif

#endif
