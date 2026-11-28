/* Opt-in scripted pad-phase replay alignment (pad_phase.h). */
#include "pad_phase.h"

#include "pad.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    u32 pass;
    u16 mask; /* active-high button mask (~raw & 0xFFFF) */
} PadSample;

static struct {
    int active;
    PadSample *samples;
    int count;
    u16 shown_mask;
    int has_pending;
    u16 pending_mask;
    int force_before_sample;
    u32 kept_old;
    u32 early_new;
} st;

static void set_err(char *err, size_t n, const char *msg) {
    if (err != NULL && n != 0) {
        snprintf(err, n, "%s", msg);
    }
}

static int parse_u32_dec(const char *s, u32 *out) {
    unsigned long long v = 0;
    const char *p = s;

    if (*p == 0) {
        return -1;
    }
    for (; *p != 0; p++) {
        if (*p < '0' || *p > '9') {
            return -1;
        }
        v = v * 10u + (unsigned long long)(*p - '0');
        if (v > 0x7FFFFFFFull) {
            return -1;
        }
    }
    if (v < 1u) {
        return -1;
    }
    *out = (u32)v;
    return 0;
}

static int parse_u16_hex(const char *s, u16 *out) {
    unsigned long long v = 0;
    const char *p = s;
    int digits = 0;

    if (strncmp(p, "0x", 2) != 0 && strncmp(p, "0X", 2) != 0) {
        return -1;
    }
    p += 2;
    if (*p == 0) {
        return -1;
    }
    for (; *p != 0; p++) {
        unsigned d;

        if (*p >= '0' && *p <= '9') {
            d = (unsigned)(*p - '0');
        } else if (*p >= 'a' && *p <= 'f') {
            d = (unsigned)(*p - 'a' + 10);
        } else if (*p >= 'A' && *p <= 'F') {
            d = (unsigned)(*p - 'A' + 10);
        } else {
            return -1;
        }
        digits++;
        if (digits > 4) {
            return -1;
        }
        v = (v << 4) | d;
    }
    *out = (u16)v;
    return 0;
}

static int is_known_other_record(char tag) {
    return tag == 'T' || tag == 'S' || tag == 'C' || tag == 'D' || tag == 'E' || tag == 'F' || tag == 'I';
}

/* Parses the key=value fields after `P ` on a pad-sample line. Returns 0 on success, -1 on error. */
static int parse_pad_line(char *rest, u32 *out_pass, u16 *out_raw, char *why, size_t why_size) {
    int have_pass = 0, have_raw = 0;
    char *p = rest;

    while (*p != 0) {
        char *tok, *eq, *val;

        p += strspn(p, " \t");
        if (*p == 0) {
            break;
        }
        tok = p;
        p += strcspn(p, " \t");
        if (*p != 0) {
            *p++ = 0;
        }
        eq = strchr(tok, '=');
        if (eq == NULL || eq == tok) {
            snprintf(why, why_size, "malformed token `%s` on P line", tok);
            return -1;
        }
        val = eq;
        val++;
        if (*val == 0) {
            snprintf(why, why_size, "malformed token `%s` on P line", tok);
            return -1;
        }
        *eq = 0;
        if (strcmp(tok, "pass") == 0) {
            if (have_pass) {
                snprintf(why, why_size, "duplicate pass= on P line");
                return -1;
            }
            if (parse_u32_dec(val, out_pass) != 0) {
                snprintf(why, why_size, "invalid pass value `%s` on P line", val);
                return -1;
            }
            have_pass = 1;
        } else if (strcmp(tok, "raw") == 0) {
            if (have_raw) {
                snprintf(why, why_size, "duplicate raw= on P line");
                return -1;
            }
            if (parse_u16_hex(val, out_raw) != 0) {
                snprintf(why, why_size, "invalid raw value `%s` on P line", val);
                return -1;
            }
            have_raw = 1;
        }
    }
    if (!have_pass || !have_raw) {
        snprintf(why, why_size, "P line missing pass= or raw=0x...");
        return -1;
    }
    return 0;
}

