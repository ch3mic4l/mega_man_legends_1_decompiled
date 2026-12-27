/* The player's INI file. The parser and writer share the same key and value rules. */
#define _XOPEN_SOURCE 700
#include "user_config.h"
#include "../path.h"
#include "old_path.h"
#include "../card/card20.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define LEGACY_LINE_MAX (PC_USER_PATH_MAX + 128)
#define INI_LINE_MAX (2 * PC_USER_PATH_MAX + 128)
#define QUOTED_DISC "# mml-pc: quoted disc paths"
/* Windows: the next path is UTF-8. A path without it may be in the code page of 1.0.1 (old_path.h). Goes above QUOTED_DISC. */
#define UTF8_PATH "# mml-pc: UTF-8 path"

static const char *const buttons[PC_USER_BUTTONS] = {
    "select", "l3", "r3", "start", "up", "right", "down", "left",
    "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square"
};

typedef enum {
    GAME, KEYBOARD, GAMEPAD, DISPLAY, AUDIO, CARDS, LAUNCHER, MOUSE, OPTIONS, SECTION_COUNT,
    UNKNOWN_SECTION
} Section;

static const char *const sections[SECTION_COUNT] = {
    "game", "keyboard", "gamepad", "display", "audio", "cards", "launcher", "mouse", "options"
};

static const char *const section_comments[SECTION_COUNT] = {
    "Game startup", "Keyboard bindings", "Gamepad bindings", "Window and rendering",
    "Speaker output", "Memory cards", "Launcher settings and recent discs", "Mouse bindings and look",
    "Options"
};

typedef enum { NUMBER, FULLSCREEN, DISC, BINDING, FILTER, FIT, RENDERER, PATH, OPTION } ValueKind;

typedef struct {
    Section section;
    const char *name;
    ValueKind kind;
    size_t offset;
    int low, high, fallback; /* OPTION: `low` is the row of the option table */
} Field;

#define FIELD(section, name, kind) {section, #name, kind, offsetof(PcUserConfig, name), 0, 0, 0}
#define INTEGER(section, name, low, high, fallback) {section, #name, NUMBER, offsetof(PcUserConfig, name), low, high, fallback}
/* A key whose name is not its member's. */
#define NAMED(section, key, member, kind, low, high, fallback) {section, key, kind, offsetof(PcUserConfig, member), low, high, fallback}
#define RECENT(n) {LAUNCHER, "recent" #n, PATH, offsetof(PcUserConfig, recent[n - 1]), 0, 0, 0}

static const Field fields[] = {
    FIELD(GAME, disc, DISC),
    INTEGER(GAME, scale, 1, 8, 2),
    FIELD(GAME, fullscreen, FULLSCREEN),
    INTEGER(GAME, audio_latency, 20, 180, 0),
    INTEGER(DISPLAY, monitor, 0, INT_MAX, 0),
    FIELD(DISPLAY, filter, FILTER),
    FIELD(DISPLAY, fit, FIT),
    FIELD(DISPLAY, renderer, RENDERER),
    INTEGER(AUDIO, volume, 0, 100, 100),
    INTEGER(AUDIO, mute, 0, 1, 0),
    FIELD(CARDS, card1, PATH),
    INTEGER(CARDS, card2, 0, 1, 0),
    FIELD(CARDS, card2_path, PATH),
    INTEGER(LAUNCHER, skip, 0, 1, 0),
    RECENT(1), RECENT(2), RECENT(3), RECENT(4), RECENT(5), RECENT(6), RECENT(7), RECENT(8),
    NAMED(KEYBOARD, "ok", keyboard_ok, BINDING, 0, 0, 0),
    NAMED(GAMEPAD, "ok", gamepad_ok, BINDING, 0, 0, 0),
    INTEGER(GAMEPAD, stick_sensitivity, 10, 500, 100),
    INTEGER(GAMEPAD, stick_invert_y, 0, 1, 0),
    NAMED(MOUSE, "ok", mouse_ok, BINDING, 0, 0, 0),
    NAMED(MOUSE, "sensitivity", mouse_sensitivity, NUMBER, 10, 500, 100),
    NAMED(MOUSE, "invert_y", mouse_invert_y, NUMBER, 0, 1, 0)
};

enum {
    FIXED_FIELDS = sizeof(fields) / sizeof(*fields),
    OPTION_FIELDS = FIXED_FIELDS + 3 * PC_USER_BUTTONS,
    FIELD_COUNT = OPTION_FIELDS + PC_OPT_COUNT
};

static const char *const filters[] = {"nearest", "linear"};
static const char *const fits[] = {"4:3", "integer", "stretch"};

const char *pc_user_button_name(int index) {
    return index >= 0 && index < PC_USER_BUTTONS ? buttons[index] : "";
}

void pc_user_config_init(PcUserConfig *config) {
    memset(config, 0, sizeof(*config));
    config->scale = 2;
    config->volume = 100;
    config->mouse_sensitivity = config->stick_sensitivity = 100;
    strcpy(config->renderer, "auto");
    for (int i = 0; i < PC_OPT_COUNT; i++) config->options[i] = pc_option_row((PcOptionId)i)->fallback;
}

