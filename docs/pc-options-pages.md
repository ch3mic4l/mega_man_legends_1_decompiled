# Options pages

Part of [pc-port.md](pc-port/option-table.md), "Option table"; a file of its own because that one is at the 512 KB limit.

The game's Options screen, on the title and in the START menu, has three more pages behind L2 and R2: Controls, Graphics and Game, one row
per option (design: `docs/design-2.0/options-menu.md`). `--no-options-pages` leaves the screen as it was in 1.0, for comparisons.

* **`options_menu.c`** is the page model: the page, the cursor, what a press does, and the list of things to draw. It knows no game memory.
  General, the game's own page, is page 0: there it only takes L2 and R2 and only draws the pages' names. The cursor also visits greyed
  rows, whose help line gives the reason. A row or value whose feature is not in the build is greyed in a developer run only: when a player
  started the program (`pc_option_player_start`) it is left out (`pc_option_shown`), and Steady models with the renderer it needs. A page with more rows than lines (Graphics: eleven, nine lines) moves on with the cursor;
  a thin bar in the window's right margin shows which part is on show. An action row (Key bindings) may have a page of its own
  (`PcOptionsSubPage`): Cross opens it, and until it closes it has every pass and the whole picture.
* **`options_screen.c`** joins it to the running game. The screen is open while text window 0 shows the text `Pad_layout_message[0]` in the
  START menu or in the title's state 6; a press counts once the window's answer command (`0x97`) waits for one. It runs in the `pads_update`
  hook, before the game samples the pad.
