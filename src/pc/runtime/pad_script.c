/* Scripted pad input (pad_script.h). */
#include "pad_script.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    PcMoment moment;
    u16 mask;
    u32 hold;
    int fired;
    int released;
    u32 release_pass;
} Press;

static struct {
    Press *press;                  /* the heap array, `cap` entries, `n` used */
    int n, cap;
    int open_from;                 /* every press before this index is released: pc_pad_script_step starts here */
    int nfired, nreleased;
    u16 last_mask;
    PcPadScriptEvent *last;        /* the events of the last step, `last_cap` entries, `nlast` used */
    int nlast, last_cap;
} s;

static const struct {
    const char *name;
    u16 mask;
} buttons[] = {
    {"SELECT", PC_PAD_SELECT}, {"START", PC_PAD_START},       {"UP", PC_PAD_UP},         {"RIGHT", PC_PAD_RIGHT},
    {"DOWN", PC_PAD_DOWN},     {"LEFT", PC_PAD_LEFT},         {"L1", PC_PAD_L1},         {"L2", PC_PAD_L2},
    {"R1", PC_PAD_R1},         {"R2", PC_PAD_R2},             {"TRIANGLE", PC_PAD_TRIANGLE}, {"CIRCLE", PC_PAD_CIRCLE},
    {"CROSS", PC_PAD_CROSS},   {"SQUARE", PC_PAD_SQUARE},
};

static void set_err(char *err, size_t n, const char *fmt, const char *a) {
    if (err != NULL && n != 0) {
        snprintf(err, n, fmt, a);
    }
}

u16 pc_pad_button_from_name(const char *name, size_t len) {
    size_t i;

    for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++) {
        if (strlen(buttons[i].name) == len && memcmp(buttons[i].name, name, len) == 0) {
            return buttons[i].mask;
        }
    }
    return 0;
}

int pc_pad_script_add(const char *moment, const char *what, char *err, size_t err_size) {
    Press *p;
    const char *q = what, *comma;
    char why[160];
    size_t end;

    if (s.n >= PC_PAD_SCRIPT_MAX) {
        char bound[16];

        snprintf(bound, sizeof(bound), "%d", PC_PAD_SCRIPT_MAX);
        set_err(err, err_size, "--press: more than %s presses", bound);
        return -1;
    }
    if (s.n == s.cap) {
        int cap = s.cap != 0 ? s.cap * 2 : 256;
        Press *grown = realloc(s.press, (size_t)cap * sizeof(*grown));

        if (grown == NULL) {
            set_err(err, err_size, "--press: %s", "out of memory");
            return -1;
        }
        s.press = grown;
        s.cap = cap;
    }
    p = &s.press[s.n];
    memset(p, 0, sizeof(*p));
    if (pc_moment_parse(moment, &p->moment, why, sizeof(why)) != 0) {
        set_err(err, err_size, "--press: %s", why);
        return -1;
    }
    comma = strchr(what, ',');
    end = comma != NULL ? (size_t)(comma - what) : strlen(what);
    p->hold = PC_PAD_SCRIPT_HOLD;
    while (q < what + end) {
        const char *plus = memchr(q, '+', (size_t)(what + end - q));
        size_t len = plus != NULL ? (size_t)(plus - q) : (size_t)(what + end - q);
        u16 m = pc_pad_button_from_name(q, len);

        if (m == 0) {
            set_err(err, err_size,
                    "--press: not a button name (SELECT START UP RIGHT DOWN LEFT L1 L2 R1 R2 TRIANGLE CIRCLE CROSS SQUARE): %s", what);
            return -1;
        }
        p->mask |= m;
        q += len + (plus != NULL ? 1 : 0);
        if (plus != NULL && q >= what + end) {
            set_err(err, err_size, "--press: a button name is missing after '+': %s", what);
            return -1;
        }
    }
    if (p->mask == 0) {
        set_err(err, err_size, "--press: no button: %s", what);
        return -1;
    }
    if (comma != NULL) {
        unsigned long long v = 0;
        const char *d = comma + 1;

        if (*d == 0) {
            set_err(err, err_size, "--press: no hold after ',': %s", what);
            return -1;
        }
        for (; *d != 0; d++) {
            if (*d < '0' || *d > '9' || (v = v * 10 + (unsigned)(*d - '0')) > PC_PAD_SCRIPT_HOLD_MAX) {
                set_err(err, err_size, "--press: the hold is not a count in 1..1000000 passes: %s", what);
                return -1;
            }
        }
        if (v < 1) {
            set_err(err, err_size, "--press: the hold is not a count in 1..1000000 passes: %s", what);
            return -1;
        }
        p->hold = (u32)v;
    }
    s.n++;
    return 0;
}

int pc_pad_script_add_pass(u32 pass, u16 mask, u32 hold, char *err, size_t err_size) {
    char moment[16];
    int n = s.n;

    if (mask == 0 || hold < 1 || hold > PC_PAD_SCRIPT_HOLD_MAX || pass < 1 || pass > 0x7FFFFFFFu) {
        set_err(err, err_size, "--press: %s", "a live press needs a pass of at least 1, a button and a hold in 1..1000000 passes");
        return -1;
    }
    snprintf(moment, sizeof(moment), "pass:%u", (unsigned)pass);
    if (pc_pad_script_add(moment, "UP", err, err_size) != 0) {
        return -1;
    }
    s.press[n].mask = mask;
    s.press[n].hold = hold;
    return 0;
}