static Field field_at(int index) {
    if (index < FIXED_FIELDS) return fields[index];
    if (index >= OPTION_FIELDS) {
        PcOptionId id = (PcOptionId)(index - OPTION_FIELDS);
        /* a row whose value is kept elsewhere has no key here: no line's section is SECTION_COUNT */
        return (Field){pc_option_in_config(id) ? OPTIONS : (Section)SECTION_COUNT, pc_option_row(id)->key, OPTION,
                       offsetof(PcUserConfig, options) + (size_t)id * sizeof(int), id, 0, pc_option_row(id)->fallback};
    }

    int button = (index - FIXED_FIELDS) % PC_USER_BUTTONS;
    int pad = index >= FIXED_FIELDS + PC_USER_BUTTONS;
    int mouse = index >= FIXED_FIELDS + 2 * PC_USER_BUTTONS;
    size_t offset = mouse ? offsetof(PcUserConfig, mouse) : pad ? offsetof(PcUserConfig, gamepad) : offsetof(PcUserConfig, keyboard);
    return (Field){mouse ? MOUSE : pad ? GAMEPAD : KEYBOARD, buttons[button], BINDING,
                   offset + (size_t)button * PC_USER_BINDING_MAX, 0, 0, 0};
}

static char *trim(char *text) {
    char *end;

    while (isspace((unsigned char)*text)) text++;
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) *--end = 0;
    return text;
}

static void warning(const char *path, unsigned line, const char *key) {
    if (path != NULL) {
        fprintf(stderr, "pc_game: config %s:%u: invalid %s; using default\n", path, line, key);
    }
}

static int number(const char *value, int low, int high) {
    char *end;
    long n;

    if (!isdigit((unsigned char)*value)) return -1;
    errno = 0;
    n = strtol(value, &end, 10);
    return errno != 0 || *end != 0 || n < low || n > high ? -1 : (int)n;
}

static int choice(const char *value, const char *const *names, int count) {
    for (int i = 0; i < count; i++) {
        if (strcmp(value, names[i]) == 0) return i;
    }
    return -1;
}

/* Quoted paths use \", \\, \n, \r and \t. A nonquoted path keeps its interior bytes literally. */
static int unquote(const char *value, char decoded[PC_USER_PATH_MAX]) {
    size_t n = 0;

    for (size_t i = 1; value[i] != 0; i++) {
        char c = value[i];
        if (c == '"') {
            decoded[n] = 0;
            return value[i + 1] == 0 ? 0 : -1;
        }
        if (c == '\\') {
            c = value[++i];
            switch (c) {
                case 'n': c = '\n'; break;
                case 'r': c = '\r'; break;
                case 't': c = '\t'; break;
                case '\\': case '"': break;
                default: return -1;
            }
        }
        if (n + 1 == PC_USER_PATH_MAX) return -1;
        decoded[n++] = c;
    }
    return -1;
}

/* The card's own 2.0 file (`path` is UTF-8). */
static PcPathThere card20_there(const char *path) {
    char source[PC_USER_PATH_MAX], card20[PC_USER_PATH_MAX];

    strcpy(source, path);
    for (char *p = source; *p != 0; p++) if (*p == '\\') *p = '/';
    return card20_path(source, card20, sizeof(card20)) == 0 ? pc_path_there(card20) : PC_PATH_MISSING;
}

/* Decide what a path without the UTF-8 mark means; `out` gets the full path, as UTF-8 unless the result is unsure. */
static PcOldPath old_path(const char *config, const char *value, int card, char *out) {
    char bytes[PC_USER_PATH_MAX], name[PC_USER_PATH_MAX], old[PC_USER_PATH_MAX];
    unsigned page = pc_old_page();
    PcPathThere old_there = PC_PATH_UNKNOWN, there = PC_PATH_UNKNOWN;
    int decodes = -1;

    if (page == PC_PAGE_NONE || page == PC_PAGE_UTF8 || pc_path_ascii(value)) return PC_OLD_PATH_SAME;
    if (strlen(value) < sizeof(bytes)) {
        strcpy(bytes, value);
        /* the card code changes every \ byte before Windows sees the name, also inside a two-byte letter */
        for (char *p = bytes; card && *p != 0; p++) if (*p == '\\') *p = '/';
        decodes = pc_old_name(page, bytes, name, sizeof(name));
    }
    if (decodes >= 0 && pc_user_disc_path(config, name, old, sizeof(old)) != 0) decodes = -1;
    if (decodes >= 0) old_there = pc_path_there(old);
    if (pc_path_utf8(value) && pc_user_disc_path(config, value, out, PC_USER_PATH_MAX) == 0) there = pc_path_there(out);
    PcOldPath pick = pc_old_path_pick(value, page, decodes > 0, old_there, there);
    if (pick == PC_OLD_PATH_OLD || pick == PC_OLD_PATH_BOTH) strcpy(out, old);
    /* nothing on the disk says UTF-8: a mark would make a guess final */
    if (pick == PC_OLD_PATH_UTF8 && there != PC_PATH_THERE && !(card && card20_there(out) == PC_PATH_THERE)) return PC_OLD_PATH_NEITHER;
    return pick;
}

int pc_user_path_no_folder(const char *path) { return PC_WINDOWS_PATHS && pc_path_drive_relative(path); }

