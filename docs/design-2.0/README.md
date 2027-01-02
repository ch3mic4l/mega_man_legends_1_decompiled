# Release 2.0: feature list and decisions

User decisions, 2026-12-01. Release 1.0 remains the pure game and always exists;
Release 2.0 is 1.0 plus optional features. This page records the consolidated
"The plan as it stands" of 2026-12-01, which takes precedence over the earlier
planning history. Implementation starts after the 1.0 tag.

These notes live on `mml1-2.0`, the one 2.0 branch for Linux and Windows; OS
differences are build switches. It is the integration branch since 1.0.1
(2026-12-21), and byte-neutral work lands on it too. `mml1-1.0` is frozen: only
outside pull requests go in, and they are then merged into `mml1-2.0` on demand.
Merges go 1.0 -> 2.0 only. Never name
anything new `mml2` (it reads as the sequel, Mega Man Legends 2). New names use `mml1-2.0`.

## Rules for 2.0

- Every 2.0 feature is an option, unless the user says otherwise.
- **Dropped (user 2026-12-20, FOUND-Q4: "lets drop 1.0 mode then"):** the rule that with every option off `mml1-2.0` replays the 1.0
  release chain (373 milestones) with the same state on every merge, and a "Set everything to 1.0" entry. There is no 1.0 mode. Where a
  study says "1.0 mode", read "with that option off"; a check it asks for on every merge (`save-timer.md`, "All off") is dropped with it.
- A task that finishes a feature adds its line to `config/pc_version.yaml`, the one list of what the build holds: the packaged readme shows it,
  and `tests/test_version20.py` fails while a built option has no line. The file also holds the version that a new test archive raises.
