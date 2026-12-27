#ifndef PC_VERSION_H
#define PC_VERSION_H

#ifdef __cplusplus
extern "C" {
#endif

/* PC_APP_NAME names the app menu entry. PC_APP_TITLE is the game window title.
 * Builds with pc_build_title.h also supply a separate prefix for the launcher and startup version line. */
#define PC_APP_NAME "Mega Man Legends 2.0"
#define PC_APP_TITLE PC_APP_NAME " test build"

/* "2.0-test1 (0123456789ab)": the version of config/pc_version.yaml and the commit the program was built from, `+dirty` after a
 * commit with local changes. tools/pc/version20.py writes it into <build>/gen/pc_build_version.h when the build is configured. */
const char *pc_version(void);

#ifdef __cplusplus
}
#endif

#endif
