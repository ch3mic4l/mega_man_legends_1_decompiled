#ifndef PC_APP_IDENTITY_H
#define PC_APP_IDENTITY_H

/* The name and the two icons of the launcher and the game. The window icon (pc_app_icon_*: white MML on blue) is
 * what the running program gives its windows (taskbar, alt-tab, an X11 dock, and on macOS the Dock icon). The desktop
 * icon (pc_desktop_icon_*: white MML1 on a cyan rounded square) is what the desktop shows for the program before it
 * runs: the app menu entry's and desktop shortcut's PNG icons (desktop_install.cpp), the Linux program file's custom icon
 * in Files, and the Windows exe's icon resource. C and C++ (the launcher) include it; it needs only SDL. With
 * PC_APP_ICON_PIXELS_ONLY defined it declares only the two pixel functions and needs nothing (the Windows build's
 * host tool tools/pc/win/app_ico.c, which writes the exe's icon resource from the desktop icon's drawing). */

#ifndef PC_APP_ICON_PIXELS_ONLY
#include <SDL3/SDL.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define PC_APP_NAME "Mega Man Legends"
/* The app identifier: reverse-DNS, naming no person or account. The desktop entry and icons the build
 * writes (pc_desktop_entry, `make install-desktop`) are named after it. The macOS app bundle's CFBundleIdentifier and
 * AppIcon (tools/pc/macos_app.py, issue #14) use it too. */
#define PC_APP_ID "org.mml1.MegaManLegends"

/* The window icon's drawing: a size x size blue square with MML in white, from a built-in 5x7 block font, as
 * size * size RGBA pixels (4 bytes each, rows top down) into rgba. 0, or -1 when size is too small for the
 * letters (below 19). */
int pc_app_icon_pixels(int size, unsigned char *rgba);

/* The desktop icon's drawing, the same layout: a size x size cyan (#00E5FF) square with corners rounded to a tenth
 * of the side, transparent outside them, and MML1 in a bold white sans (straight-edged polygons) across 78% of the width, centred; edges are
 * anti-aliased (straight alpha). 0, or -1 when size is below 1. */
int pc_desktop_icon_pixels(int size, unsigned char *rgba);

#ifndef PC_APP_ICON_PIXELS_ONLY
/* Sets SDL's app name to PC_APP_NAME and its identifier to PC_APP_ID. The identifier becomes the Wayland
 * app id and the X11 WM_CLASS class, which a desktop (GNOME's dock) matches to the installed
 * PC_APP_ID.desktop for the app's name and icon; without that file it shows a generic entry (Mutter
 * ignores a Wayland client's own window icon). On macOS the name becomes the application menu's title
 * (the Cocoa backend reads the SDL app metadata property). Call before the first window; repeat calls
 * are harmless. */
void pc_app_identity_init(void);

/* The window icon: pc_app_icon_pixels' drawing as a surface (no image file). Returns a new surface
 * (SDL_DestroySurface it) or NULL. pc_app_icon_create is the 128x128 window icon. */
SDL_Surface *pc_app_icon_create_size(int size);
SDL_Surface *pc_app_icon_create(void);

/* The desktop icon: pc_desktop_icon_pixels' drawing as a new surface, or NULL. The desktop entry's PNG icons are it
 * at 48, 128 and 256; the Windows exe's icon resource holds it at 16, 32, 48 and 256 (app_ico.c). */
SDL_Surface *pc_desktop_icon_create_size(int size);

/* Gives window the icon, best effort: a video driver without window icons (dummy, offscreen) leaves it out. */
void pc_app_icon_set(SDL_Window *window);
#endif

#ifdef __cplusplus
}
#endif

#endif /* PC_APP_IDENTITY_H */
