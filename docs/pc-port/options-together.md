## Options together

`make pc-options-test` (`tools/pc/optionpairs.py`) runs the real game with the 2.0 options as a player sets them: each value alone, then a
set of rows in which any two values of two options meet at least once. The options, their values and what is greyed come from the program, so
a new option joins by itself; the test stops until `src/pc/features/options/option_checks.yaml` says what the option may change.

A player who has chosen nothing no longer has everything off (scheme 2.0, run and shoot, fast loading, save anywhere, the play timer, skip
cutscenes and mash text are on), so a row does not start from the defaults: it starts from **the off values**, the value of each option that is
1.0's behaviour. The recorder prints them from the option table (`optionpairs: off KEY VALUE`), and the settings file of a run names every
option: the row's own values, and off for all the others. The rows are `everything off`, `the defaults` (a player's, one row of several options,
judged as any such row), each value alone, and the pairs. "Without an option" always means: with that option off. The kinds:

* **draws only:** memory, clock, sound and saves are the same on every pass as without it, and the pictures are not.
* **changes time:** the same state at the marks of the routes, the waits left out.
* **changes play:** nothing on a route where it is not used, and nothing before the moment it is first used. From there on a test its entry
  names for that route judges the very row that was played: it gets the row, its settings and its recorded runs (`tests/optionpairs_rows.py`).
  An option without such a test, or two used on one route whose tests do not say they judge them together, is a failing `GAP` in each row.

A row of several options is compared with less of itself: without its drawing options (the rest has to run the same on every pass), without
those and the ones that change time (the same state at the marks), and without each option in turn, where something has to change, or the others
have switched it off. It may drop no more sound than the defaults and its own options alone. On a route where an option that changes play is
used, its test says where the game has to be, not the mark.
A value that is as the default on the test's machine is named under `same` in its entry (`button_pictures=auto`: no controller is connected).
It then has to run as the default does, pictures too, and is printed as not covered where it differs. A drawing option that shows nothing beside one
value of another option says so under `hidden` (`filter=linear` beside `upscaler=fsr1`): there the pictures have to be the same, everywhere else they may not.
Upscaler quality has to show nothing where FSR 2.3 and 3.1 draw as large with every quality (Original and 2x; `idle_quality` works it out from the sizes) and something
elsewhere: the rows of the pairs hold every quality beside 4x. Resolution beside FSR 2.3 and 3.1 has to show nothing where they draw as large as at
Original, which is 2x, their least (`idle_resolution`: 2x with every quality; 4x with Performance or Ultra performance; Display in the test's window, 3 times, with every
quality but Native), and something elsewhere (4x with Native, Quality or Balanced).
In a card run each home has a hidden screen of its own (`gpu_run.py`, `own_screen`), and only the keys and mouse moves that a route's `hands` send reach the
game. On one common screen a neighbour's window took the focus and a press was let go two passes early (a "changed" memory on `arrival`), and the
screen's pointer made the game name the mouse and the keys on the title's Options screen, or not, by chance (Upscaler quality "showed" something at
Original). A run that loses the focus between its first and last pass is a `GAP`, never a verdict on an option; the line of each route says how many events of
the screen's own mouse and keyboard were left out. `--twins N` runs the rows of `--only` N times and sorts the runs by outcome: use it before a difference
that comes and goes is blamed on an option (m7-fin20c1a).
A drawing option may say under `seen` on which routes it is in the picture, and from which moment (the sight's colour, size and opacity on `look`, from the
pass at which the hands first move the mouse): there the pictures have to be other ones than without it, and none before that moment. Under `pairs` it names
the values that stand in the rows of several options (the sight's colour: `pink`, the last of the table; its opacity: `10`; Resolution: `4x`, the largest that
Steady models and Smooth edges both work with, and `display`, which follows the window); every value still runs alone,
and the others are printed as not covered beside other options. `beside` in `pairs` names the value of another option beside which every value
stands in a row all the same (Resolution beside 60 FPS: the copies its pictures in between are drawn into grow with the factor).
An option that changes play may name under `once` another option's value beside which some fields differ on one single pass where it is not used
(`scheme=2.0` beside `skip_cutscenes=on`: OK is held for three seconds one pass later); a second pass or another field is a finding.
A message names the keys of the keyboard where it showed a button's picture (`src/pc/features/key_names.c`; the test has a keyboard and no controller, so in
every row): the place, the piece of the font page and the width of the message's own sprites are rewritten in the game's memory. Which keys are named follows
the bindings, so with scheme 2.0 a line stands elsewhere from the first message on, long before the scheme is used (found on `ruin` at cd:20+26: one byte of a
sprite's place). The recorder takes each sprite as the game wrote it (it wraps `pc_hook_key_name`, as `tests/pc_options_live.c` does: a copy at the hook's call,
compared when the message is whole), hashes the memory of every run with those four fields put back wherever a word still holds what the
names made of it, and counts the words in its end line (not judged: the count follows the number of passes). Any other field of a sprite, and what anything
else than that hook wrote, is judged as it is.
What a press file cannot say, a route's `hands` do: a key held or tapped, the left mouse button, the mouse moved, the right stick (`config/pc_options_*.hands`,
real SDL events and a virtual controller). One line there is no hand of the player: `spray SPEC,DX` calls the game's own `Stage_pickup_spray`, `DX` units
beside the player, at the top of the moment's first pass, as a fight leaves drops (the route `drops`, for Drops last longer; it draws `rand()` the same in every run).
Every run also writes the trace of its drops (`pc_game --drop-trace`, "Drops last longer"), which the test of that option reads. `turn` moves the mouse until the player faces a heading, whatever a count turns; one that does not get there is a finding.
A picture shown while Skip cutscene runs a scene fast is not counted: it is black, and how many there are depends on the real clock. The window is 960x500 and not 4:3, or Scaling would show nothing.

