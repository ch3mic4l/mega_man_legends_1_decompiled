#ifndef PC_FEATURES_RENDERER_OPT_H
#define PC_FEATURES_RENDERER_OPT_H

/* The "Renderer" option of 2.0 (docs/design-2.0/options-menu.md, the row `graphics.renderer`; docs/design-2.0/renderer-plan.md,
 * row V8): which GPU draws the game, the original software one (the default) or the Vulkan one (src/pc/gpu/gpu_select.h).
 *
 * Until the option table is on this branch the choice comes from a developer command-line switch,
 *     --renderer original | vulkan | shadow[:N]
 * (`shadow`: gpu_select.h's developer mode, both renderers with a comparison every N-th frame, default 30; not a value of the
 * player's option). Everything else reads the choice through pc_renderer_option(), the one function to change then.
 *
 * A second developer switch, for the kept frame lists (src/pc/gpu/vk/framelist.h; renderer-plan.md, row V10):
 *     --frame-list off | on | check[:N]
 * `on`: the two frame lists are kept while the Vulkan renderer or shadow mode runs (with the original renderer nothing is kept);
 * `check`: also, every N-th list (default every one) is drawn again at its flip and compared with the direct run
 * (gpu_select_framelist). Off by default; no player option: the features that need the lists (60 FPS, the flicker fix) will turn
 * them on.
 *
 * Two more, for the lookup of the exact corners (src/pc/features/precise/lookup.h; renderer-plan.md, row P2); no player option, no
 * menu row: the drawing task (P3) will turn the lookup on with its own option:
 *     --precise off | on | count
 * `on`: the GTE record is kept and every polygon's corners are looked up on their way to the renderer, whichever renderer draws
 * (nothing is drawn differently); `count`: also, at exit, the counts per stage, GP0 code and class on stderr (lines `precise: ...`).
 *     --precise-trace N
 * one line per pass on stderr with a running hash of every word that reached the GPU's ports, every N-th with a hash of the game's
 * RAM (0: off); works with the lookup on or off, which is its use: the two runs must print the same lines. */

#include "render_scale.h"       /* the Vulkan renderer's scale: its switches are read with this one's */

typedef enum {
    PC_RENDERER_ORIGINAL = 0,
    PC_RENDERER_VULKAN = 1
} PcRenderer;

/* The option-table row, as options-menu.md lists it. */
typedef struct {
    const char *key;                /* "graphics.renderer" */
    const char *label;              /* as shown */
    const char *const *values;      /* as shown, indexed by PcRenderer */
    int count;
    int def;                        /* PC_RENDERER_ORIGINAL */
    const char *applies;            /* "restart" */
    const char *(*disabled)(void);  /* NULL when the entry can be changed, else the reason shown on the help line */
} PcRendererRow;

const PcRendererRow *pc_renderer_row(void);

/* NULL when the Vulkan renderer can start on this system; else why not, as the row shows it greyed: "Not included in this build",
 * or "This system has no supported graphics device". Asked once: it starts and stops the renderer when it does not run already. */
const char *pc_renderer_disabled(void);

/* The option's stored value: the one place the option state is read. */
PcRenderer pc_renderer_option(void);

/* What draws now: PC_RENDERER_VULKAN only while the Vulkan GPU runs (after a failure at start or later: PC_RENDERER_ORIGINAL). */
PcRenderer pc_renderer_active(void);

/* Takes `--renderer VALUE`, `--frame-list VALUE`, `--precise VALUE` and `--precise-trace N` out of the argument list (argv[0] stays; a bad value: one line and exit status 2) and applies the
 * choice: the Vulkan GPU is started when it was chosen. If it cannot start, one line on stderr,
 *     pc_game: Vulkan cannot start: <why>; using the original renderer
 * and the game runs on the original renderer. Without the switch nothing is started and nothing is printed. */
void pc_renderer_opt_args(int *argc, char **argv);

#endif /* PC_FEATURES_RENDERER_OPT_H */
