/* The option table's test program (tests/test_option_table.py): the real table, config parser and fast loading notification. Its
 * arguments are steps, run in order; each prints what it saw. Built a second time with PC_OPTION_LATER=1: every feature in the build. */
#include "user_config.h"
#include "../src/pc/features/fast_loading/fast_loading.h"

#include <stdlib.h>
#include <string.h>

int pc_user_renderer_available(const char *name) { return strcmp(name, "auto") == 0; }

static void changed(int before, int now) { printf("changed %d %d\n", before, now); }
static const char *never(int value) { (void)value; return "no such thing"; }
static const char *absent(int value) { (void)value; return "Not included in this build"; }
static const char *own_help(void) { return "as things stand"; }
static const char *no_fsr1(int value) { return value == 1 ? "Not supported by this graphics device" : NULL; }

static PcOptionId row(const char *key) {
    int id = pc_option_find(key);
    if (id < 0) {
        fprintf(stderr, "no row %s\n", key);
        exit(3);
    }
    return (PcOptionId)id;
}

static void print_texts(void) {
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        const PcOptionRow *r = pc_option_row((PcOptionId)i);

        printf("label\t%s\t%s\n", r->key, r->label);
        printf("help\t%s\t%s\n", r->key, r->help);
        if (r->needs.reason != NULL) printf("reason\t%s\t%s\n", r->key, r->needs.reason);
        for (int v = 0; r->values != NULL && v <= r->high; v++) {
            printf("value\t%s\t%s\n", r->key, r->values[v].text);
            if (r->values[v].help != NULL) printf("help\t%s\t%s\n", r->key, r->values[v].help);
            if (r->values[v].needs.reason != NULL) printf("reason\t%s\t%s\n", r->key, r->values[v].needs.reason);
        }
        if (pc_option_reason((PcOptionId)i) != NULL) printf("reason\t%s\t%s\n", r->key, pc_option_reason((PcOptionId)i));
    }
}

struct VkDev { int fail; };
static const char *answer(struct VkDev *dev, UpscaleVersion v, int inputs, char *name) {
    if (!inputs) abort();
    if (dev->fail == (int)v) return "failed";
    strcpy(name, v == UPSCALE_23 ? "2.3.7" : "3.1.8");
    return NULL;
}