/* 1 good, 0 bad (`out` is empty), -1 a drive without a folder (`out` keeps the text, for the player to repair). */
static int parse_path(const char *path, const char *value, char *out, int quotes, int empty_ok, int card, PcOldPath *pick) {
    char decoded[PC_USER_PATH_MAX];

    *out = 0;
    if (quotes && *value == '"') {
        if (unquote(value, decoded) != 0) return 0;
        value = decoded;
    }
    if (*value == 0) return empty_ok;
    if (pc_user_path_no_folder(value)) {
        if (strlen(value) >= PC_USER_PATH_MAX) return 0;
        strcpy(out, value);
        return -1;
    }
    /* a marked path that is not UTF-8 was changed by 1.0.1 or an old editor */
    if (*pick != PC_OLD_PATH_UTF8 || !pc_path_utf8(value)) *pick = old_path(path, value, card, out);
    if (*pick == PC_OLD_PATH_OLD || *pick == PC_OLD_PATH_BOTH) return 1;
    if (pc_user_disc_path(path, value, out, PC_USER_PATH_MAX) == 0) return 1;
    *out = 0;
    return 0;
}

/* No card is made for a name that may be read wrongly: 1 when `path` has other than plain letters and neither its 1.0 card nor its 2.0
 * card is there. A mark is no proof: 1.0.1 changes a path and leaves the mark above it. */
static int card_absent(const char *path) {
    unsigned page = pc_old_page();
    return page != PC_PAGE_NONE && page != PC_PAGE_UTF8 && !pc_path_ascii(path) && pc_path_there(path) != PC_PATH_THERE &&
           card20_there(path) != PC_PATH_THERE;
}

static int card_slot(Field field) {
    return field.offset == offsetof(PcUserConfig, card1) ? 0 : field.offset == offsetof(PcUserConfig, card2_path) ? 1 : -1;
}

/* *pick: PC_OLD_PATH_UTF8 for a path with the mark; gets what a path without it was taken for. */
static int apply_value(PcUserConfig *config, Field field, const char *path, const char *value, int quoted_disc, PcOldPath *pick) {
    /* A native config member at its offsetof, with the type from the matching field entry. */
    void *out = (char *)config + field.offset;
    int i, slot;

    switch (field.kind) {
        case NUMBER:
            i = number(value, field.low, field.high);
            *(int *)out = i < 0 ? field.fallback : i;
            return i >= 0 || (field.low > field.fallback && strcmp(value, "0") == 0);
        case FULLSCREEN:
            i = strcmp(value, "true") == 0 || strcmp(value, "1") == 0;
            *(int *)out = i;
            return i || strcmp(value, "false") == 0 || strcmp(value, "0") == 0;
        case FILTER:
            i = choice(value, filters, sizeof(filters) / sizeof(*filters));
            *(PcUserFilter *)out = i < 0 ? PC_USER_FILTER_NEAREST : (PcUserFilter)i;
            return i >= 0;
        case FIT:
            i = choice(value, fits, sizeof(fits) / sizeof(*fits));
            *(PcUserFit *)out = i < 0 ? PC_USER_FIT_4_3 : (PcUserFit)i;
            return i >= 0;
        case RENDERER:
            i = strlen(value) < PC_USER_RENDERER_MAX && pc_user_renderer_available(value);
            strcpy(out, i ? value : "auto");
            return i;
        case DISC:
            return parse_path(path, value, out, quoted_disc, quoted_disc && *value == '"', 0, pick);
        case PATH:
            slot = card_slot(field);
            i = parse_path(path, value, out, 1, 1, slot >= 0, pick);
            if (i < 0) {
                if (slot >= 0) *config->card_unsure[slot] = *config->card_absent[slot] = 0;
                else i = *(char *)out = 0; /* a recent disc is only a shortcut */
            } else if (slot >= 0) {
                strcpy(config->card_unsure[slot], *pick == PC_OLD_PATH_UNSURE ? (const char *)out : "");
                strcpy(config->card_absent[slot], *pick != PC_OLD_PATH_UNSURE && card_absent(out) ? (const char *)out : "");
            }
            return i;
        case BINDING:
            if (strcmp(value, "default") == 0) {
                *(char *)out = 0;
                return 1;
            }
            i = *value != 0 && strlen(value) < PC_USER_BINDING_MAX;
            strcpy(out, i ? value : "");
            return i;
        case OPTION:
            i = pc_option_parse((PcOptionId)field.low, value);
            *(int *)out = i < 0 ? field.fallback : i;
            return i >= 0;
    }
    return 0;
}

typedef struct ConfigLine {
    struct ConfigLine *next;
    size_t length, start, end;
    int key, quoted_disc, section_anchor, utf8_mark, quoted_mark;
    PcOldPath old; /* of a path without the UTF-8 mark; PC_OLD_PATH_SAME otherwise */
    char text[];
} ConfigLine;

typedef struct {
    ConfigLine *first;
    ConfigLine *keys[FIELD_COUNT];
    ConfigLine *sections[SECTION_COUNT];
    const char *eol;
    int unicode; /* the file was UTF-16: every path in it is Unicode, mark or no mark */
} ConfigFile;

typedef struct {
    Section section;
    int quoted_disc, utf8_path;
    int unicode; /* a UTF-16 file: each path is Unicode as if it had the mark */
} ParseState;

/* The writer records the effective assignment of each key and byte offsets around its value. Earlier duplicates
 * remain untouched. The same parse also finds where to append keys to the last occurrence of each section. */