- The PS1 build's bytes never change on any branch (`make check`). 2.0 code lives in `src/pc/` and at `PC_HOOK()` sites.
- The options live inside the game's own Options screen (user, 2026-12-21; `Display`, `Scaling` and `Filter` in both Options and the launcher). The launcher keeps only what must be set before the game starts.
- Vendor kits (AMD's) stay out of the repository; their licences are checked against `docs/legal.md`.
- 1.0 and 1.0.1 are tagged; 2.0 implementation is underway on `mml1-2.0` (`config/pc_version.yaml`).

Record types per object kind are source work with no player-visible switch.
They belong to the 2.0 plan, change no PS1 bytes and land on `mml1-2.0`
(FOUND-Q7 below).

## Answers to the foundation questions (user, 2026-12-20)

| Question | Answer |
|---|---|
| FOUND-Q1: when 1.0 is merged into 2.0 | One merge, after the 1.0.1 release ("just do the 1 merge after the 1.0.1 release"); done 2026-12-21, `9997f8d6fb` |
| FOUND-Q2: pushing `mml1-2.0` | Yes: pushed after each green gate, never forced |
| FOUND-Q3: how often 1.0 is merged up | No schedule. 1.0 is done after the naming pass and 1.0.1; only outside pull requests (such as the Mac one) go in, then merged into 2.0 on demand |
| FOUND-Q4: the 1.0 mode check (F02) | Dropped: "lets drop 1.0 mode then. I don't think that makes sense to me anymore". Features stay options |
| FOUND-Q5, FOUND-Q6 (both on F02) | Moot with FOUND-Q4 |
| FOUND-Q7: record types per object kind (F04) | "go with your recommendation": a census, then a record is typed only where a 2.0 feature needs it or a deferred item is written down, each batch on the user's go; lands on `mml1-2.0` |

## Features and decisions

| Feature | Decided |
|---|---|
| Options menu | inside the game's own Options screen on the title and START menus, using the game's font and window style (user, 2026-12-21; [options-menu.md](options-menu.md)) |
| Keyboard and mouse: aim the buster and look with the mouse, map buttons to the mouse | built (`src/pc/features/input/`, `src/pc/features/aim/`, Key bindings page) |
| Right thumb stick in the mouse's place; invert option; mouse sensitivity option | built |
| Switch between the 1.0 and 2.0 control schemes | built; **control scheme 2.0 is on by default for players** (developer runs keep 1.0; user, 2026-12-24) |
| Controller scheme changes the buttons shown in text boxes; keyboard shows the bound key | built (`src/pc/features/glyphs.c`, `key_names.c`); no brand names shown (`△○×□`, `YBAX`, `XABY`, `Auto`; `Auto` default for players, written key names adopted 2026-12-24; [glyphs.md](glyphs.md)) |
| Full screen or windowed; game resolution | built (`src/pc/gpu/vk/`, `src/pc/features/render_scale.c`); Vulkan renderer at display resolution (`Display`, `Scaling`, `Filter` in both Options and the launcher) |
| Upscalers | one option listing every version the game carries; a version the player's system cannot run is greyed out with the reason (unbuilt rows hidden for players, `option_table.c:190`); quality level is a second setting |
| FSR | FSR 1 built; FSR 2.3 and FSR 3.1 built from AMD's source for Linux and MinGW and proven on lavapipe and the RTX 5080 ([upscalers-plan.md](upscalers-plan.md)). FSR 4 is out (Radeon only) |
| DLSS | dropped by the user on 2026-12-06: it needs NVIDIA's written approval ([renderer.md](renderer.md), U3). Frame generation, ray reconstruction and Neural Rendering are out too |
| Run and shoot | built (`src/pc/features/run_shoot.c`); buster only, works in both schemes; **on by default for players** (user, 2026-12-24) |
| Fast loading | Shortens memory card waits and stage loads. Keeps slot choices, write warnings and results visible (`src/pc/features/fast_loading.c`); **on by default for players** (user, 2026-12-24) |
| Save anywhere | built (`src/pc/features/start_menu_save.c`); **on by default for players** (user, 2026-12-24); ordinary `Save` entry in the START menu (user, 2026-12-21); loads at the area entrance; disabled in boss fights and cutscenes; 2.0 keeps its own save files and can import a 1.0 save without altering it |
| Play timer | built (`src/pc/features/play_timer.c`, `timer_display.c`); **on by default for players**; kept in the 2.0 save; shown **on the ending's clear-time screen only**, in no menu and never during play (user, 2026-12-29: the game's menus show its own time); no row of the Options screen, the key `game.play_timer` hides the ending's line |
| Skip cutscene | built (`src/pc/features/skip/`); **on by default for players** (user, 2026-12-24); Start shows "Skip Cutscene" and OK, hold 3 seconds with a circular bar; keeps all story effects |
| Button-mash through text boxes | built (`src/pc/features/mash_text.c`); **on by default for players** (user, 2026-12-24) |
| Escape and Quit game | Escape never closes the game; `Quit game` is an entry in the START menu (user, 2026-12-24; `src/pc/features/start_menu_save.c:254`) |
| Drops last longer | built (`src/pc/features/long_drops.c`); dropped items lie twice as long; **on by default for players** (`game.long_drops`; user, 2026-12-24) |
| Flicker in cutscenes, and when the camera moves into certain places | 2.0 work (original behaviour); F4 built (`src/pc/features/fix_flicker/`, on by default with either renderer; [flicker.md](flicker.md)) |
| Record types per object kind | part of the 2.0 plan; it changes no bytes and lands on `mml1-2.0`; census done ([record-census.md](record-census.md)), then on demand (FOUND-Q7) |

## Feature definitions in the user's words (2026-12-01)

> - An options menu with the following options:
>   - Keybindings
>     - Keyboard and Mouse support. In which I mean the player can use the mouse to aim mega man's blaster and look around,
>       and be able to map buttons to the mouse.
>     - Controller right thumb stick support. Use the right thumb stick in place of the mouse.
>     - An option for the player to switch between 1.0 and 2.0 control schemes
>     - An option for the player to change mouse sensitivity
>     - An option for the player to invert the right thumb stick
>     - An option for the player to change the controller scheme from playstation or Xbox or Switch controller and it updates
>       the keys shown in the text boxes.
>     - If the player is using a keyboard then the key the button is bound to should show in place of the controller button
>       in the text box
>   - Graphics settings
>     - Set full screen or windowed
>     - Set the game resolution
>     - Options for DLSS and AMD FSR support to upscale graphics to higher resolutions
>   - Game Options
>     - Enable run and shoot, right now Mega Man stops when he is shooting
>     - Fast loading so the game loads new levels as fast as possible
>     - Option to save anywhere, if this is enabled then there should be a save option that shows in the main menu
> - Add an in-game timer for how long the game has been running in the bottom right corner as HH:MM:SS
> - Player should be able to skip cut scenes. If the player presses the start button in the bottom right the screen it should
>   say "Skip Cutscene" and show the key mapped to the "OK" button and player should be able to hold the "OK" button and show
>   a circular loading bar around the button that if the player holds the button down for 3 seconds it can skip the cutscene
> - The player should be able to button mash through all the text boxes and it advances the text boxes and dialogue to the
>   next text box and next dialogue
> - Once the game is beaten and after the last cutscene plays there should be a screen that shows the in game timer
> - Fix the flickering in cutscenes
> - Fix the flickering caused by moving the camera into certain places

