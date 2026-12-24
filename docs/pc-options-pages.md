# Options pages

Part of [pc-port.md](pc-port.md), "Option table"; a file of its own because that one is at the 512 KB limit.

The game's Options screen, on the title and in the START menu, has three more pages behind L2 and R2: Controls, Graphics and Game, one row
per option (design: `docs/design-2.0/options-menu.md`). `--no-options-pages` leaves the screen as it was in 1.0, for comparisons.

* **`options_menu.c`** is the page model: the page, the cursor, what a press does, and the list of things to draw. It knows no game memory.
  General, the game's own page, is page 0: there it only takes L2 and R2 and only draws the pages' names. The cursor also visits greyed
  rows, whose help line gives the reason. Key bindings is such a row: its page is not built, and the model has no sub-pages yet.
  The list window holds nine lines of 12 pixels. A page with more rows (Graphics has ten since `Steady models`) shows nine: the first
  row stays at the top until the cursor goes below the ninth line, then the page moves on one row with it, and back when the cursor goes
  up or wraps to the first row. A white bar two pixels wide in the window's right margin shows which part of the page is on show; a page
  that fits has none.
* **`options_screen.c`** joins it to the running game. The screen is open while text window 0 shows the text `Pad_layout_message[0]` in the
  START menu or in the title's state 6; a press counts once the window's answer command (`0x97`) waits for one. It runs in the `pads_update`
  hook, before the game samples the pad.
* **Buttons.** The game never sees L2 or R2 on this screen. On a new page it sees only Start, Triangle, L1 and R1, so leaving the screen and
  turning to another START page are the game's own doing. A button held while the page turns counts once it has been let go. The pad's
  buffer is the only game memory written, besides the sound queue (the game's cursor and change sounds, `0x81` and `0x82`).
* **Mouse.** In control scheme 2.0 the mouse button that is OK (left) presses Cross here, and the mouse is not captured: the input layer's
  owner is the menu while the screen is up (`input_screen` in `pc_main.c`). A button still held when the screen closes does nothing until it
  is pressed again. In scheme 1.0 the mouse does nothing here unless it is bound.
* **Picture.** The game's page keeps waiting underneath. Its windows are translucent, and so are ours, so on a new page the
  ordering-table walk leaves out its packets (`gpu_set_walk_filter`: the six primitives of each text window, and every 12x12 sprite); what the
  game drew behind them stays. The overlay list is made when a picture is drawn and shown with that same picture, one pass later.
  It goes to the Options window's slot of the overlay (pc-port.md, "Overlay layer"). The game has two pairs of window colours and takes this screen's by
  the end index of its window (`Moji_window_colour_by_end`), as the pages do; the first pair, the message windows', is a flat blue here.
* **Keeping the values.** When the screen closes, or the program ends on it, `on close` options come into force and the changed rows are
  written to the config file; values given with `--option` for one run are not. A developer run keeps nothing.
* **Display, Scaling and Filter** act on the window at once (`pc_video_set_fullscreen`, `pc_video_set_picture`). F11 changes the Display row
  too, but writes nothing to the config.

Tests: `tests/test_options_menu.py` (the model over the real table), `tests/test_options_screen.py` (the running game, with and without the
pages; needs the disc). Its twin test plays with random buttons from fixed seeds and never opens the screen: on every pass the game's memory and the
picture on show must be the same with the pages and with `--no-options-pages`. `MML_TWIN_PASSES=16000` makes the runs longer.

`tests/test_options_live.py` is a player at the keyboard, the mouse and a gamepad of the running program (`tests/pc_options_live.c` has the script's
words): it switches the options in these pages from the title and from START, reads the settings file, starts again, and checks that each
option acts when on and does not when off. `python tests/test_options_live.py FOLDER SCRIPT...` plays a script of your own and prints what it saw.

`tests/test_fix_flicker_screen.py` switches `Fix flicker` on this screen, once from the title and once from START in the fight with the first boss,
and plays on to the two scenes that flickered most (the door scene; after the first boss). Two runs with the same presses differ only in what the
settings file said before, so the press turns the row on in one and off in the other: on, no shape is torn from that pass on; off, the
passes `docs/design-2.0/flicker.md` names are; the game's memory is the same after every pass. It also checks that the row acts in the pass of the press
and that the choice is saved and read back; and it plays with random buttons from three fixed seeds, the row on in one run and off in the other: the
memory must be the same on every pass. `python tests/test_fix_flicker_screen.py FOLDER PASS...` prints, for a visit from START at each of these
passes, whether the replay still gets past the boss: `VISIT_AT` and `SHIFT` come from there.
