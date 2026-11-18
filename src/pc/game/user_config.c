/* The player's small INI file. Developer invocations do not read it. */
#include "user_config.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static const char *const buttons[PC_USER_BUTTONS] = {
    "select", "l3", "r3", "start", "up", "right", "down", "left",
    "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square"
};

const char *pc_user_button_name(int index) {
    return index >= 0 && index < PC_USER_BUTTONS ? buttons[index] : "";
}

void pc_user_config_init(PcUserConfig *config) {
    memset(config, 0, sizeof(*config));
    config->scale = 2;
}

static char *trim(char *text) {
    char *end;

    while (isspace((unsigned char)*text)) {
        text++;
    }
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) {
        *--end = 0;
    }
    return text;
}

static void warning(const char *path, unsigned line, const char *key) {
    fprintf(stderr, "pc_game: config %s:%u: invalid %s; using default\n", path, line, key);
}

static int number(const char value[], int low, int high, int fallback) {
    char *end;
    long n;

    if (!isdigit((unsigned char)value[0])) {
        return fallback;
    }
    errno = 0;
    n = strtol(value, &end, 10);
    return errno != 0 || *end != 0 || n < low || n > high ? fallback : (int)n;
}

/* Consume one complete physical line even when it is overlong or contains a NUL. */
static int read_line(FILE *file, char *line, size_t capacity, int *bad) {
    size_t used = 0;
    int c;

    *bad = 0;
    while ((c = fgetc(file)) != EOF && c != '\n') {
        if (c == 0 || used + 1 >= capacity) {
            *bad = 1;
        } else {
            line[used++] = (char)c;
        }
    }
    line[used] = 0;
    return c != EOF || used != 0 || *bad;
}

int pc_user_config_parse(FILE *file, const char *path, PcUserConfig *config) {
    char line[PC_USER_PATH_MAX + 128], section[32] = "game";
    unsigned lineno = 0;
    int bad;

    while (read_line(file, line, sizeof(line), &bad)) {
        char *key, *value, *eq;
        int j, valid = 1;

        lineno++;
        if (bad) {
            warning(path, lineno, "line (too long or contains NUL)");
            continue;
        }
        key = trim(line);
        if (*key == 0 || *key == '#' || *key == ';') {
            continue;
        }
        if (*key == '[') {
            if (strcmp(key, "[game]") == 0 || strcmp(key, "[keyboard]") == 0 || strcmp(key, "[gamepad]") == 0) {
                key[strlen(key) - 1] = 0;
                snprintf(section, sizeof(section), "%s", key + 1); /* PS1-layout: native INI line buffer; skip its opening '['. */
            } else {
                strcpy(section, "unknown");
                warning(path, lineno, "section");
            }
            continue;
        }
        eq = strchr(key, '=');
        if (eq == NULL) {
            warning(path, lineno, "line (expected key=value)");
            continue;
        }
        *eq = 0;
        value = trim(eq + 1); /* PS1-layout: native INI line buffer; the value starts after '='. */
        key = trim(key);
        if (strcmp(section, "game") == 0) {
            if (strcmp(key, "disc") == 0) {
                valid = pc_user_disc_path(path, value, config->disc, sizeof(config->disc)) == 0;
                if (!valid) config->disc[0] = 0;
            } else if (strcmp(key, "scale") == 0) {
                int n = number(value, 1, 8, -1);
                config->scale = n == -1 ? 2 : n;
                valid = n != -1;
            } else if (strcmp(key, "fullscreen") == 0) {
                config->fullscreen = strcmp(value, "true") == 0 || strcmp(value, "1") == 0;
                valid = config->fullscreen || strcmp(value, "false") == 0 || strcmp(value, "0") == 0;
            } else if (strcmp(key, "audio_latency") == 0) {
                int n = number(value, 20, 180, -1);
                config->audio_latency = n == -1 ? 0 : n;
                valid = n != -1;
            } else {
                valid = 0;
            }
        } else if (strcmp(section, "keyboard") == 0 || strcmp(section, "gamepad") == 0) {
            char (*bindings)[PC_USER_BINDING_MAX] = strcmp(section, "keyboard") == 0 ? config->keyboard : config->gamepad;
            for (j = 0; j < PC_USER_BUTTONS && strcmp(key, buttons[j]) != 0; j++) {}
            size_t length = strlen(value);
            valid = j < PC_USER_BUTTONS && length != 0 && length < PC_USER_BINDING_MAX;
            if (j < PC_USER_BUTTONS) {
                snprintf(bindings[j], PC_USER_BINDING_MAX, "%s", valid ? value : "");
            }
        } else {
            valid = 0;
        }
        if (!valid) {
            warning(path, lineno, key);
        }
    }
    return ferror(file) ? -1 : 0;
}

int pc_user_config_load(const char *path, PcUserConfig *config, int *created, char *err, size_t size) {
    FILE *file;
    int result;

    pc_user_config_init(config);
    if (created != NULL) *created = 0;
    file = fopen(path, "rb");
    if (file == NULL && errno == ENOENT) {
        if (pc_user_ensure_parent(path, err, size) != 0) {
            return -1;
        }
        file = fopen(path, "wx");
        if (file != NULL) {
            result = fputs("# Mega Man Legends PC player settings; see docs/playing.md\n"
                           "[game]\n# disc=/absolute/path/to/your/disc.chd\n"
                           "scale=2\nfullscreen=false\n# audio_latency=67\n\n"
                           "[keyboard]\n# cross=Z\n\n[gamepad]\n# cross=south\n", file);
            if (fclose(file) != 0 || result == EOF) {
                snprintf(err, size, "cannot write config %s", path);
                return -1;
            }
            if (created != NULL) *created = 1;
            return 0;
        }
        if (errno == EEXIST) {
            file = fopen(path, "rb");
        }
    }
    if (file == NULL) {
        snprintf(err, size, "cannot open config %s: %s", path, strerror(errno));
        return -1;
    }
    result = pc_user_config_parse(file, path, config);
    if (fclose(file) != 0 || result != 0) {
        snprintf(err, size, "cannot read config %s", path);
        return -1;
    }
    return 0;
}