/* a line of a press script file, comment and blanks removed: the two words. 0 = a blank line, 1 = both words found, -1 = not two words */
static int split_line(char *line, char **moment, char **what) {
    char *hash = strchr(line, '#'), *w;
    size_t len;

    if (hash != NULL) {
        *hash = 0;
    }
    len = strlen(line);
    while (len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t' || line[len - 1] == '\r' || line[len - 1] == '\n')) {
        line[--len] = 0;
    }
    w = line + strspn(line, " \t");
    if (*w == 0) {
        return 0;
    }
    *moment = w;
    w += strcspn(w, " \t");
    if (*w == 0) {
        return -1;
    }
    *w++ = 0;
    w += strspn(w, " \t");
    *what = w;
    return *w == 0 || w[strcspn(w, " \t")] != 0 ? -1 : 1;
}

int pc_pad_script_add_file(const char *path, char *err, size_t err_size) {
    char line[1024], why[200];
    int before = s.n, lineno = 0;
    FILE *f = fopen(path, "r");

    if (f == NULL) {
        set_err(err, err_size, "--press-file: cannot read %s", path);
        return -1;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        char *moment = NULL, *what = NULL;
        int kind;

        lineno++;
        if (strchr(line, '\n') == NULL && !feof(f)) {
            snprintf(err, err_size, "--press-file %s: line %d is longer than %d characters", path, lineno, (int)sizeof(line) - 2);
            goto fail;
        }
        kind = split_line(line, &moment, &what);
        if (kind == 0) {
            continue;
        }
        if (kind < 0) {
            snprintf(err, err_size, "--press-file %s: line %d is not `MOMENT BUTTON[+BUTTON...][,HOLD]`", path, lineno);
            goto fail;
        }
        if (pc_pad_script_add(moment, what, why, sizeof(why)) != 0) {
            snprintf(err, err_size, "--press-file %s: line %d: %s", path, lineno, strncmp(why, "--press: ", 9) == 0 ? why + 9 : why);
            goto fail;
        }
    }
    if (ferror(f)) {
        snprintf(err, err_size, "--press-file: cannot read %s", path);
        goto fail;
    }
    fclose(f);
    return s.n - before;
fail:
    fclose(f);
    s.n = before;
    return -1;
}

int pc_pad_script_count(void) {
    return s.n;
}

static void note_event(int i, int released) {
    PcPadScriptEvent *e;
    size_t b;

    if (s.nlast == s.last_cap) {
        int cap = s.last_cap != 0 ? s.last_cap * 2 : 16;
        PcPadScriptEvent *grown = realloc(s.last, (size_t)cap * sizeof(*grown));

        if (grown == NULL) {
            return;                     /* the run goes on without the line for this event */
        }
        s.last = grown;
        s.last_cap = cap;
    }
    e = &s.last[s.nlast++];

    e->index = i + 1;
    e->released = released;
    e->mask = s.press[i].mask;
    e->hold = s.press[i].hold;
    if (s.press[i].moment.after_cd) {
        snprintf(e->moment, sizeof(e->moment), "cd:%u+%u", (unsigned)s.press[i].moment.cd, (unsigned)s.press[i].moment.since);
    } else {
        snprintf(e->moment, sizeof(e->moment), "pass:%u", (unsigned)s.press[i].moment.pass);
    }
    e->buttons[0] = 0;
    for (b = 0; b < sizeof(buttons) / sizeof(buttons[0]); b++) {
        if ((e->mask & buttons[b].mask) != 0) {
            size_t used = strlen(e->buttons);

            snprintf(e->buttons + used, sizeof(e->buttons) - used, "%s%s", used != 0 ? "+" : "", buttons[b].name);
        }
    }
}

u16 pc_pad_script_step(const PcPassEvent *ev, int *changed) {
    u16 mask = 0;
    int i;

    s.nlast = 0;
    while (s.open_from < s.n && s.press[s.open_from].released) {
        s.open_from++;
    }
    for (i = s.open_from; i < s.n; i++) {
        Press *p = &s.press[i];

        if (!p->fired && pc_moment_met(&p->moment, ev)) {
            p->fired = 1;
            p->release_pass = ev->pass + p->hold;
            s.nfired++;
            note_event(i, 0);
        }
        if (p->fired && !p->released && ev->pass >= p->release_pass) {
            p->released = 1;
            s.nreleased++;
            note_event(i, 1);
        }
        if (p->fired && !p->released) {
            mask |= p->mask;
        }
    }
    *changed = mask != s.last_mask;
    s.last_mask = mask;
    return mask;
}

int pc_pad_script_events(PcPadScriptEvent *out, int cap) {
    int n = s.nlast < cap ? s.nlast : cap;

    if (n > 0) {
        memcpy(out, s.last, (size_t)n * sizeof(out[0]));
    }
    return n;
}

int pc_pad_script_event_count(void) {
    return s.nlast;
}

const PcPadScriptEvent *pc_pad_script_event(int i) {
    return i >= 0 && i < s.nlast ? &s.last[i] : NULL;
}

int pc_pad_script_fired(void) {
    return s.nfired;
}

int pc_pad_script_released(void) {
    return s.nreleased;
}

void pc_pad_script_reset(void) {
    free(s.press);
    free(s.last);
    memset(&s, 0, sizeof(s));
}
