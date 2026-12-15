#ifndef PC_DESKTOP_INSTALL_H
#define PC_DESKTOP_INSTALL_H

/* The Linux desktop entry and icons that give the launcher its name and the desktop icon in GNOME's dock and the app
 * grid (app_identity.h), and the program file's icon in Files. Not built on Windows, where the exe's icon resource
 * does that, and disabled on macOS (no XDG entries or gio on Darwin; the .app bundle is a later issue). Installed only
 * from the command line (pc_game --install-desktop, Linux only). */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Writes, under root, applications/<PC_APP_ID>.desktop (Exec=program --launcher; program must be absolute) and
 * icons/hicolor/<N>x<N>/apps/<PC_APP_ID>.png for N = 48, 128, 256. Each file is replaced whole.
 * 0, or -1 with a message. */
int pc_desktop_write(const char *root, const char *program, char *err, size_t size);

/* The same files for the running program in the user's data directory ($XDG_DATA_HOME when absolute, else
 * $HOME/.local/share), then a best-effort refresh of the desktop's caches; install also writes the same entry,
 * executable, as "<PC_APP_NAME>.desktop" on the user's desktop (xdg-user-dir DESKTOP's folder; a missing one is a
 * printed skip), marked trusted for GNOME and with the 256-pixel icon set as the program file's own custom icon (gio,
 * best effort); uninstall removes the shortcut too and unsets the custom icon. Prints each path written or removed.
 * 0, or -1 with a message. Nothing to remove is not an error. */
int pc_desktop_install(char *err, size_t size);
int pc_desktop_uninstall(char *err, size_t size);

/* Files' icon for the program file (an ELF file carries none, so GNOME Files shows a generic one): makes sure
 * root's icons/hicolor/256x256/apps/<PC_APP_ID>.png is the desktop icon (written when missing or different; the 48
 * and 128 ones are refreshed only when present) and, when gio is on $PATH and `gio info` does not already report it,
 * sets program's GVfs attribute metadata::custom-icon to that file's URI (`gio set`, no shell). Silent and best
 * effort: -1 an icon could not be written, 0 nothing to set, no gio or `gio info` still running at the deadline, 1 gio
 * set ran (whatever its result). Both gio calls together get PC_DESKTOP_GIO_DEADLINE_MS; one still running then is
 * killed and reaped and the update skipped, so a stalled gio never holds up the launcher. */
#define PC_DESKTOP_GIO_DEADLINE_MS 500
int pc_desktop_file_icon_at(const char *root, const char *program);

/* pc_desktop_file_icon_at for the running program (/proc/self/exe) in the user's data directory, on each interactive
 * launcher start (pc_main.c); nothing when MML_LAUNCHER_TEST is set, when neither WAYLAND_DISPLAY nor DISPLAY is set,
 * or when SDL_VIDEO_DRIVER names a driver other than x11 or wayland (the suites' dummy and offscreen runs). Never
 * touches the desktop folder or the app menu entry: those are --install-desktop's. */
void pc_desktop_file_icon(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_DESKTOP_INSTALL_H */
