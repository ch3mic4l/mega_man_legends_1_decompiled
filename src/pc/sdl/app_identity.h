#ifndef PC_APP_IDENTITY_H
#define PC_APP_IDENTITY_H

/* The name and icon the desktop shows for the launcher and the game window (taskbar, dock, alt-tab).
 * C and C++ (the launcher) include it; it needs only SDL. */

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PC_APP_NAME "Mega Man Legends"

/* Sets SDL's app name and identifier to PC_APP_NAME. The identifier becomes the Wayland app id and the
 * X11 WM_CLASS class, which a desktop without a matching .desktop file shows as the app's name (SDL
 * falls back to the executable name, pc_game, without it). Call before the first window; repeat calls
 * are harmless. */
void pc_app_identity_init(void);

/* The window icon: a 128x128 blue square with MML1 in white, drawn from a built-in 5x7 block font
 * (no image file). Returns a new surface (SDL_DestroySurface it) or NULL. */
SDL_Surface *pc_app_icon_create(void);

/* Gives window the icon, best effort: a video driver without window icons (dummy, offscreen) leaves it out. */
void pc_app_icon_set(SDL_Window *window);

#ifdef __cplusplus
}
#endif

#endif /* PC_APP_IDENTITY_H */
