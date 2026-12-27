#ifndef PC_USER_CONFIG_H
#define PC_USER_CONFIG_H

#include "user_paths.h"
#include "../features/options/option_table.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PC_USER_BUTTONS 16
#define PC_USER_BINDING_MAX 64
#define PC_USER_RENDERER_MAX 32
#define PC_USER_RECENT_MAX 8

typedef enum {
    PC_USER_FILTER_NEAREST,
    PC_USER_FILTER_LINEAR
} PcUserFilter;

typedef enum {
    PC_USER_FIT_4_3,
    PC_USER_FIT_INTEGER,
    PC_USER_FIT_STRETCH
} PcUserFit;

typedef struct {
    char disc[PC_USER_PATH_MAX];
    int scale, fullscreen, audio_latency; /* ms; 0 keeps the audio backend's default */
    char keyboard[PC_USER_BUTTONS][PC_USER_BINDING_MAX];
    char gamepad[PC_USER_BUTTONS][PC_USER_BINDING_MAX];
    int monitor;
    PcUserFilter filter;
    PcUserFit fit;
    char renderer[PC_USER_RENDERER_MAX];
    int volume, mute;
    char card1[PC_USER_PATH_MAX];
    int card2;
    char card2_path[PC_USER_PATH_MAX];
    int skip;
    char recent[PC_USER_RECENT_MAX][PC_USER_PATH_MAX];
    int options[PC_OPT_COUNT]; /* the values of the 2.0 option table, as stored ([options]) */
    /* The 2.0 input layer (../features/input/input.h). An empty binding keeps the default. */
    char mouse[PC_USER_BUTTONS][PC_USER_BINDING_MAX];
    char keyboard_ok[PC_USER_BINDING_MAX], gamepad_ok[PC_USER_BINDING_MAX], mouse_ok[PC_USER_BINDING_MAX];
    int mouse_sensitivity, mouse_invert_y;      /* percent; 0 or 1 */
    int stick_sensitivity, stick_invert_y;
    /* Windows: a card path of 1.0.1 that could mean another file than it did (old_path.h); empty otherwise. */
    char card_unsure[2][PC_USER_PATH_MAX];
    /* Windows: a card path with other than plain letters that leads to no 1.0 card and no 2.0 card; empty otherwise. */
    char card_absent[2][PC_USER_PATH_MAX];
} PcUserConfig;

/* Names in wire bit order, shared by the INI keys and SDL binding adapter. */
const char *pc_user_button_name(int index);
void pc_user_config_init(PcUserConfig *config);
/* Bad entries warn once and use their default; a byte-order mark is passed over and a UTF-16 file is read as its text; a card or disc path with a drive and no folder warns and stays as its text
 * (pc_user_path_no_folder). No disc access or SDL initialization. Returns -1 on an I/O error. */
int pc_user_config_parse(FILE *file, const char *path, PcUserConfig *config);
/* Loads existing settings. With a non-NULL created, create a missing template and set *created to 1, or 0 on load.
 * With NULL, a missing file uses defaults without creating anything. */
int pc_user_config_load(const char *path, PcUserConfig *config, int *created, char *err, size_t size);
/* 1 with the reason in plain words when the opened `file` (read from its start to its end; `path` is its name, for relative paths in it)
 * cannot serve as settings: it cannot be read, is too large, is not text, or has lines and none of them is a section or key of this
 * program. 0 for one that can be read (a file with some bad lines among good ones is read: each bad line warns). Prints nothing and
 * changes nothing. */
int pc_user_config_damaged(FILE *file, const char *path, char *why, size_t size);
/* From this call to the end of the program no settings file is written: pc_user_config_save does nothing and returns 0, and
 * pc_user_config_load makes no file. For a settings file that is not this program's to write (features/settings/settings_open.h says
 * which); the caller tells the player once. */
void pc_user_config_no_writes(void);
int pc_user_config_writes_off(void);
/* Save changed values atomically and preserve the rest of the file; a UTF-16 file goes back as plain UTF-8, its paths marked as Unicode
 * (Windows). Returns -1 with a message on failure. */
int pc_user_config_save(const char *path, const PcUserConfig *config, char *err, size_t size);
/* Windows: "D:card.mcd" means the drive's current folder, which is never used. Such a disc or card is shown for repair, not opened. */
#define PC_USER_NO_FOLDER "needs a drive and a folder (for example D:/Games/)"
int pc_user_path_no_folder(const char *path);
/* Nonzero with a message when the settings' card `slot` (0 or 1) must not be opened or made: it has a drive and no folder, which file it means is
 * not known, or the name may be read wrongly and no card has it. A path set after the load is the player's own choice. */
int pc_user_card_unsure(const PcUserConfig *config, int slot, char *err, size_t size);
/* Add an absolute path on success; an empty or unresolvable path leaves the list alone. */
void pc_user_config_add_recent(PcUserConfig *config, const char *disc);
/* Check a disc read-only against the US executable fingerprint. No SDL or game state. */
int pc_user_disc_check(const char *path, char *err, size_t size);
/* True for "auto" and this SDL build's render drivers; callable before SDL initialization. */
int pc_user_renderer_available(const char *name);

#ifdef __cplusplus
}
#endif

#endif
