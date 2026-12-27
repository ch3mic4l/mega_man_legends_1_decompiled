/* Linked into the real game by tools/pc/frame_rate_options.py: sets rows of the Options pages while the game runs. OPTIONS is the plan, `PASS WORD`
 * pairs with blanks between them, passes not falling:
 *     KEY=VALUE        at the top of the pass, before anything of 60 FPS looks at the rows
 *     late:KEY=VALUE   after the top, before the pass is walked: where the game's own pages, which are part of the pass, set them
 *                      (one of these holds up the words of the same pass that come after it)
 *     report           the counts of the pictures in between and their moved corners up to here (pc_between_report)
 * pc_option_set is what the pages call (src/pc/features/options/options_menu.c). A word nobody knows ends the program. */
#include "../features/interp/between.h"
#include "../features/interp/frame_rate.h"
#include "../features/options/option_table.h"
#include "../features/steady_models.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PLAN = 256 };
static struct {
    unsigned pass;
    char word[64];
} plan[PLAN];
static unsigned planned, done;

static void stop(const char *why, const char *what) {
    fprintf(stderr, "option: %s %s\n", why, what);
    exit(9);
}

static void load_plan(void) {
    const char *text = getenv("OPTIONS");
    int used;

    if (text == NULL) stop("no plan:", "OPTIONS");
    while (planned < PLAN && sscanf(text, " %u %63s%n", &plan[planned].pass, plan[planned].word, &used) == 2) {
        if (planned != 0 && plan[planned].pass < plan[planned - 1].pass) stop("passes out of order at", text);
        planned++;
        text += used;
    }
    if (planned == 0 || strspn(text, " \n") != strlen(text)) stop("cannot read the plan at", text);
}

static void set(unsigned pass, const char *word) {
    char err[200];

    if (pc_option_command(word, err, sizeof(err)) < 0) stop(err, word);
    fprintf(stderr, "option: pass=%u %s\n", pass, word);
}

/* The words of this pass up to the first that is for later in it. */
static void words(unsigned pass, int late) {
    while (done < planned && plan[done].pass <= pass) {
        const char *word = plan[done].word;
        const int waits = strncmp(word, "late:", 5) == 0;

        if (waits && !late) return;
        if (strcmp(word, "report") == 0) {
            fprintf(stderr, "option: pass=%u report\n", pass);
            pc_between_report();
        } else {
            set(pass, waits ? word + 5 : word);
        }
        done++;
    }
}

void __real_pc_frame_rate_pass(unsigned pass, unsigned vblanks);
void __wrap_pc_frame_rate_pass(unsigned pass, unsigned vblanks) {
    if (planned == 0) load_plan();
    words(pass, 0);
    __real_pc_frame_rate_pass(pass, vblanks);
}

void __real_pc_steady_models_pass(u32 pass, int stage);
void __wrap_pc_steady_models_pass(u32 pass, int stage) {
    __real_pc_steady_models_pass(pass, stage);
    words(pass, 1);
}
