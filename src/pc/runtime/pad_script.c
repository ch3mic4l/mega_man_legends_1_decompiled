/* Scripted pad input (pad_script.h). */
#include "pad_script.h"

#include <stdio.h>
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
    Press press[PC_PAD_SCRIPT_MAX];
    int n;
    int nfired, nreleased;
    u16 last_mask;
    PcPadScriptEvent last[2 * PC_PAD_SCRIPT_MAX];
    int nlast;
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
        set_err(err, err_size, "--press: more than %s presses", "32");
        return -1;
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

int pc_pad_script_count(void) {
    return s.n;
}

static void note_event(int i, int released) {
    PcPadScriptEvent *e = &s.last[s.nlast++];
    size_t b;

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
    for (i = 0; i < s.n; i++) {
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

int pc_pad_script_fired(void) {
    return s.nfired;
}

int pc_pad_script_released(void) {
    return s.nreleased;
}

void pc_pad_script_reset(void) {
    memset(&s, 0, sizeof(s));
}