The later record-type decision was: "You can add the record type per object kind to the 2.0 plan."
The decisions in the table above refine these feature definitions.

## Design studies

Each study's approved note lives beside this README on `mml1-2.0`, updated as
decisions and implementation land.

- **controls** (`controls.md`): keyboard and mouse aiming, right stick, bindings, sensitivity, inversion, scheme switching, button glyphs and run-and-shoot.
- **skip** (`cutscene-skip.md`): cutscene skipping and text mashing, including every state effect of a skipped scene.
- **renderer** (`renderer.md`): native-resolution GPU rendering, fullscreen/windowed modes, upscalers and the cause of flicker; confirm the API and Linux FSR 3.1 feasibility.
- **renderer plan** (`renderer-plan.md`): after the study's approval: the Vulkan build ground, what the first stage draws, the comparison harness and its tolerance, and the rest of R1 and R2 in tasks of at most a day.
- **precise lookup** (`precise-lookup.md`): plan row P2 as built: how each polygon corner's exact place reaches the renderer, the side table, the counts per stage beside P1's (`gte-record.md`) and the share P5 should reach.
- **steady models** (`steady-models.md`): plan row P3 as built: the option "Steady models", a corner's exact place (the ideal division, its fallbacks, the half pixel), what stays whole-pixel, the shared edges measured and what is left, what perspective-correct texturing would take.
- **save** (`save-timer.md`): save anywhere, area-entrance loads, restrictions, separate 2.0 saves, 1.0 import and the persisted play timer.
- **glyphs** (`glyphs.md`): button pictures in text boxes: the glyph census, the cell-swap and wide-picture options, key caps and the art set.
- **flicker** (`flicker.md`): the proven cause of the flicker at each known spot, by capture, and the fix for each (F4 is new and comes first; built as the option "Fix flicker", which a player has on with either renderer until they choose: the user, 2026-12-25).
- **foundation** (`foundation.md`): bringing `mml1-2.0` up to date with 1.0 and the standing merge rule, the 1.0 mode check (dropped, FOUND-Q4), and record types per object kind as a retype project that needs the user's go.
- **menu** (`options-menu.md`): the options menu inside the game (the game's own Options screen on the title and START menus, with the new pages after its own; the `Save` entry of the START menu), the option table every feature registers in, its config keys and command-line form, the new pages with every entry's text, and the build order.
- **smooth edges** (`smooth-edges.md`): the option that draws the scene twice as large and shrinks it: how, why not multisampling, what it costs, and what the next picture filter must know.
- **interpolation** (`interpolation.md`): the 60 FPS option (GPU-Q5b): which values are drawn in between two game passes and which never are, the three ways to do it compared, the delay and the mouse, the records it reads, and the work in tasks of at most a day.
- **upscalers plan** (`upscalers-plan.md`): FSR 3.1 and FSR 2.3 built from AMD's source for Linux and MinGW and proven on synthetic frames; what each version needs from the renderer per frame, which plan rows give it, how the option greys a version out, the licence findings, the run on a real card, and the rest of U2 in tasks of at most a day.
- **scene names** (`scene-names.md`): plain-language names and repository sources for all 74 slot scenes, mode-`ff` passes, Title, Ending, CAPCOM film, and trigger/reachability analysis for the 11 unreached scenes.