int main(int argc, char **argv) {
    char text[256];

    for (int i = 1; i < argc; i++) {
        const char *step = argv[i];

        if (strcmp(step, "norenderer") == 0) {
            pc_option_set_check(PC_OPT_RENDERER, absent);
        } else if (strcmp(step, "why") == 0) { /* KEY N: why that value is greyed */
            PcOptionId id = row(argv[++i]);
            const char *reason = pc_option_value_reason(id, atoi(argv[++i]));
            puts(reason != NULL ? reason : "-");
        } else if (strcmp(step, "failed") == 0) {
            pc_option_upscaler_failed(atoi(argv[++i]));
        } else if (strcmp(step, "drawn") == 0) {
            int scale = atoi(argv[++i]);
            for (int q = 0; q < 5; q++) printf("%d%c", pc_option_drawn_scale(q, scale), q < 4 ? ' ' : '\n');
        } else if (strcmp(step, "preview") == 0 || strcmp(step, "preview60") == 0) {
            pc_option_before_device(atoi(argv[++i]));
            int renderer = atoi(argv[++i]);
            for (int v = 0; v < 4; ++v) {
                const char *why = pc_option_upscaler_preview(renderer, strcmp(step, "preview60") == 0, v);
                puts(why ? why : "-");
            }
        } else if (strcmp(step, "await") == 0) { /* KIT: a window whose device is still to be asked */
            pc_option_await_device(atoi(argv[++i]));
        } else if (strcmp(step, "awaited") == 0) {
            printf("awaited %d\n", pc_option_upscaler_awaited());
        } else if (strcmp(step, "probe") == 0) {
            struct VkDev dev = {atoi(argv[++i])};
            pc_option_probe(dev.fail == 2 ? NULL : &dev, answer);
            pc_option_output(4, 1440, 1080);
            const PcOptionValue *values = pc_option_row(PC_OPT_UPSCALER)->values;
            printf("%s / %s\n", values[2].text, values[3].text);
        } else if (strcmp(step, "list") == 0) {
            pc_option_list(stdout);
        } else if (strcmp(step, "texts") == 0) {
            print_texts();
        } else if (strcmp(step, "rows") == 0) {
            for (int r = 0; r < PC_OPT_COUNT; r++) {
                const PcOptionRow *o = pc_option_row((PcOptionId)r);
                printf("%s kind=%d fallback=%d player=%d off=%d built=%d setting=%s read=%d\n", o->key, o->kind, o->fallback, o->player, o->off, o->built,
                       o->setting != NULL ? o->setting : "-", pc_option((PcOptionId)r));
            }
        } else if (strcmp(step, "order") == 0) { /* the rows as the pages order them */
            for (int r = 0; r < PC_OPT_COUNT; r++) printf("%s\n", pc_option_row(pc_option_in_menu(r))->key);
        } else if (strcmp(step, "shown") == 0) { /* is the row on a page of the Options screen, as the pages ask */
            for (int r = 0; r < PC_OPT_COUNT; r++) printf("%s %d\n", pc_option_row((PcOptionId)r)->key, pc_option_shown((PcOptionId)r));
        } else if (strcmp(step, "start") == 0) {
            pc_option_start();
        } else if (strcmp(step, "player") == 0) {
            pc_option_player_start(1);
        } else if (strcmp(step, "close") == 0) {
            pc_option_moment(PC_OPTION_ON_CLOSE);
        } else if (strcmp(step, "fast") == 0) {
            pc_fast_loading_install();
        } else if (strcmp(step, "timing") == 0) {
            printf("fast=%d\n", pc_option(PC_OPT_FAST_LOADING));
        } else if (strcmp(step, "watch") == 0) {
            pc_option_on_change(row(argv[++i]), changed);
        } else if (strcmp(step, "check") == 0) {
            pc_option_set_check(PC_OPT_UPSCALER, no_fsr1);
        } else if (strcmp(step, "nocheck") == 0) { /* KEY: its check refuses every value */
            pc_option_set_check(row(argv[++i]), never);
        } else if (strcmp(step, "ownhelp") == 0) {
            pc_option_set_help(row(argv[++i]), own_help);
        } else if (strcmp(step, "help") == 0) {
            printf("%s\n", pc_option_help(row(argv[++i])));
        } else if (strcmp(step, "row") == 0) { /* KEY: why the whole row is greyed */
            const char *reason = pc_option_reason(row(argv[++i]));
            printf("%s\n", reason != NULL ? reason : "-");
        } else if (strcmp(step, "running") == 0) { /* KEY N */
            PcOptionId id = row(argv[++i]);
            pc_option_set_running(id, atoi(argv[++i]));
        } else if (strcmp(step, "pass") == 0) {
            int state = atoi(argv[++i]);
            pc_option_pass(state, atoi(argv[++i]));
        } else if (strcmp(step, "set") == 0) {
            if (pc_option_command(argv[++i], text, sizeof(text)) < 0) printf("error: %s\n", text);
        } else if (strcmp(step, "import") == 0) { /* the config file's values, stored as pc_main.c does at start-up */
            PcUserConfig config;
            int created;

            if (pc_user_config_load(argv[++i], &config, &created, text, sizeof(text)) != 0) {
                fprintf(stderr, "%s\n", text);
                return 2;
            }
            for (int r = 0; r < PC_OPT_COUNT; r++) {
                if (pc_option_in_config((PcOptionId)r)) pc_option_set((PcOptionId)r, config.options[r]);
            }
        } else if (strcmp(step, "force") == 0) {
            PcOptionId id = row(argv[++i]);
            printf("set=%d\n", pc_option_set(id, atoi(argv[++i])));
        } else if (strcmp(step, "get") == 0) {
            PcOptionId id = row(argv[++i]);
            const char *reason = pc_option_value_reason(id, pc_option_stored(id));
            printf("%d/%d %s\n", pc_option(id), pc_option_stored(id), reason != NULL ? reason : "-");
        } else if (strcmp(step, "load") == 0 || strcmp(step, "save") == 0) { /* load FILE; save FILE KEY=VALUE */
            const char *path = argv[++i];
            PcUserConfig config;
            int created;

            if (pc_user_config_load(path, &config, &created, text, sizeof(text)) != 0) {
                fprintf(stderr, "%s\n", text);
                return 2;
            }
            if (strcmp(step, "save") == 0) {
                int id = pc_option_command(argv[++i], text, sizeof(text));
                if (id >= 0) config.options[id] = pc_option_stored((PcOptionId)id);
                if (id < 0 || pc_user_config_save(path, &config, text, sizeof(text)) != 0) {
                    fprintf(stderr, "%s\n", text);
                    return 2;
                }
            } else {
                for (int r = 0; r < PC_OPT_COUNT; r++) printf("%s=%d\n", pc_option_row((PcOptionId)r)->key, config.options[r]);
            }
        } else {
            fprintf(stderr, "unknown step %s\n", step);
            return 3;
        }
    }
    return 0;
}
