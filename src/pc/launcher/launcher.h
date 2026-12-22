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
/* The banner above the launcher pages: docs/images/banner.jpg, embedded at build time (tools/pc/embed_file.py). */
extern const unsigned char pc_launcher_banner_jpg[];
extern const size_t pc_launcher_banner_jpg_size;
/* Decodes a PNG, or a JPEG through SDL's bundled stb_image (SDL_ConvertPixels from SDL_PIXELFORMAT_MJPG), held in
 * memory, to a new RGBA32 surface (SDL_DestroySurface it). NULL with SDL_GetError for another format, a damaged
 * image or one over 8192 pixels on a side. */
struct SDL_Surface *pc_launcher_image_decode(const void *data, size_t size);
int pc_launcher_should_open(PcLauncherRequest request, int has_disc_argument, int skip, int shift);
int pc_launcher_shift_held(void);

/* Edits the supplied settings, saving to config_path only on Start with a verified disc.
 * While a native picker is open, launcher controls and window close are deferred.
 * An SDL quit event still exits the launcher.
 * cards: bit 0 and 1 for memory card 1 and 2 taken from the settings, not from the command line; Start needs a usable path only for those.
 * The standalone demo can pass NULL to suppress persistence.
 * Returns PC_LAUNCHER_START, PC_LAUNCHER_QUIT, or -1 with an error message. */
int pc_launcher_run(PcUserConfig *config, const char *config_path, unsigned cards, char *err, size_t size);

#ifdef __cplusplus
}
#endif

#endif