/* Returns 1 for a section or key this program knows (its value may still be refused), 0 for another line with something on it, -1 for an
 * empty line, a comment or a mark. */
static int parse_line(PcUserConfig *config, ParseState *state, const char *path, unsigned lineno, int warn,
                      const char *raw, size_t len, ConfigLine *line) {
    char buf[INI_LINE_MAX], *key, *eq, *value;
    const char *diag = warn ? path : NULL;
    int field_index;
    int quoted_disc = state->quoted_disc, utf8_path = state->utf8_path || state->unicode;

    state->quoted_disc = state->utf8_path = 0;
    if (len && raw[len - 1] == '\n') len--;
    if (len >= sizeof(buf) || memchr(raw, 0, len) != NULL ||
        (len >= LEGACY_LINE_MAX && !quoted_disc && state->section <= GAMEPAD)) {
        warning(diag, lineno, "line (too long or contains NUL)");
        return 0;
    }
    memcpy(buf, raw, len);
    buf[len] = 0;
    /* Keep CRLF outside the value span, including for empty assignments. */
    if (len && buf[len - 1] == '\r') buf[len - 1] = 0;
    key = trim(buf);
    if (strcmp(key, QUOTED_DISC) == 0) {
        state->quoted_disc = 1;
        state->utf8_path = utf8_path;
        if (line != NULL) line->quoted_mark = 1;
    } else if (strcmp(key, UTF8_PATH) == 0) {
        state->utf8_path = 1;
        if (line != NULL) line->utf8_mark = 1;
    }
    if (*key == 0 || *key == '#' || *key == ';') return -1;
    if (*key == '[') {
        size_t length = strlen(key);

        state->section = UNKNOWN_SECTION;
        if (length >= 2 && key[length - 1] == ']') {
            key[length - 1] = 0;
            int i = choice(++key, sections, SECTION_COUNT);
            if (i >= 0) state->section = (Section)i;
        }
        if (state->section == UNKNOWN_SECTION) warning(diag, lineno, "section");
        else if (line != NULL) line->section_anchor = 1;
        return state->section != UNKNOWN_SECTION;
    }
    eq = strchr(key, '=');
    if (eq == NULL) {
        warning(diag, lineno, "line (expected key=value)");
        return 0;
    }
    if (line != NULL) line->section_anchor = 1;
    *eq++ = 0;
    key = trim(key);
    value = trim(eq);
    for (field_index = 0; field_index < FIELD_COUNT; field_index++) {
        Field field = field_at(field_index);
        if (field.section != state->section || strcmp(field.name, key) != 0) continue;
        if (line != NULL) {
            line->key = field_index;
            line->start = (size_t)(value - buf);
            line->end = line->start + strlen(value);
        }
        if (line != NULL) line->quoted_disc = quoted_disc;
        PcOldPath pick = utf8_path ? PC_OLD_PATH_UTF8 : PC_OLD_PATH_SAME;
        int result = apply_value(config, field, path, value, quoted_disc, &pick);
        if (result == 0) warning(diag, lineno, key);
        if (result < 0 && diag != NULL) fprintf(stderr, "pc_game: config %s:%u: %s " PC_USER_NO_FOLDER "\n", path, lineno, key);
        if (line != NULL) line->old = utf8_path && pick == PC_OLD_PATH_UTF8 ? PC_OLD_PATH_SAME : pick;
        if (diag != NULL && pick == PC_OLD_PATH_BOTH) {
            fprintf(stderr, "pc_game: config %s:%u: two files fit this %s: using \"%s\" as version 1.0.1 did, not \"%s\"\n",
                    path, lineno, key, (const char *)config + field.offset, value);
        }
        return 1;
    }
    warning(diag, lineno, key);
    return 0;
}

/* More than any settings file this program writes (eight recent discs of the longest path fit ten times). */
#define CONFIG_FILE_MAX (1024 * 1024)

/* What a read found: lines with something on them, those this program knows, and bytes that are no text. */
typedef struct {
    int real, understood, binary;
} ReadFacts;

/* The file's bytes, with a 0 behind them; NULL with errno (EFBIG: more than CONFIG_FILE_MAX). */
static char *read_bytes(FILE *file, size_t *size) {
    char *bytes = malloc(CONFIG_FILE_MAX + 2);
    size_t n = 0, got;

    if (bytes == NULL) return NULL;
    while (n <= CONFIG_FILE_MAX && (got = fread(bytes + n, 1, CONFIG_FILE_MAX + 1 - n, file)) > 0) n += got;
    if (ferror(file) || n > CONFIG_FILE_MAX) {
        int saved = ferror(file) ? (errno ? errno : EIO) : EFBIG;
        free(bytes);
        errno = saved;
        return NULL;
    }
    bytes[n] = 0;
    *size = n;
    return bytes;
}

/* An editor's UTF-16 file (it starts with the byte-order mark FF FE or FE FF) as UTF-8: a new block, or NULL when it is not sound UTF-16
 * (an odd length, half a pair). */
