#ifndef PC_DESKTOP_INSTALL_H
#define PC_DESKTOP_INSTALL_H

/* The Linux desktop entry and icons that give the launcher its name and icon in GNOME's dock and the app grid
 * (app_identity.h). Not built on Windows, where the taskbar uses the window's own title and icon. */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PC_DESKTOP_ABSENT,    /* no entry installed for PC_APP_ID */
    PC_DESKTOP_THIS,      /* the installed entry starts this program */
    PC_DESKTOP_OTHER,     /* the installed entry starts another program (a moved or second copy) */
} PcDesktopState;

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

PcDesktopState pc_desktop_state(void);
/* The launcher button's text for a state. */
const char *pc_desktop_button_label(PcDesktopState state);

#ifdef __cplusplus
}
#endif

#endif /* PC_DESKTOP_INSTALL_H */
