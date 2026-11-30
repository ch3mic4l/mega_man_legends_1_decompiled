#ifndef PC_APP_IDENTITY_H
#define PC_APP_IDENTITY_H

/* The name and icon the desktop shows for the launcher and the game window (taskbar, dock, alt-tab).
 * C and C++ (the launcher) include it; it needs only SDL. */

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PC_APP_NAME "Mega Man Legends"
/* The app identifier: reverse-DNS, naming no person or account. The desktop entry and icons the build
 * writes (pc_desktop_entry, `make install-desktop`) are named after it. */
#define PC_APP_ID "org.mml1.MegaManLegends"

/* Sets SDL's app name to PC_APP_NAME and its identifier to PC_APP_ID. The identifier becomes the Wayland
 * app id and the X11 WM_CLASS class, which a desktop (GNOME's dock) matches to the installed
 * PC_APP_ID.desktop for the app's name and icon; without that file it shows a generic entry (Mutter
 * ignores a Wayland client's own window icon). Call before the first window; repeat calls are harmless. */
void pc_app_identity_init(void);

/* The window icon: a size x size blue square with MML1 in white, drawn from a built-in 5x7 block font
 * (no image file). Returns a new surface (SDL_DestroySurface it) or NULL. pc_app_icon_create is the
 * 128x128 window icon; the desktop entry's PNG icons are the same drawing at 48, 128 and 256. */
SDL_Surface *pc_app_icon_create_size(int size);
SDL_Surface *pc_app_icon_create(void);

/* Gives window the icon, best effort: a video driver without window icons (dummy, offscreen) leaves it out. */
void pc_app_icon_set(SDL_Window *window);

#ifdef __cplusplus
}
#endif

#endif /* PC_APP_IDENTITY_H */
