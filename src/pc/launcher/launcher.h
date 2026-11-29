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

typedef enum {
    PC_LAUNCHER_AUTO,
    PC_LAUNCHER_FORCE,
    PC_LAUNCHER_BYPASS,
} PcLauncherRequest;

/* The text of a Controls binding button: the saved name of row's keyboard (gamepad != 0: gamepad) binding,
 * else the name of the input bound to it by default (pc_pad_sdl_default_name), else "None". */
const char *pc_launcher_binding_label(const PcUserConfig *config, int row, int gamepad);
int pc_launcher_should_open(PcLauncherRequest request, int has_disc_argument, int skip, int shift);
int pc_launcher_shift_held(void);

/* Edits the supplied settings, saving to config_path only on Start with a verified disc.
 * While a native picker is open, launcher controls and window close are deferred.
 * An SDL quit event still exits the launcher.
 * The standalone demo can pass NULL to suppress persistence.
 * Returns PC_LAUNCHER_START, PC_LAUNCHER_QUIT, or -1 with an error message. */
int pc_launcher_run(PcUserConfig *config, const char *config_path, char *err, size_t size);

#ifdef __cplusplus
}
#endif

#endif