**What a row is held to besides its own entries (m7-pairsdist20afix1).**
- *A pair is left out only after it was tried.* Before two values go to the `never together:` lines, the program is asked about them beside what
  the two need, in a full row, and beside each usable value of every other option; the line says how many settings were tried. The program is
  asked with the size of the test's window, so `Resolution = display` answers as it does in a run (3x there). Steady models beside Original
  with Smooth edges, and beside `display`, are rows of the list; 8x beside Smooth edges stays refused (the program greys it).
- *The scale really shown.* The recorder writes a line whenever a picture comes to the window in another way than the one before: the scale it
  was shown at straight from the High resolution renderer (0: from memory), how many times larger Smooth edges had it drawn, its size, the size of
  its place in the window, and whether the frame loop called it a picture of the game. A picture of the game has to come straight from the
  renderer, and whatever comes straight from it has to be at the row's Resolution (`display`: the smallest whole scale that covers the place),
  with Smooth edges' factor. A renderer that had no room for 8x and went on at 3x keeps `8x` stored and chosen; this line is what finds it.
  The start-up text and black pictures come from memory with every renderer; a run with the renderer and no picture of the game fails.
- *FSR 1 and Filter by the place in the window.* FSR 1 draws only where a picture's place is larger than the picture in both directions; where
  it is not, Filter draws as without FSR 1. The recorder hashes the pictures of the two kinds apart, and each kind has its verdict: among the
  larger places FSR 1 has to be seen and Filter beside it not; among the others Filter has to be seen and FSR 1 not. A row with the renderer at
  4x has both kinds (the start-up text from memory, then 1280x960 into 666x500).
- *The pictures in between.* At 60 FPS the finished passes come a vertical blank earlier too, so pictures that differ from those at 30 do not
  show that one between two passes was drawn. The recorder counts them, by the presenter's own word for each picture it showed: a row with
  60 FPS has to have some on one of its routes, and a run without it none (m7-pairsjoin20afix1; planted: `--mutant halfway`).
A row with the High resolution renderer (`graphics.renderer=high`; the program of `make pc-options-test VK=1`) runs in a window on SDL's offscreen video driver,
which Vulkan shows; the recorder reads its pictures back from the presenter (`pc_video_vk_shown`), every 31st as from SDL's renderer. Such a run has to say
`pc_game: renderer=vulkan (DEVICE)` and may not fall back, and a run of any other row may not have drawn on it. A line that a renderer gave up is a finding in every row.
On a graphics card (the whole set's rows with that renderer: a `--gpu` job, `tools/pc/gpu_run.py --screen 1024x768 --window-manager -- make pc-options-test VK=1 ...`;
`docs/mjs.md`, "GPU jobs") the same rows have a real X11 window on the job's hidden screen instead, and `gpu_run.py`'s own rule judges each run as well: drawn and shown
on the card from its start to its end. The screen is asked for in SDL's 1024x768, so that full screen, stretch and Resolution = display mean there what they mean without a
display. The programs the tool starts only to ask which values are greyed (no disc, so no window and no frame) start the card too and say so; they are noted as questions, by their
whole command line, and are no runs. A `--gpu` job that starts such a row without `gpu_run.py` is refused: nothing would check where it was drawn. A row is compared
with its smaller rows inside the same job, so both sides of a comparison of pictures are drawn by the same driver.
The routes and their marks are `config/pc_options_routes.yaml`. Every press and mark is a `cd:N+K` moment ("Scripted input"), because a run
that loads faster is at another pass at the same place of the game. A mark also says what the route shows there (`"cd:11+300 area=2"`), checked in
every run, the defaults too. A route starts with the common card, or with one of its own (`card:`, made by the
game on the way from a new game): `arrival` needs a save before the story begins, or the scene Skip cutscenes is judged on (stage 03, scene 08) does not run. The
opening is START's own skip with either setting, so on every route from New Game a run with that option has to be as without it (m7-pairsjoin20afix1).
What a wait moves is left out of the comparison: everywhere (`waits:`), or at named marks of one route
(`unequal:`), a field or bytes of the player's or the game's record (`player+0xA..0xB`), each with its reason. The recorder (`tools/pc/optionpairs_observer.c`) is linked into the built
program; it hashes the memory at every top of the frame loop and reads every 31st picture back from the window. The tool holds its own list of
the 60 fields of a pass and their forms: a field missing, unknown, twice or of another form is a `GAP`, also when every run agrees on it.

