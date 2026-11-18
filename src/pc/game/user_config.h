#ifndef PC_USER_CONFIG_H
#define PC_USER_CONFIG_H

#include "user_paths.h"
#include <stdio.h>

#define PC_USER_BUTTONS 16
#define PC_USER_BINDING_MAX 64

typedef struct {
    char disc[PC_USER_PATH_MAX];
    int scale, fullscreen, audio_latency; /* ms; 0 keeps the audio backend's default */
    char keyboard[PC_USER_BUTTONS][PC_USER_BINDING_MAX];
    char gamepad[PC_USER_BUTTONS][PC_USER_BINDING_MAX];
} PcUserConfig;

/* Names in wire bit order, shared by the INI keys and SDL binding adapter. */
const char *pc_user_button_name(int index);
void pc_user_config_init(PcUserConfig *config);
/* Bad entries warn once and use their default. No disc or SDL needed. Returns -1 on an I/O error. */
int pc_user_config_parse(FILE *file, const char *path, PcUserConfig *config);
/* Loads existing settings, or creates a commented template exclusively on first use; *created (when not NULL) is 1 if this call
 * wrote the template, else 0. */
int pc_user_config_load(const char *path, PcUserConfig *config, int *created, char *err, size_t size);

#endif