static char *from_utf16(const unsigned char *in, size_t size, size_t *out_size) {
    int big = in[0] == 0xFE;
    char *out = malloc(size * 2 + 1); /* two bytes become at most three, four become four */
    size_t n = 0;

    if (out == NULL || size % 2 != 0) {
        free(out);
        return NULL;
    }
    for (size_t i = 2; i < size; i += 2) {
        uint32_t c = big ? (uint32_t)in[i] << 8 | in[i + 1] : (uint32_t)in[i + 1] << 8 | in[i];
        if (c >= 0xD800 && c <= 0xDBFF && i + 3 < size) {
            uint32_t low = big ? (uint32_t)in[i + 2] << 8 | in[i + 3] : (uint32_t)in[i + 3] << 8 | in[i + 2];
            if (low >= 0xDC00 && low <= 0xDFFF) {
                c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
                i += 2;
            }
        }
        if (c >= 0xD800 && c <= 0xDFFF) {
            free(out);
            return NULL;
        }
        if (c < 0x80) {
            out[n++] = (char)c;
        } else if (c < 0x800) {
            out[n++] = (char)(0xC0 | c >> 6);
            out[n++] = (char)(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            out[n++] = (char)(0xE0 | c >> 12);
            out[n++] = (char)(0x80 | (c >> 6 & 0x3F));
            out[n++] = (char)(0x80 | (c & 0x3F));
        } else {
            out[n++] = (char)(0xF0 | c >> 18);
            out[n++] = (char)(0x80 | (c >> 12 & 0x3F));
            out[n++] = (char)(0x80 | (c >> 6 & 0x3F));
            out[n++] = (char)(0x80 | (c & 0x3F));
        }
    }
    out[n] = 0;
    *out_size = n;
    return out;
}

/* The settings as text. A text editor may have saved them with a byte-order mark, or as UTF-16 (Notepad's "Unicode"): the mark is left
 * out and UTF-16 is read as the UTF-8 it stands for, so a save writes the file back as plain UTF-8. */
static int read_settings(FILE *file, const char *path, PcUserConfig *config, ConfigFile *preserve, int warn, ReadFacts *facts) {
    size_t size = 0, at = 0;
    char *bytes = read_bytes(file, &size);
    ConfigLine **append = preserve != NULL ? &preserve->first : NULL;
    ParseState state = {.section = GAME};
    unsigned lineno = 0;
    int result = 0;

    /* byte buffer bytes: the file's text, never a record */
    if (bytes == NULL) return -1;
    if (size >= 2 && (memcmp(bytes, "\xFF\xFE", 2) == 0 || memcmp(bytes, "\xFE\xFF", 2) == 0)) {
        size_t decoded_size = 0;
        char *decoded = from_utf16((const unsigned char *)bytes, size, &decoded_size);
        if (decoded != NULL) {
            free(bytes);
            bytes = decoded;
            size = decoded_size;
            /* the editor wrote Unicode: no path of this file is in the PC's old code page, and none is guessed */
            state.unicode = 1;
            if (preserve != NULL) preserve->unicode = 1;
        }
    } else if (size >= 3 && memcmp(bytes, "\xEF\xBB\xBF", 3) == 0) {
        at = 3;
    }
    if (facts != NULL) facts->binary = memchr(bytes + at, 0, size - at) != NULL;
    while (at < size) {
        const char *raw = bytes + at, *end = memchr(raw, '\n', size - at);
        size_t len = end != NULL ? (size_t)(end - raw) + 1 : size - at;
        ConfigLine *line = NULL;

        at += len;
        if (preserve != NULL) {
            line = malloc(sizeof(*line) + len);
            if (line == NULL) {
                result = -1;
                break;
            }
            *line = (ConfigLine){.length = len, .key = -1};
            memcpy(line->text, raw, len);
            *append = line;
            append = &line->next;
            if (preserve->eol == NULL && raw[len - 1] == '\n') {
                preserve->eol = len >= 2 && raw[len - 2] == '\r' ? "\r\n" : "\n";
            }
        }
        int known = parse_line(config, &state, path, ++lineno, warn, raw, len, line);
        if (facts != NULL && known >= 0) {
            facts->real++;
            facts->understood += known;
        }
        if (preserve != NULL) {
            if (line->section_anchor && state.section < SECTION_COUNT) preserve->sections[state.section] = line;
            if (line->key >= 0) preserve->keys[line->key] = line;
        }
    }
    free(bytes);
    return result;
}

int pc_user_config_damaged(FILE *file, const char *path, char *why, size_t size) {
    PcUserConfig scratch;
    ReadFacts facts = {0};
    int saved;

    pc_user_config_init(&scratch);
    errno = 0;
    if (read_settings(file, path, &scratch, NULL, 0, &facts) != 0) {
        saved = errno;
        snprintf(why, size, "%s", saved == EFBIG ? "it is too large" : saved ? strerror(saved) : "it cannot be read");
        return 1;
    }
    if (facts.binary) {
        snprintf(why, size, "it is not a text file");
        return 1;
    }
    if (facts.real != 0 && facts.understood == 0) {
        snprintf(why, size, "nothing in it is a setting");
        return 1;
    }
    return 0;
}

/* Set once, at the start, when the settings file is not one this program may write (features/settings/settings_open.h). */
static int no_writes;

void pc_user_config_no_writes(void) { no_writes = 1; }

int pc_user_config_writes_off(void) { return no_writes; }

int pc_user_config_parse(FILE *file, const char *path, PcUserConfig *config) {
    return read_settings(file, path, config, NULL, 1, NULL);
}

static const char config_template[] =
    "# Mega Man Legends PC player settings; see docs/playing.md\n"
    "[game]\n# disc=/absolute/path/to/your/disc.chd\n"
    "scale=2\nfullscreen=false\n# audio_latency=67\n\n"
    "[keyboard]\n# cross=Z\n\n[gamepad]\n# cross=south\n\n"
    "[display]\n# monitor=0\n# filter=nearest\n# fit=4:3\n# renderer=auto\n\n"
    "[audio]\n# volume=100\n# mute=0\n\n"
    "[cards]\n# card1=\n# card2=0\n# card2_path=\n\n"
    "[launcher]\n# skip=0\n# recent1=\n# recent2=\n# recent3=\n# recent4=\n"
    "# recent5=\n# recent6=\n# recent7=\n# recent8=\n\n"
    "[mouse]\n# square=left\n# sensitivity=100\n# invert_y=0\n\n"
    "[options]\n# game.fast_loading=on\n";

int pc_user_config_load(const char *path, PcUserConfig *config, int *created, char *err, size_t size) {
    FILE *file;
    int result;

    pc_user_config_init(config);
    if (created != NULL) *created = 0;
    file = fopen(path, "rb");
    if (file == NULL && errno == ENOENT) {
        if (created == NULL || no_writes) return 0;
        if (pc_user_ensure_parent(path, err, size) != 0) return -1;
        file = fopen(path, "wx");
        if (file != NULL) {
            result = fputs(config_template, file);
            if (fclose(file) != 0 || result == EOF) {
                snprintf(err, size, "cannot write config %s", path);
                return -1;
            }
            *created = 1;
            return 0;
        }
        if (errno == EEXIST) file = fopen(path, "rb");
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

void pc_user_config_add_recent(PcUserConfig *config, const char *disc) {
    char resolved[PC_USER_PATH_MAX], previous[PC_USER_PATH_MAX];
    size_t count = 0;

    if (pc_user_resolve_path(disc, resolved) != 0) return;
    for (size_t i = 0; i < PC_USER_RECENT_MAX && count < PC_USER_RECENT_MAX - 1; i++) {
        const char *entry = config->recent[i];
        if (*entry == 0 ||
            (pc_user_resolve_path(entry, previous) == 0 && strcmp(resolved, previous) == 0)) continue;
        if (i != count) strcpy(config->recent[count], entry);
        count++;
    }
    memmove(config->recent[1], config->recent[0], count * sizeof(config->recent[0]));
    strcpy(config->recent[0], resolved);
    for (size_t i = count + 1; i < PC_USER_RECENT_MAX; i++) config->recent[i][0] = 0;
}

static int path_needs_quotes(const char *value) {
    size_t len = strlen(value);
    return len && (isspace((unsigned char)*value) || isspace((unsigned char)value[len - 1]) ||
                   strpbrk(value, "\r\n") != NULL);
}

static void quote_path(char out[INI_LINE_MAX], const char *value) {
    size_t n = 0;
    out[n++] = '"';
    for (; *value != 0; value++) {
        char c = *value;
        switch (c) {
            case '\n': out[n++] = '\\'; c = 'n'; break;
            case '\r': out[n++] = '\\'; c = 'r'; break;
            case '\t': out[n++] = '\\'; c = 't'; break;
            case '\\': case '"': out[n++] = '\\'; break;
        }
        out[n++] = c;
    }
    out[n++] = '"';
    out[n] = 0;
}

/* Convert model values to comparable text first. Path quoting is applied only when writing. */
static int value_text(const PcUserConfig *config, Field field, char out[INI_LINE_MAX]) {
    const void *src = (const char *)config + field.offset;
    const char *value = src;
    size_t capacity;
    int n;

    switch (field.kind) {
        case NUMBER:
            n = *(const int *)src;
            if (n != field.fallback && (n < field.low || n > field.high)) return -1;
            snprintf(out, INI_LINE_MAX, "%d", n);
            return 0;
        case FULLSCREEN:
            n = *(const int *)src;
            if (n != 0 && n != 1) return -1;
            strcpy(out, n ? "true" : "false");
            return 0;
        case FILTER:
            n = *(const PcUserFilter *)src;
            if ((unsigned)n >= sizeof(filters) / sizeof(*filters)) return -1;
            strcpy(out, filters[n]);
            return 0;
        case FIT:
            n = *(const PcUserFit *)src;
            if ((unsigned)n >= sizeof(fits) / sizeof(*fits)) return -1;
            strcpy(out, fits[n]);
            return 0;
        case OPTION:
            if (field.section != OPTIONS) {
                *out = 0;
                return 0;
            }
            return pc_option_name((PcOptionId)field.low, *(const int *)src, out, INI_LINE_MAX);
        case RENDERER:
            capacity = PC_USER_RENDERER_MAX;
            break;
        case BINDING:
            capacity = PC_USER_BINDING_MAX;
            break;
        default:
            capacity = PC_USER_PATH_MAX;
            break;
    }
    if (memchr(value, 0, capacity) == NULL) return -1;
    if (field.kind == RENDERER && !pc_user_renderer_available(value)) return -1;
    if (field.kind == BINDING && path_needs_quotes(value)) return -1;
    strcpy(out, field.kind == BINDING && !*value ? "default" : value);
    return 0;
}

typedef struct {
    char *values[FIELD_COUNT];
    int utf8[FIELD_COUNT]; /* the value needs the UTF-8 mark */
    int drop_marks;        /* Windows: a rewritten value does not keep the mark above it */
    FILE *file;
    const char *eol;
    int at_line_start;
} ConfigWrite;

static void begin_line(ConfigWrite *out) {
    if (!out->at_line_start) fputs(out->eol, out->file);
    out->at_line_start = 1;
}

static void write_value(ConfigWrite *out, const char *value, int quoted) {
    if (quoted) {
        char quoted[INI_LINE_MAX];
        quote_path(quoted, value);
        fputs(quoted, out->file);
    } else {
        fputs(value, out->file);
    }
}

static void mark_utf8(ConfigWrite *out) {
    begin_line(out);
    fprintf(out->file, "%s%s", UTF8_PATH, out->eol);
}

static int quote_value(ConfigWrite *out, Field field, const char *value, int marked) {
    if (field.kind == PATH) return path_needs_quotes(value) || *value == '"';
    if (field.kind != DISC) return 0;
    if (marked) return 1;
    if (path_needs_quotes(value) || *value == 0) {
        begin_line(out);
        fprintf(out->file, "%s%s", QUOTED_DISC, out->eol);
        return 1;
    }
    return 0;
}

static void append_keys(ConfigWrite *out, const ConfigFile *source, Section section, int header) {
    for (int i = 0; i < FIELD_COUNT; i++) {
        Field field = field_at(i);
        if (field.section != section || source->keys[i] != NULL || out->values[i] == NULL) continue;

        begin_line(out);
        if (header) {
            fprintf(out->file, "# %s%s[%s]%s", section_comments[section], out->eol, sections[section], out->eol);
            header = 0;
        }
        if (out->utf8[i]) mark_utf8(out);
        int quoted = quote_value(out, field, out->values[i], 0);
        fprintf(out->file, "%s=", field.name);
        write_value(out, out->values[i], quoted);
        fputs(out->eol, out->file);
    }
}

/* The key that `line` assigns, when this save rewrites it; else -1. */
static int rewritten(const ConfigFile *source, const ConfigWrite *out, const ConfigLine *line) {
    return line != NULL && line->key >= 0 && source->keys[line->key] == line && out->values[line->key] != NULL ? line->key : -1;
}

static void write_config(const ConfigFile *source, ConfigWrite *out) {
    for (ConfigLine *line = source->first; line != NULL; line = line->next) {
        int key = rewritten(source, out, line), next = -1;
        if (line->utf8_mark && out->drop_marks &&
            rewritten(source, out, line->next != NULL && line->next->quoted_mark ? line->next->next : line->next) >= 0) continue;
        if (line->quoted_mark) next = rewritten(source, out, line->next);
        if (next >= 0 && out->utf8[next]) mark_utf8(out);
        if (key >= 0) {
            Field field = field_at(key);
            if (out->utf8[key] && !line->quoted_disc) mark_utf8(out);
            int quoted = quote_value(out, field, out->values[key], line->quoted_disc);
            fwrite(line->text, 1, line->start, out->file);
            write_value(out, out->values[key], quoted);
            fwrite(line->text + line->end, 1, line->length - line->end, out->file);
        } else {
            fwrite(line->text, 1, line->length, out->file);
        }
        out->at_line_start = line->text[line->length - 1] == '\n';
        for (int s = 0; s < SECTION_COUNT; s++) {
            if (source->sections[s] == line) append_keys(out, source, (Section)s, 0);
        }
    }
    for (int s = 0; s < SECTION_COUNT; s++) {
        if (source->sections[s] == NULL) append_keys(out, source, (Section)s, 1);
    }
}

static int replace_config(const char *path, const ConfigFile *source, ConfigWrite *out, mode_t mode, int use_template) {
    char tmp[PC_USER_PATH_MAX];
    const char *slash = pc_path_last_separator(path, PC_WINDOWS_PATHS);
    int prefix = slash == NULL ? 0 : (int)(slash - path);
    if (slash != NULL) ++prefix;
    int n = snprintf(tmp, sizeof(tmp), "%.*s.mml-config.XXXXXX", prefix, path);
    if (n < 0 || (size_t)n >= sizeof(tmp)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    int fd = mkstemp(tmp);
    if (fd < 0) return -1;

    int saved = 0;
    out->file = fdopen(fd, "wb");
    if (out->file == NULL) {
        saved = errno;
        close(fd);
    } else {
        if (use_template) fputs(config_template, out->file);
        else write_config(source, out);
        if (ferror(out->file) || fflush(out->file) != 0 || fchmod(fd, mode) != 0 || fsync(fd) != 0) {
            saved = errno ? errno : EIO;
        }
        if (fclose(out->file) != 0 && saved == 0) saved = errno;
    }
    if (saved == 0 && rename(tmp, path) == 0) return 0;

    if (saved == 0) saved = errno;
    unlink(tmp);
    errno = saved;
    return -1;
}

/* A path whose bytes stay as they are, without the mark. */
static int unmarked(PcOldPath old) { return old == PC_OLD_PATH_UNSURE || old == PC_OLD_PATH_NEITHER; }

/* `value` is an undecided path of the file, moved to another key (recent1..8): it moves without the mark. */
static int undecided(const ConfigFile *source, const PcUserConfig *before, const char *value) {
    for (int i = 0; i < FIXED_FIELDS; i++) {
        const ConfigLine *line = source->keys[i];
        if (line != NULL && unmarked(line->old) && strcmp((const char *)before + fields[i].offset, value) == 0) return 1;
    }
    return 0;
}

int pc_user_card_unsure(const PcUserConfig *config, int slot, char *err, size_t size) {
    const char *path = slot == 0 ? config->card1 : config->card2_path;
    if (*path == 0) return 0;
    if (pc_user_path_no_folder(path)) {
        snprintf(err, size, "Card %d: \"%s\" " PC_USER_NO_FOLDER ". No card was made or changed.", slot + 1, path);
        return 1;
    }
    if (strcmp(path, config->card_absent[slot]) == 0) {
        snprintf(err, size, "Card %d: there is no memory card \"%s\", from version 1.0 or 2.0. Put the card back, or choose another path. "
                            "To start a new card with this name, give it with --card%d. No card was made or changed.", slot + 1, path, slot + 1);
        return 1;
    }
    if (strcmp(path, config->card_unsure[slot]) != 0) return 0;
    snprintf(err, size, "Card %d: cannot tell which file \"%s\" is. Connect its drive, or choose the card's path again. "
                        "No card was made or changed.", slot + 1, path);
    return 1;
}

int pc_user_config_save(const char *path, const PcUserConfig *config, char *err, size_t size) {
    PcUserConfig before;
    ConfigFile source = {0};
    ConfigWrite out = {.at_line_start = 1};
    struct stat link;
    char *target = NULL;
    /* the one guard of every save (the launcher's Start, the Options pages, the key bindings): nothing is opened, made or replaced */
    if (no_writes) return 0;
    if (lstat(path, &link) == 0 && S_ISLNK(link.st_mode)) {
        target = realpath(path, NULL);
        if (target == NULL) {
            snprintf(err, size, "cannot resolve config %s: %s", path, strerror(errno));
            return -1;
        }
    }
    const char *destination = target != NULL ? target : path;
    FILE *file = fopen(destination, "rb");
    int reason = file == NULL ? errno : 0; /* kept at once: any later call, pc_old_page()'s into Windows too, may change errno */
    int result = -1, changed = 0, exists = file != NULL;
    unsigned page = pc_old_page();
    int convert = page != PC_PAGE_NONE && page != PC_PAGE_UTF8;
    mode_t mode = 0600;

    out.drop_marks = page != PC_PAGE_NONE;
    pc_user_config_init(&before);
    if (exists) {
        struct stat st;
        int read_ok = fstat(fileno(file), &st) == 0 && read_settings(file, path, &before, &source, 0, NULL) == 0;
        if (fclose(file) != 0 || !read_ok) {
            snprintf(err, size, "cannot read config %s", path);
            goto done;
        }
        mode = st.st_mode & 0777;
    } else if (reason != ENOENT) {
        snprintf(err, size, "cannot open config %s: %s", path, strerror(reason));
        goto done;
    }
    for (int i = 0; i < FIELD_COUNT; i++) {
        Field field = field_at(i);
        char old[INI_LINE_MAX], value[INI_LINE_MAX];

        if (value_text(config, field, value) != 0 || value_text(&before, field, old) != 0) {
            snprintf(err, size, "invalid config value for %s.%s", sections[field.section], field.name);
            goto done;
        }
        int slot = card_slot(field);
        PcOldPath was = source.keys[i] != NULL ? source.keys[i]->old : PC_OLD_PATH_SAME;
        /* An undecided path keeps its bytes. A decided one is written as marked UTF-8 even if nothing else changed. */
        if (slot >= 0 && *value && strcmp(value, config->card_unsure[slot]) == 0) continue;
        /* Save an explicit choice even when it matches today's default, so On stays On if a later version changes the default. */
        int first = field.kind == OPTION && field.section == OPTIONS && before.options[field.low] == PC_OPTION_FOLLOWS &&
                    config->options[field.low] != PC_OPTION_FOLLOWS;
        int is_path = field.kind == DISC || field.kind == PATH;
        /* a UTF-16 file goes back as plain UTF-8: each of its paths with other than plain letters then needs the mark, changed or not */
        int unicode = source.unicode && convert && is_path && source.keys[i] != NULL && !pc_path_ascii(value) && pc_path_utf8(value);
        if (!first && !unicode && strcmp(value, old) == 0 && (was == PC_OLD_PATH_SAME || unmarked(was))) continue;
        out.utf8[i] = is_path && convert && !pc_path_ascii(value) && pc_path_utf8(value) &&
                      !undecided(&source, &before, value);
        out.values[i] = strdup(value);
        if (out.values[i] == NULL) {
            snprintf(err, size, "out of memory saving config");
            goto done;
        }
        changed = 1;
    }
    if (exists && !changed) {
        result = 0;
        goto done;
    }
    if (!exists && pc_user_ensure_parent(path, err, size) != 0) goto done;

    out.eol = source.eol != NULL ? source.eol : "\n";
    result = replace_config(destination, &source, &out, mode, !changed);
    if (result != 0) snprintf(err, size, "cannot save config %s: %s", path, strerror(errno));

done:
    free(target);
    for (int i = 0; i < FIELD_COUNT; i++) free(out.values[i]);
    while (source.first != NULL) {
        ConfigLine *line = source.first;
        source.first = line->next;
        free(line);
    }
    return result;
}