int pc_pad_phase_load(const char *path, char *err, size_t err_size) {
    char line[4096], why[160], msg[320];
    FILE *f;
    PadSample *arr = NULL;
    int n = 0, cap = 0, lineno = 0;
    u32 last_pass = 0;

    if (path == NULL || *path == 0) {
        set_err(err, err_size, "--pad-phase-trace: empty path");
        return -1;
    }
    f = fopen(path, "r");
    if (f == NULL) {
        snprintf(msg, sizeof(msg), "--pad-phase-trace: cannot read %s", path);
        set_err(err, err_size, msg);
        return -1;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        char *p;
        size_t len;

        lineno++;
        if (strchr(line, '\n') == NULL && !feof(f)) {
            snprintf(msg, sizeof(msg), "--pad-phase-trace %s: line %d is longer than %d characters",
                     path, lineno, (int)sizeof(line) - 2);
            set_err(err, err_size, msg);
            goto fail;
        }
        len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) {
            line[--len] = 0;
        }
        p = line + strspn(line, " \t");
        if (*p == 0 || *p == '#') {
            continue;
        }
        if (p[0] == 'P' && (p[1] == ' ' || p[1] == '\t')) {
            u32 pass = 0;
            u16 raw = 0;

            if (parse_pad_line(p + 2, &pass, &raw, why, sizeof(why)) != 0) {
                snprintf(msg, sizeof(msg), "--pad-phase-trace %s: line %d: %s", path, lineno, why);
                set_err(err, err_size, msg);
                goto fail;
            }
            if (pass <= last_pass) {
                snprintf(msg, sizeof(msg), "--pad-phase-trace %s: line %d: pass %u is not greater than previous %u",
                         path, lineno, (unsigned)pass, (unsigned)last_pass);
                set_err(err, err_size, msg);
                goto fail;
            }
            if (n == cap) {
                int next_cap = cap != 0 ? cap * 2 : 1024;
                PadSample *grown = realloc(arr, (size_t)next_cap * sizeof(*grown));

                if (grown == NULL) {
                    set_err(err, err_size, "--pad-phase-trace: out of memory");
                    goto fail;
                }
                arr = grown;
                cap = next_cap;
            }
            arr[n].pass = pass;
            arr[n].mask = (u16)(~raw & 0xFFFFu);
            n++;
            last_pass = pass;
        } else if (is_known_other_record(p[0]) && (p[1] == 0 || p[1] == ' ' || p[1] == '\t')) {
            continue;
        } else {
            snprintf(msg, sizeof(msg), "--pad-phase-trace %s: line %d: unexpected trace record", path, lineno);
            set_err(err, err_size, msg);
            goto fail;
        }
    }
    if (ferror(f)) {
        snprintf(msg, sizeof(msg), "--pad-phase-trace: cannot read %s", path);
        set_err(err, err_size, msg);
        goto fail;
    }
    fclose(f);
    if (n == 0) {
        snprintf(msg, sizeof(msg), "--pad-phase-trace %s: no pad sample (P pass=... raw=0x...) rows", path);
        set_err(err, err_size, msg);
        free(arr);
        return -1;
    }
    free(st.samples);
    memset(&st, 0, sizeof(st));
    st.active = 1;
    st.samples = arr;
    st.count = n;
    return 0;
fail:
    fclose(f);
    free(arr);
    return -1;
}

int pc_pad_phase_active(void) {
    return st.active;
}

int pc_pad_phase_count(void) {
    return st.count;
}

int pc_pad_phase_lookup(u32 pass, u16 *out_mask) {
    int lo = 0, hi = st.count;

    if (!st.active || st.count == 0) {
        return 0;
    }
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;

        if (st.samples[mid].pass < pass) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo < st.count && st.samples[lo].pass == pass) {
        if (out_mask != NULL) {
            *out_mask = st.samples[lo].mask;
        }
        return 1;
    }
    return 0;
}

void pc_pad_phase_step(u32 pass, u16 want_mask) {
    u16 redux_mask = 0;
    int have_redux;

    if (!st.active) {
        return;
    }
    have_redux = pc_pad_phase_lookup(pass, &redux_mask);

    /* If a previous pass deferred a mask (e.g. a 1-pass pulse) and Redux sees that deferred mask on this pass
     * while the script has already moved on, commit the deferred mask now and defer the new mask. */
    if (st.has_pending && have_redux && redux_mask == st.pending_mask && want_mask != st.pending_mask) {
        st.shown_mask = st.pending_mask;
        pc_pad_set_mask(st.shown_mask);
        st.force_before_sample = 1;
        st.early_new++;
        st.pending_mask = want_mask;
        st.has_pending = 1;
        return;
    }

    if (want_mask == st.shown_mask) {
        st.has_pending = 0;
        st.force_before_sample = 0;
        return;
    }

    if (have_redux && redux_mask == st.shown_mask) {
        /* Redux still sees the old mask at this pass's Pads_update: keep shown_mask through Pads_update. */
        st.pending_mask = want_mask;
        st.has_pending = 1;
        st.force_before_sample = 0;
        st.kept_old++;
        return;
    }

    if (have_redux && redux_mask == want_mask) {
        /* Redux already sees the new mask at this pass's Pads_update: commit and ensure visible before sampling. */
        st.shown_mask = want_mask;
        pc_pad_set_mask(want_mask);
        st.has_pending = 0;
        st.force_before_sample = 1;
        st.early_new++;
        return;
    }

    /* Pass absent from trace or Redux saw neither old nor new: fall back to normal staging. */
    st.shown_mask = want_mask;
    pc_pad_set_mask(want_mask);
    st.has_pending = 0;
    st.force_before_sample = 0;
}

void pc_pad_phase_before_sample(void) {
    if (st.active && st.force_before_sample) {
        pc_pad_refresh_now();
        st.force_before_sample = 0;
    }
}

u32 pc_pad_phase_kept_old(void) {
    return st.kept_old;
}

u32 pc_pad_phase_early_new(void) {
    return st.early_new;
}

void pc_pad_phase_reset(void) {
    free(st.samples);
    memset(&st, 0, sizeof(st));
}
