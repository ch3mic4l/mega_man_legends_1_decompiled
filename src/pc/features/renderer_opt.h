#ifndef PC_FEATURES_RENDERER_OPT_H
#define PC_FEATURES_RENDERER_OPT_H

/* The "Renderer" option of 2.0 (docs/design-2.0/options-menu.md, the row `graphics.renderer`; docs/design-2.0/renderer-plan.md,
 * row V8): which GPU draws the game, the original software one (the default) or the Vulkan one (src/pc/gpu/gpu_select.h).
 *
 * The player chooses it in the row "Renderer"; it takes effect at the next start. The command line's choice wins for its run and is not
 * saved:
 *     --renderer original | vulkan | shadow[:N]
 * (`shadow`: gpu_select.h's developer mode, both renderers with a comparison every N-th frame, default 30; not a value of the
 * player's option).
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

/* Build capability for the startup banner. Does not probe the driver. */
int pc_renderer_vulkan_built(void);

/* Why the Vulkan renderer does not run though it was asked for, or never can in this build, as the row says it; NULL: nothing known
 * against it. It asks no driver: a player who never chose the renderer never meets one. */
const char *pc_renderer_disabled(void);

/* The renderer asked for: the command line's, else the option's stored value. */
PcRenderer pc_renderer_option(void);

/* What draws now: PC_RENDERER_VULKAN only while the Vulkan GPU runs (after a failure at start or later: PC_RENDERER_ORIGINAL). */
PcRenderer pc_renderer_active(void);

/* Takes `--renderer VALUE`, `--frame-list VALUE`, `--precise VALUE` and `--precise-trace N` out of the argument list (argv[0] stays; a bad value: one line and exit status 2). Starts nothing. */
void pc_renderer_opt_args(int *argc, char **argv);

/* With the stored options in place and before pc_option_start: starts the renderer asked for and tells the table which one runs. If Vulkan
 * cannot start, one line on stderr,
 *     pc_game: Vulkan cannot start: <why>; using the original renderer
 * and the game runs on the original renderer. `settings`: the player's settings file, NULL in a run that keeps none. A start that the settings
 * ask for is guarded: if the program crashed during the last one, this one leaves Vulkan alone (the file SETTINGS.renderer-start). */
void pc_renderer_opt_start(const char *settings);

/* Every pass of the frame loop: the end of the guard, and a renderer that failed in play. */
void pc_renderer_opt_pass(void);

/* The player chose the row's value anew: the next start may try Vulkan again. */
void pc_renderer_opt_chosen(void);

#endif /* PC_FEATURES_RENDERER_OPT_H */