`QUICK=1` runs each option alone, without the routes that go on from another route's save (named as not covered). `SAN=1` with `--runs-only` runs each row and compares it
with no other: only what the run itself shows is looked at (sanitizer lines, the end, the presses, the marks where no used option may move them), and the last line says `runs only`.

**It does not see:**

* the values inside a range (ends and default only), the values an entry's `pairs` leaves out beside other options, and three options that fail only together where no row holds all three;
* whether a picture is the right one: only that a drawing option changes some picture, somewhere on the routes or where its `seen` says, also beside the others;
* what the sight of scheme 2.0 itself leaves in memory when it looks for the place a shot would hit (`src/pc/features/aim/crosshair.c`): the sight is
  there with every colour, size and opacity and cannot be switched off beside the scheme, so no row is without it. That is the crosshair's own test (`tools/pc/crosshair_join.py`);
* at the marks of an option that changes time, the rest of the memory (it holds the clocks): compared are the story flags, the stages' piece
  states, the player's and the game's records, the list of enemies and actors (kind, life, place, step) and the state line. Of the sound only
  whether anything is heard in the second before a mark, and what was dropped;
* where the names of keys put a letter of a message, which piece of the font page it shows and how wide it is, in any row: that is the test of the names
  themselves (`tests/test_options_live.py`); a word of an old sprite that happens to hold again exactly what the names once left there;
* of an option that changes play, what its test does not look at; where a test takes the run without the option as its measure, a fault both share;
* a connected controller's buttons and left stick (`hands` move only the right one), a player's desktop (the High resolution renderer's rows draw on the
  reserved graphics card and show on a hidden screen, every other row shows through SDL's dummy driver), device sound, changing an option during play, and any place of the game no route visits.

**The rules need no program.** Every row of `option_table.c` with `.built = 1` that holds a value has an entry, and no entry is for anything else (one with
`switch` may be for a row that is not built yet). `optionpairs.py` reads this from the table's source before it links or runs anything (`--rules`: only this,
the first step of `make pc-options-test`, before the build), and the first test of
`tests/test_optionpairs.py` does the same in the merge check, in well under a second: `option_checks.yaml: no entry for KEY, whose row in option_table.c is built: add ...`.
A row it cannot read for sure (no `.built`, two, another word than `1`, `0` or `PC_OPTION_LATER`, not the ids of `option_table.h` in their order) stops it.
A built row that the program greys has its entry too, and no row of the test. In the program without the High resolution renderer (no `VK=1`) that is
the Renderer's value `high` and with it Resolution, Steady models and Smooth edges: each is printed as not covered with the program's reason. The whole
set therefore runs with `VK=1` (after `make pc-vk-sdk pc-fsr-sdk`: `VK=1` builds with FSR 2.3 and 3.1 too) in an MJS `--gpu` job: without a reserved card it is refused before the build, and a program
that cannot start the renderer, or greys it, stops the test (`--high`). Which of the two FSR versions can be used is the graphics card's own answer, so the list is made on the card too.

Tests: `tests/test_optionpairs.py` on made-up runs. The real game is not part of the merge check (its 20 minutes are for all tests together):
`make pc-options-test PLANTED=1` runs, in the real game, the wrong options of `tests/data/optionpairs_mutant.c`, which the tool has to find: among them one wrong alone, two pairs
that are right alone and wrong together, and Fix flicker writing a byte of the game's memory (`--mutant alone`, `together`, `play`, `memory`; the last on `ruin`, the
only route on which Fix flicker changes a picture: from cd:28+668 on, after GAME OVER); an entry that says the sight is seen on a route where no mouse aims; an entry that gives Mash text the test of Drops last longer on `drops`
(its drops last as ever, which the test has to say); a letter of a message one line lower with scheme 2.0 (`--mutant names`: a field the names of keys never
write), on `ruin`; and, with nothing planted,
the same rows over `look` and `ruin`, Drops last longer over `drops` and the scheme alone over `ruin`, which pass. The focus taken from a game
in the middle of a press (`focus`, on `arrival`) has to be a `GAP`; the screen's pointer moving before the Options screen opens has to change nothing (`pointer`, on `start`), and the same
motion sent as a hand's has to be found (`mouse`).