* **Buttons.** The game never sees L2 or R2 on this screen. On a new page it sees only Start, Triangle, L1 and R1, so leaving the screen and
  turning to another START page are the game's own doing. A button held while the page turns counts once it has been let go. The pad's
  buffer is the only game memory written, besides the sound queue (the game's cursor and change sounds, `0x81` and `0x82`).
* **OK.** A key or controller button the player bound to OK alone is in no pad mask (`PC_INPUT_OK_BIT` is not one of the sixteen bits), so
  the screen asks for it by itself in every pass (`pc_options_screen_ok`, given `pc_input_ok_alone` by `pc_main.c`) and hands its press to
  the pages as a press of Cross: on a new page it changes the row or opens the Key bindings page, and on that page it does all that Cross
  does. Only the press counts, never the hold. The game's own page and the game never get it. A mouse button bound to OK counts the same
  way in scheme 1.0 if it is another pad button too; otherwise the mouse's mask already gives it as Cross (next point). While OK follows Cross there is no such input.
* **Mouse.** The mouse button that is OK (left) presses Cross here, and the mouse is not captured: the input layer's
  owner is the menu while the screen is up (`input_screen` in `pc_main.c`). A button still held when the screen closes does nothing until it
  is pressed again.
* **Picture.** The game's page keeps waiting underneath. On a new page the
  ordering-table walk leaves out its packets (`gpu_set_walk_filter`: the six primitives of each text window, and every 12x12 sprite); what the
  game drew behind them stays. The overlay list is made when a picture is drawn and shown with that same picture, one pass later.
  It goes to the Options window's slot of the overlay (pc-port/video.md, "Overlay layer"). The game has two pairs of window colours and takes this screen's by
  the end index of its window (`Moji_window_colour_by_end`), as the pages do; the first pair, the message windows', is a flat blue here.
  Options subtracts white before the normal half blend, so the robots behind the text disappear. General does this at delivery of
  the subtractive quad, restoring its command immediately afterwards. The other pages and the extra strip for long key names use
  a private copy of the window colours. Both keep the original tint and frame. Other message windows use the original pair.
* **Keeping the values.** When the screen closes, or the program ends on it, `on close` options come into force and the changed rows are
  written to the config file; values given with `--option` for one run are not. A developer run keeps nothing.
  A file that cannot be written at that moment (a full disk, a folder that takes no file) loses nothing: the save says that it failed
  (`save_options` in `pc_main.c`, one line on stderr each time), the rows stay changed (`keep_changes`), and they are handed over again,
  with what was changed since, at the next close of the screen and when the program ends (`pc_options_screen_end`, the program's `atexit`).
  Only a file that still cannot be written when the program ends keeps the old values; the options stay in force for the run meanwhile.
* **Display, Scaling and Filter** act on the window at once (`pc_video_set_fullscreen`, `pc_video_set_picture`). F11 changes the Display row
  too, but writes nothing to the config.

Tests: `tests/test_options_menu.py` (the model over the real table), `tests/test_options_screen.py` (the running game, with and without the
pages; needs the disc). Its twin test plays with random buttons from fixed seeds and never opens the screen: on every pass the game's memory and the
picture on show must be the same with the pages and with `--no-options-pages`. `MML_TWIN_PASSES=16000` makes the runs longer.
Its tests of a settings file that cannot be written shut the file's folder (mode 0555), open it at the line of stderr that names a
refused save, and read from the probe's `kept` lines what the file held in the pass of each close of the screen; the repair taken out
again in a copy of `options_screen.c` (`FAULTS`) must fail each of them. `tests/test_bindings_page.py` does the same for a key.
One of them changes the row in the START menu of a played game. Their twin test (eight fixed seeds of random presses on the Game page,
once with the folder shut and once with it open) asks for the same screens and memory in both runs and, at the end, the file the open
run wrote; what is expected comes from the open run's file after each close and at its end alone. A row changed back to what the file
holds needs no save: nothing is refused for it, and the file stays (`test_a_row_changed_back_after_a_failed_save_has_nothing_left_to_save`).
The memory is compared on every pass, not only at the end: with `OPTIONS_TRACE=FILE` the probe (`tests/pc_options_screen.c`, which wraps the
frame hook too) writes one row at the top of each pass, whatever the screen shows: a sum of the whole arena and the scratchpad, a sum of the
same memory just after each run of the `pads_update` handlers of the pass before (the screen closes and saves in one of them), their count,
and sums of `Game_work` and of the player's work. `same_on_every_pass` takes the rows of the refused run and of the open one: a trace that is
missing, cut, of another length than the run's `--frames`, or with a pass lost or twice is refused, and the first pass that differs is named
with its sums. The sequence tests of a refused save and the START menu's use it too. Its control is `OPTIONS_POKE=KIND:PASS`: `held` changes
a byte of the game's memory for one whole pass and puts it back, so the end of the run shows nothing
(`test_a_difference_in_one_pass_that_is_put_back_is_found_and_its_pass_named`, `test_a_close_whose_pass_left_no_sum_after_the_handlers_is_refused`,
`test_the_twins_are_red_by_the_comparison_pass_by_pass_and_green_without_it`,
`test_a_trace_that_is_missing_cut_short_or_of_another_length_is_refused`).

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
A run with no word of the option in its settings file starts with it on (a player's default since m7-padcross20a). The last tests play the running jump
in Cardon Forest from Continue at the support car (the release check's card `support-card`), as a player starts the program: with no settings file no
pass is torn; with `graphics.fix_flicker=off` saved the jump's passes are, the line is still in the file, and the game's memory is the same on every pass.

## Key bindings

The page of the row `Key bindings` on Controls (`bindings_page.c`, over the model `bindings.c`; design: `docs/design-2.0/options-menu.md`,
"The bindings sub-page"). Cross on the row opens it, on the title and in the START menu; Triangle or `Back` closes it, and the cursor is on
the row again.

* **What it shows.** The three windows of the other pages, at the same places. The heading window is the table's head: the cursor's row of the rows
  (`3/17`; nothing on the ninth line), then `Keyboard`, `Mouse`, `Controller`. The list window has eight lines of rows, which scroll with the cursor, and a ninth line that
  never scrolls: `Reset all` and `Back`. The cursor stands left of a cell. The label column is as wide as the longest label or the widest count of the head (`11/17`).
  A cell that is not its default is yellow; OK while it follows Cross is shaded; no input is `-`.
* **Names.** Every name is shown whole; none is cut in the middle (`columns()` and `fitted()` in `bindings_page.c`). A key and a mouse
  input have three names, the same wherever the game names them (`pc_bind_names`, `input/bind.h`: this page, the Skip prompt, the text
  boxes and START): the whole one (`Left Shift`, `Left click`, `Enter` for the Return key, `Wheel down`), the brief one for a narrow place
  (`L Shift`, `L-click`, `KP Enter`, `Whl down`) and the tight one for the narrowest strip of a text line (`LShft`, `LMB`, `Whl dn`: the 46
  pixels there have no room for `down` beside another letter). A brief name is a legend a player finds on a key, never a name with its
  end left out: four of them begin their key's name (`Ins`, `Del`, `Caps`, `App`), as the keys have them. Every tight name fits the 46 pixels
  (`Keypad 00` is `K00` there; `KP 00` took 48). A controller's button has the one name of the option `Button pictures`.
  The one rule for the page's 308 names (243 keys, 34 mouse inputs, 28 controller buttons, and 3 keys the page refuses):
  1. A column is as wide as its head and as the widest name of its cells, of all rows, in sight or not, with the cursor's place left
     of it and 2 pixels right of it. The last head, `Controller`, ends at the list's right end and may begin left of its column where
     `Mouse` leaves it room, so that column need not be as wide as the word.
  2. The columns are measured by the brief names. Where there is room, a column at a time from the left gets the whole names, if all
     of that column's fit; the room then left is the mouse's.
  3. A cell with two names that have no room side by side (`Enter,` over `KP Enter`, the default of Start) shows them one under the
     other, and its row is two lines high; fewer rows are then in sight, the cursor's always. With the cursor on `Reset all` or `Back` the
     list never ends higher than its last row (the last rows fill its lines).
  4. If the columns need more than the list has even by the brief names, the letters of the names that are too wide are made
     smaller, by one measure for all columns, the largest that fits and never under 8 of the 12 pixels of a line (two thirds).
  5. Only a name that is too wide even so (none of the 308 is, with any sixteen of them on the page) loses its end, and then it ends
     in `..`.
  With the cursor on a cell that does not show its whole names at the line's size (brief names, smaller letters, an end left out),
  the help window has them whole.
* **Controller column.** The names are those of the layout the button pictures have now (`pc_glyph_pad_layout`, `glyph_input.c`): the value
  of `Button pictures`, and for `Auto` the type of the connected controller. The four shapes are the game's own pictures
  (`pc_glyph_original`), also while the font page shows a key or a letter in their place.
* **Help window** (two lines). On a cell: what Cross, Square and Select do, then `Default:` and the cell's default. The two face buttons
  are the game's own shapes, as in the Controller column (a key's small picture from the font page is too dark to read on this window): the words of the design's line
  (`Cross: change   Square: clear   Select: reset`) do not fit one line of this window. After a refusal: the model's message, until the
  cursor moves. While it waits: `Let go of everything.`, then `Press the new key.` (mouse button, controller button) and `Esc: cancel` with the
  seconds left. The two questions, `Swap the two?` and `Reset all?`, have `Yes` and `No` with the cursor on `No`: Left and Right move it,
  and so do Up and Down (a player may clear Left and Right on this page; Up and Down keep a key or mouse button, as Cross does:
  `must_stay` in `bindings.c`). Cross answers, Triangle says no.
* **Buttons.** While the page is up the game sees no button at all (`pc_options_menu_sub` in `options_screen.c`). A button held when
  the page opens or closes counts for nobody until it has been let go: the Cross that opened it starts no change, and the Triangle that
  closed it does not close the Options screen. While a press is waited for the input layer's capture has every input (`bind.h`), Escape
  included, so the page itself does nothing then. Where this page says Cross, an input bound to OK alone does the same ("OK" above): it
  starts a change, answers a question, chooses `Reset all` and `Back`. One that was just bound to OK, and is still held, does nothing until
  it has been let go and pressed again: the input layer leaves out what is held since a binding changed (`pc_bind_let_go`), a repeating
  key too.
* **No way to lock oneself out.** The model refuses a change that leaves Cross, Triangle, Up, Down, Start or R2 without a key or mouse button of
  its own (`must_stay` in `bindings.c`; a controller does not count, it can be unplugged). Start is among them since this page: the title
  picture and the START menu, where the page is, open by Start alone. A settings file that says otherwise gets the default key back.
  The one-edit comparison with 2.0's model (`tests/test_pc_bindings.py`, `compare`) names both as differences it allows: an edit 2.0 allowed
  and this model refuses with Start's sentence, and a settings file 2.0 read with Start empty (the two tables differ before the edit, so
  that case is counted and not compared). The same two hold for R2, each under its own name and for its own cause (`repaired`), and one
  more: another row takes R2's last key while R2 has the right click with L2, which 2.0 refused as `Used by R2` and this model refuses as
  `R2 must keep`; and an R2 whose only input of its own is one mouse button asks for the right click while L2 has it by default: 2.0
  swapped the two buttons, this model would give R2 its half of L2's right click, which is not R2's own, and refuses with `R2 must keep`
  (give R2 a key first). Before any allowed difference it reads every refused edit of either model by itself, the
  ones that are not compared too: the whole table as it was, and a sentence that this edit and this table call for (`called_for`: the row
  a sentence names must be the one that would lose its last input, by the edited cell, the input put there and what the row has besides).
  What the tables call an input is read from the tables of allowed edits; an input no such table shows is a fault, not a pass.
* **The way back to Reset all.** R2 is among the buttons that stay since m7-bindpage20afix3: alone it turns the Options screen to
  Controls, where the row Key bindings is, and the General page is the game's own, so no other kept button could turn a page. The
  right click R2 has together with L2 under control scheme 2.0 is not its own input: it presses both, and both together turn no page
  (`options_menu.c`, `pc_options_menu_pass`). L2 is free to clear. Every step from a new run to Reset all answered Yes and back into
  the game is then taken by a button that keeps a key or a mouse button of its own, in both control schemes:

  | Step | Buttons that take it | Kept by |
  |---|---|---|
  | title picture to the title's menu | Start | `must_stay` |
  | title's menu to Options (or New Game, Continue) | Up or Down, then Cross or OK (New Game: Start too) | `must_stay` (Up, Down, Cross) |
  | new game to play: its first scene and prompt | Cross, Start | `must_stay` |
  | play to the START menu, and back | Start | `must_stay` |
  | START menu to Options | Up or Down, then Cross | `must_stay` |
  | Options, General to Controls | R2 alone (L2 alone, three times) | `must_stay` (R2); L2: nothing, not needed |
  | to the row Key bindings | Up or Down | `must_stay` |
  | the page opened | Cross or OK | `must_stay` (Cross) |
  | to Reset all, and chosen | Up or Down, Cross or OK | `must_stay` |
  | the question to Yes, answered | Up, Down, Left or Right; Cross or OK | `must_stay` (Up, Down, Cross) |
  | the page left | Triangle, or Back with Cross or OK | `must_stay` |
  | Options left | Triangle (Start, L1 or R1 as well) | `must_stay` (Triangle, Start) |

  `tests/test_bindings_page.py` walks this table (`Player.way_in`, `way_out`, `back_to_reset_all`): after every set of edits the page
  allows, a new run with the settings file those edits left is played by a player who has that file's inputs and no others.
* **Saving.** After each change, each answered question and on leaving, `pc_bindings_save` writes the settings file (only when something
  changed). The screen closing under the page, or the program ending on it, closes the page first (`pc_options_menu_open`).
  A save that failed (one line on stderr) leaves the change in force and unsaved; it is made again at the next change, when the page is
  left, when the Options screen closes and when the program ends (`pc_bindings_page_keep`, called by `options_screen.c`).

Tests: `tests/test_bindings_page.py` plays it with `tests/pc_options_live.c`, the player at the keyboard, the mouse and a gamepad (SDL events
through the program's own event loop), on both menus: OK with a key and with a controller button of its own among the cases, a new input
held from its binding until the game plays again (a repeating key, a controller button), and after random presses a second run that leaves
the page and the screen with the inputs the settings file then has; and for every set of cells the page lets a player clear (alone,
together, after random clears and swaps), a player who presses only inputs that are still bound answers Yes to a swap and to Reset all
and leaves (keyboard, controller, mouse, the controller unplugged in the question; on the title, and once in the START menu of a played
game; in control scheme 2.0 too, with that scheme's own keys: W and S answer there, the mouse's own buttons of 2.0 are left alone). Each question is answered by Up and by Down by turns; `BINDPAGE_FIRST=Down` starts the other way, and `BINDPAGE_SEEDS` (`S` a
keyboard run, `Sp` one with a controller) and `BINDPAGE_EDITS` give the random test other seeds and lengths for a probe.
`tests/test_options_menu.py` has the row without its page.
