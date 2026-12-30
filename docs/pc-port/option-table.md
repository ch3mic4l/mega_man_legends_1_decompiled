## Option table

Every setting of a 2.0 feature is one row of `src/pc/features/options/option_table.c`, in the order the options page will show them
(design: `docs/design-2.0/options-menu.md`). `[options]` in the config file, `--option KEY=VALUE`, `--list-options` and the options
pages all read that table; a feature asks `pc_option(PC_OPT_...)` and keeps no setting of its own.

* **Default and off.** `fallback` is the row's default and `off` gives the 1.0 behaviour. For rows with
  `PC_OPTION_FOLLOWS`, `pc_option_default` resolves the value until the player chooses. The row's `player` field
  selects control scheme 2.0, enables all Game toggles including `game.pause_background` and sets `controls.button_pictures`
  to Auto for players. Developer runs use original controls, disable those toggles and show the shapes.
  `pc_main.c` says which it is, once (`pc_option_player_start`): `--play`, the launcher or no arguments is a player.
  `--list-options` prints the player's. A tool with `--play` that replays or compares names 1.0's values itself (`tools/pc/original.py`).
  `graphics.fix_flicker` defaults to On for players with either renderer (FLICKER-Q1). Developer runs keep Off
  with Original and On with High resolution. A saved choice always takes precedence.
  (The user, 2026-12-25; m7-padcross20a; GPU-Q3 for the developer run; decided in `pc_option_default` alone.) `original.options(renderer="original"|"vulkan")` names the developer run's for a tool with `--play`, together with `--renderer` itself (the caller cannot name one and forget the other; a required keyword), and `original.checked(command)` refuses a command that lacks either or pairs them otherwise; `tests/test_original_callers.py` reads every caller's real command and counts the callers by search (m7-padcross20afix1: the Vulkan replay of `backdrop_play.py` had lost Fix flicker, and `win/vk_run.py`, whose two runs both draw with the original renderer, had gained it). The config file gets a key only when the value is changed, to 1.0's way too.
* **A row of no page.** `unlisted` (today `game.play_timer`, which shows the real play time on the ending's clear-time screen) keeps a key valid in
  `[options]` and with `--option` while no page shows it (`pc_option_shown` is 0 for it in every run); `--list-options` gives `not on screen` as its page.
* **Menu order.** The ids are in the pages' order but for the newest, `PC_OPT_CROSSHAIR`, which is the last id (the others keep their numbers) and
  stands directly above Crosshair color: the pages take their rows from `pc_option_in_menu(index)`.
* **Greyed rows.** A row whose feature is not built (`built` 0), whose `needs` row is off, or whose `pc_option_set_check` refuses the value
  has a reason (`pc_option_reason`, `pc_option_value_reason`) and reads as `off`; the stored value is kept.
* **When a change applies.** `now`, when the options page closes, at the next area load, or at a restart. `pc_option_set` stores;
  `pc_option_moment` puts waiting values into force. `pc_option_pass`, called at every top of the frame loop through
  `pc_hooks_set_features_pass`, finds the area load in the game's state and step bytes: states 0 to 2, and steps 3 to 6 of play (3).
  `pc_option_on_change` tells a feature when what `pc_option()` reads changes, start-up included: nothing is told before `pc_option_start`,
  which makes one call for each row that does not read as `off`, whether its value was stored before or after the handler was installed.
* **Values kept elsewhere.** `setting` names an existing config key (Display, Scaling, Filter); `game_byte` is room for the game's own saved
  settings in `Game_work`, which the same page will show. No row uses `game_byte` yet.
* **Command line.** An unknown key or value is a usage error (exit 2); a greyed one is accepted with one warning line. Developer runs do not
  read the config file and start with every feature off, also those that are on for a player.

`graphics.fix_flicker` (`src/pc/features/fix_flicker/`) takes the 11-bit wrap (R14) out of the software renderer
(`gpu_soft_set_offset_wrap`, `docs/design-2.0/flicker.md`, F4). `tools/pc/wrap_compare.py` compares the two drawings over the replays.

`game.fast_loading` during stage or area entry sets what `--cd-timing off` sets ("The default since 2026-11-11"). `--cd-timing`
fixes the timing of its run: the config file's `game.fast_loading` is then ignored, and giving both on the command line is a usage error.
Tests: `tests/test_option_table.py`.

### Options pages

The pages Controls, Graphics and Game in the game's Options screen: [pc-options-pages.md](../pc-options-pages.md).
