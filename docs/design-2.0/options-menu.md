# 2.0 design study: the options menu inside the game, and the option table

Study only: options and a recommendation, no code. Read at `mml1-2.0` `9997f8d6fb` (the line numbers below are that
tree's). Feature definitions: [README](README.md). The user's answers win over a sibling note where they differ (plan
parts 5a and 5b; the later rulings of 2026-12-20: "1.0 mode" and its replay check are dropped, every feature stays an
option, DLSS is dropped). An option's default is the user's answer where there is one, else off. Siblings this note
builds on: [controls.md](controls.md), [glyphs.md](glyphs.md), [renderer.md](renderer.md) (section O, the overlay
layer), [save-timer.md](save-timer.md), [cutscene-skip.md](cutscene-skip.md), [foundation.md](foundation.md) (the
option table, its option C).

## Summary

1. **The game's two menus are built in two different ways.** The title menu is four tabs painted from the title
   texture with a hand-coded cursor (`Title_menu_step`). The START menu is a text-engine screen: one text with a
   choice list, and a table of nine step routines chosen by the answer. The game's own options screen is one more
   text (`Pad_layout_message`), shared by the title's third tab and the START menu's fifth screen. Neither menu has a
   free slot: a seventh START answer falls into `default: return 0`, and a fifth title tab has no picture.
2. **Recommended entry: a prompt line on both menus** ("2.0 Options" and a button picture), drawn by the overlay
   layer, as the user already chose for Save (SAVE-Q6, M2). Square is the button: neither menu's step reads it.
   No game text or table is touched.
3. **Recommended drawing: the overlay layer, in the game's look.** The page is drawn by PC code over the finished
   picture, with the game's own font cells read from video memory at run time and a window in the style of the game's
   text windows, scaled by whole numbers so it stays pixel-sharp at any resolution. It writes no game memory. While
   the page is open the pad layer keeps every button from the game, so the game's menu waits underneath.
4. **One option table** in `src/pc/features/option_table.c`: a row per option with its key, page, text as shown,
   values, its own default, its "off" value, "greyed out with the reason" test and the moment a change applies. The
   menu, the config file (a new `[options]` section of the existing INI) and the command line (`--option KEY=VALUE`)
   all read that one table. A self-test walks it; a lint refuses a brand name in any text a player sees.
5. **Three pages, 21 entries:** Controls (6), Graphics (9), Game (6), listed below with their text. **Build order:**
   six tasks of at most a day each (table, config and command line, overlay text module, menu model, entry and input
   hold, first real option), about 5 to 6 coder-days; after task 2 every feature can register its rows, and after
   task 5 they all appear in the menu with no further menu work.

## How it works today

"C" = read in the decompiled C; "doc" = taken from a project document; "not checked" = stated as a gap.

### The START menu

| Claim | Where | Read as |
|---|---|---|
| Start in play opens main state 4, `Start_menu_state`, only with no scene, fade or text window active and the player free. Its five steps: fade and stop the windows; `Start_init_menu_state`; run `Start_step_menu_screen` every pass and add its answer to the step; sync sounds; wait for the CD and return to state 3. The world is not stepped while the menu is up. | `src/main/game_states.c:468` to `:507`; the opening test: [save-timer.md](save-timer.md), "When the game lets you save" | C + doc |
| `Start_step_menu_screen` draws the backdrop (`Menu_draw_backdrop`, a 7 x 5 chain of 64-pixel sprites) and calls the step routine `Start_menu_step_handlers[step]` (nine entries, 0..8, no bounds check) with the state word `Start_menu_step`: byte 0 the screen, byte 1 its sub-step, byte 4 the choice. | `src/main/collide_moji_hud.c:10071` to `:10079`; `src/main/start_menu.c:1805`; `docs/naming/main-80080000.md` (row `Start_menu_step_handlers`) | C + doc |
| Screen 0, `Start_open_menu_screen`: closes the windows, starts the text `Start_menu_text[0]` in window 0, starts the opening effect, draws the status strip. | `src/main/collide_moji_hud.c:10086` to `:10093` | C |
| Screen 1, `Start_select_main_step`, is the top level. It draws the status strip, and when the text has an answer (bit 30 of the window flags `D_80098A58`, the choice in the low byte) maps answers 0..5 to screens 2, 3, 4, 5, 6 and 8. **Any other answer does nothing** (`default: return 0`). With no answer, Select (pad bit 0x1) opens screen 7 and Start (0x8) screen 8. No other button is read by the step itself. | `src/main/start_menu.c:44` to `:73` | C |
| Screens 2 to 6 are the five sub-screens; L1 and R1 cycle among them (`Start_choice_cycle`, 2..6 wrapping), Triangle or Start leaves one (`Start_cancel_check`). By the order of the source: 2 the item list (`Start_choice_list_step`, stated in its comment), 3 the choice menu with the four player settings (`Start_step_choice_menu`), 4 the buster parts (`Start_buster_screen_step`), 5 `Start_down_menu_step`, 6 the pad layout, the game's options screen (`Start_pad_layout_step`); 7 the two-question return to the title (`Start_confirm_return_to_title`); 8 closes the menu. | `src/main/start_menu.c:86`, `:232`, `:704`, `:847`, `:1008`, `:1055`, `:1120` to `:1153` | C; the table's order past entry 2 is **a hypothesis** (source order; the table was not decoded) |
| Each sub-screen loads its text from the disc before showing it (`Cd_enqueue_6(0xCC)`, `Cd_enqueue_7_file(0x16)`) into the text area `START_TEXT`, and starts one entry of it with `Moji_start_slot_message(slot, START_TEXT, entry)`. | `src/main/start_menu.c:89` to `:101`; `include/memmap.h:167` | C |
| **Drawing** is the text engine's: `Moji_start_slot_message` resets one of five window records and the engine draws the window and its glyphs every pass. A glyph is one 12 x 12 sprite from the font page (video memory x 960, y 256; 126 cells used, codes 0 to 0x83), 16 colour sets in the page; every byte from 0x84 is a command (choices, shading `0xAE`, variables). The status strip and the bars are packet chains built by hand (`Start_status_strip_draw`, `Start_bar_draw`). All of it goes into the game's ordering tables. | `src/main/collide_moji_hud.c:4524` to `:4531`; [glyphs.md](glyphs.md), "The font page and its upload"; `src/main/start_menu.c:1504`, `:1620` | C + doc |
| **Pad input** is the edge word `Pad_state_port1_edge` (new presses of this pass), filled by `Pads_update`, where `PC_HOOK(pads_update)` already sits. The step routines read it directly for Select, Start, L1, R1 and Triangle; the cursor and the confirm inside a text are read by the text engine's choice commands (not read here). | `src/main/start_menu.c:62`, `:1121`, `:1134`; [controls.md](controls.md), first table | C + doc; the engine's choice input **not checked** |

### The title menu and the game's own options

| Claim | Where | Read as |
|---|---|---|
| The title runs as its own task (`Title_run_task`): one handler of `Title_state_handlers` per pass by the task's state byte. In state 2 (the title picture) Cross or Start (0x4008) opens state 4, the menu. | `src/main/game.c:896` to `:927` | C |
| `Title_menu_step`, step 3, is the menu: Up and Down move the cursor (signed byte +0xC, entries 0..2, entry 3 only once the game was cleared), Left and Right at entry 3 change the difficulty byte `Game_work +0x5B`, Cross or Start acts (0 new game, 1 state 5 the load screen, 2 state 6 the options text, 3 steps the difficulty), Triangle goes back to the picture. No other button is read, and the step counts nothing down while it waits. | `src/main/game.c:1077` to `:1175` | C |
| The menu is **not text**: `Title_menu_tabs_draw(cursor)` draws three or four tab pictures as textured quads of the title's texture page, the highlighted one in another colour set. A new tab needs a new picture in that page. | `src/main/title_menu_draw.c:88` | C |
| The title's third tab opens `Title_message_step`: the text `Pad_layout_message[0]` in window 0, left on Start or when the text answers. **It is the same text the START menu's screen 6 shows.** | `src/main/game.c:1262` to `:1293`; `src/main/start_menu.c:1008` to `:1041` | C |
| That options text lives in the executable's text tables (`Moji_script_table`, entry 0x26). It changes settings by text commands that write through `Moji_variable_addresses` (variable 2 is the layout byte), shows both choices of a line at all times and shades the inactive one. On leaving, the START screen applies the layout to the player's button masks (`Actor_pad_masks_load`). | [glyphs.md](glyphs.md), "Where they appear"; `docs/naming/main-80080000.md` (rows `Moji_variable_addresses`, `Moji_script_table`); `src/main/start_menu.c:1030` | doc + C |
| **Saved bytes.** The game's options are bytes of `Game_work`, written into the save image and restored by `Game_restore_saved_work`: the button layout +0x54 (`Game_pad_mask_selection`), the pitch-button swap +0x55 (`Game_aim_pitch_button_select`), forced manual aim +0x56 (`Game_manual_aim_forced`), mono sound +0x58 (`Game_sound_mono`), the hidden map marker +0x59 (`Game_map_marker_hidden`). A new game resets them to 0. The four "player settings" of screen 3 (headgear and the like) are player-record bytes gated by scenario flags, saved with the player record. The difficulty +0x5B is set on the title and travels with a new game. | `src/main/memcard_save.c:853` to `:857`; `src/main/game.c:845` to `:848`; `config/symbols.us.main.txt`; `src/main/start_menu.c:369` | C |

### The PC side

| Claim | Where | Read as |
|---|---|---|
| The player's settings are one INI file with the sections `[game]`, `[keyboard]`, `[gamepad]`, `[display]`, `[audio]`, `[cards]`, `[launcher]`, parsed and written from one field table (`fields[]`: section, key, kind, range, fallback). A bad value warns once and takes its default; a save keeps the rest of the file. | `src/pc/game/user_config.c:20` to `:66`, `:562`; `src/pc/game/user_config.h` | C |
| The launcher (Dear ImGui, inside `pc_game`) edits the disc, scale, full screen, display fit and filter, SDL renderer, volume, cards and the bindings of the sixteen PS1 buttons, before the game starts. | `src/pc/launcher/launcher.cpp:408` to `:800`; `docs/playing.md`, "Launcher" | C + doc |
| Developer runs (a disc argument, `--headless`, the tests) do not read the player's settings; they take everything from the command line (`--scale`, `--fullscreen`, `--cd-timing off|cpu`, `--press`, `--press-file`, `--dump-frame`, ...). | `docs/playing.md:50`; `src/pc/game/pc_main.c:815` to `:1068` | doc + C |
| The picture is presented as one SDL texture of the game's display area (`SDL_UpdateTexture`, `SDL_RenderTexture`); nothing is drawn after it yet. The software GPU's video memory is readable by PC code (`gpu_soft_vram()`, 1024 x 512 words). | `src/pc/sdl/video.c:267` to `:291`; `src/pc/gpu/gpu_soft.h:64` | C |
| `src/pc/features/` does not exist yet. Game C reaches PC code only through `PC_HOOK(name, ...)`, which compiles to nothing on the PS1. | `include/version.h:17` to `:20`; `src/pc/runtime/hooks.h` | C |

## Options

### Where the page is entered

- **E1. A prompt line over the game's menus (recommended).** While the START menu is at its top level (screen 1)
  and while the title menu waits (state 4, step 3), the overlay layer draws one line in a free corner: `2.0 Options`
  and the picture of the button, in the layout the player chose (a key cap for a keyboard). Pressing it opens the
  page; the pad layer keeps that press from the game.
  - **The button: Square.** Neither `Start_select_main_step` nor `Title_menu_step` reads it. Still to prove by a
    scripted-pad test in the build task: that the text engine's choice input ignores Square at the START top level.
    If it does not, the fallback is L2 (no text of the game uses its picture; [glyphs.md](glyphs.md)).
  - **A finding for the save task:** [save-timer.md](save-timer.md) gives "Save: Select" as its example prompt, but
    Select at the START top level already opens the return-to-title question. The save prompt needs another button
    (recommended: R2), and both prompt lines are laid out together: `Save` above `2.0 Options`.
  - Look: matches the user's choice for Save (SAVE-Q6: "A prompt line on the start menu"). Game state: untouched.
    **Size:** half a day once the overlay text module exists.
- **E2. A real entry in each menu.** START: replace the top-level text by a PC-written copy with a seventh choice
  and catch answer 6 with a `PC_HOOK` in `Start_select_main_step` (its `default` arm makes that safe). Title: a
  fifth tab, which needs a new tab picture (our own art, uploaded into the title's texture page) and a hook around
  the cursor limit in `Title_menu_step`. It is the truest reading of "inside the game's menus", but the PC layer
  must then place text and art in game memory, the START text's layout must be decoded and re-authored, and the
  two menus need two unlike mechanisms. **Size:** 4 to 6 coder-days. **Risk:** game memory differs while the menu
  is up; the window may not fit a seventh line.
- **E3. A key of its own, anywhere** (for example F1). Smallest, but it is not in the game's menus, a pad has no
  spare button in play, and opening it in play means pausing the game by other means. Refused, except that the
  same key may also open the page from the two menus (no cost).

### How the page is drawn

| | Look | Scale at higher resolutions | Risk to game state | Size |
|---|---|---|---|---|
| **D1. The game's text engine**, fed a PC-written text in game memory | exactly the game's | with the picture: pixel art, scaled (GPU-Q2) | **high**: text bytes, a window record and variables in game memory; the engine's limits (window size, no scrolling list, 126 glyphs, no greyed line with a reason beside it) | 6 to 9 days: the command set must be decoded far enough to author texts |
| **D2. PC code adds primitives** (the game's font and window quads) to the game's ordering table | the game's | with the picture | **medium**: primitives are game memory; a long page can overflow the packet buffer ([cutscene-skip.md](cutscene-skip.md), "Where it draws", refused it for that reason) | 3 to 4 days |
| **D3. The overlay layer, in the game's look** (recommended) | the game's font and a window in its style; not the engine's own window, so a small difference is possible | whole-number multiples of the 12 x 12 cell, placed at the output's resolution: sharp at any size, never blurred by an upscaler (drawn after it; [renderer.md](renderer.md), O) | **none**: no game memory is written; only input is held back | 3 days: the text module (1.5, shared with the skip prompt and the timer) and the page (1.5) |
| **D4. The overlay layer with Dear ImGui** (the launcher's toolkit, already linked) | the launcher's, not the game's | sharp (vector font) | none | 1 to 2 days |

Details of D3:

- **The font.** The module reads the 12 x 12 cells from the font page in video memory when the page is opened (the
  game uploads it at every reset), with the game's own width table for spacing, so no font pixel is ever stored in
  the repository or the binary ([legal.md](../legal.md)). A table in PC code maps characters to glyph codes; it holds
  code numbers only.
- **Missing characters.** The page has 126 glyphs. The build task lists the characters the 21 entries need (letters,
  digits, `:`, `.`, `(`, `)`, `x`) against the cells; a character with no cell gets a small glyph of our own art in
  the same 12 x 12 size. The button pictures are the cells glyphs.md's swap already provides, so the prompt line
  and the bindings page follow the layout option with no extra work.
- **The window.** A filled, slightly transparent panel with a border in the colours of the game's text window,
  centred, 288 x 208 game pixels, the game's picture dimmed behind it. Layout: the three page names on top (L1 and
  R1 change page, as in the START menu), one entry a line (label left, value right), a help line at the bottom that
  also carries a greyed entry's reason.
- **One software rasteriser.** The module draws into its own RGBA buffer at a whole-number scale; the presenter
  uploads it as a second SDL texture after the game's (later a last Vulkan pass). A test can therefore draw the page
  without a window and compare the buffer with a stored picture of our own art only (a test font), and the headless
  runs never touch it.
- **While it is open.** The pad layer (`PC_HOOK(pads_update)`) passes no button to the game, so the START menu or the
  title menu waits in its own idle step; music and the menu's animation go on. The game is not frozen from outside
  (stopping the passes would stop the sound sequencer on held notes). The 2.0 timer keeps running (SAVE-Q4: it runs
  in the START menu). Closing the page (Triangle, Start or the prompt's button) returns the buttons one pass later,
  after all are released, so the closing press does not also act on the game's menu.
- **Input on the page:** Up and Down move, Left and Right change a value, Cross (and the left mouse button, CTL-Q5)
  confirms or opens a sub-page, Triangle goes back, L1 and R1 change page; the mouse may point and click. The same
  sounds as the game's menus cannot be played without a game call, so the page is silent in the first build
  (a later `PC_HOOK`-free call of `Sound_queue_command` from the pad hook is possible but writes game state).

### The option table

One file, `src/pc/features/option_table.c`, holds the whole list in menu order; its header `option_table.h` gives
every feature a named index. The list is static (a table of rows, not calls at start-up), so the order is the
menu's order, a self-test can walk it before anything runs, and no feature can exist outside it.

| Field | Meaning |
|---|---|
| `key` | the one name of the option: its key in the config file and on the command line, e.g. `game.run_and_shoot` (lower case, `page.name`) |
| `page` | Controls, Graphics or Game |
| `label`, `help` | the text as shown, and the explanation line under the page (may be empty) |
| `kind` | toggle (Off / On), choice (a list of value texts), range (low, high, step; shown as a bar and a number) or action (opens a sub-page, e.g. the bindings) |
| `values` | for a choice: per value its config name (`fsr1`) and its text as shown (`FSR 1`); a toggle's names are `off` and `on` |
| `fallback` | the row's own default, as listed under "The pages": the user's answer where there is one, else the same as `off` |
| `off` | the value that gives the 1.0 behaviour (`off`, `original`, `30`, ...); for a row with no such value (the sensitivities, `Upscaler quality`) the same as `fallback`, since the row acts only while another option is on |
| `disabled()` | NULL, or a function that returns NULL when the entry can be changed, else the reason as a short text; the entry is then drawn grey and its reason shown on the help line ("greyed out with the reason", never hidden) |
| `value_disabled(v)` | the same per value of a choice (an upscaler version this system cannot run) |
| `applies` | when a change takes effect: `now` (the next pass), `on_close` (when the page closes, between passes; [controls.md](controls.md) asks this for the scheme), `next_load` (at the next area load) or `restart` (after the game is started again; the help line says so) |
| `changed(old, new)` | optional: called at that moment so the feature can act |

- **Reading.** A feature asks `pc_option(PC_OPT_RUN_AND_SHOOT)` and gets the value in force; a pending value
  (`on_close`, `next_load`, `restart`) is held by the table until its moment. A lint refuses 2.0 code that keeps a
  setting anywhere else (foundation.md, option C, rule 1).
- **A disabled entry reads as its `off` value** (not its default) whatever is stored, so a stored "FSR 3.1" on a system
  that cannot run it behaves as Off and is shown grey with the reason; the stored value is kept for the day it can run.
- **`Fix flicker` is the one feature row whose default is not its `off` value** (GPU-Q3: on by default with the new
  renderer, off with the original one). It needs no special code: the default is On, and with `Renderer` at Original
  the row is disabled, so it reads as Off and is shown so. Once High resolution is in force the row is enabled and
  reads On unless the player has set it to Off; a stored Off is never overwritten.
- **Config keys.** A new section `[options]` in the existing INI, one line per row, the key without quotes and the
  value by name: `game.run_and_shoot = on`, `graphics.upscaler = fsr1`, `controls.mouse_sensitivity = 5`. Names, not
  numbers, so a list can be reordered. `user_config.c` gets the section as one generic field kind that asks the
  table; its rules stay (bad value: one warning and the default; a save keeps unknown lines; written when the page
  closes). Rows that already have a key keep it: Display is `[game] fullscreen`, Scaling `[display] fit`, Filter
  `[display] filter`; the table row names that field instead of a new one. Bindings stay in `[keyboard]` and
  `[gamepad]` and gain `[mouse]` (the controls task's work).
- **Command line, for tests.** `--option KEY=VALUE`, repeatable, the same keys and value names; an unknown key or
  value is a usage error (exit 2), a disabled one is accepted and reads as its `off` value with one warning line.
  `--list-options` prints the table (key, values, default, page, label), for tests and for the documentation.
  Developer runs do not read the player's file; they start from the listed defaults unless `--option` says otherwise.
  With those, every feature reads as its `off` value (`Fix flicker` too, since `Renderer` is Original), which keeps the
  release replay on 1.0 behaviour now that the separate "1.0 mode" switch is dropped. `--option` is each feature's
  test handle.
- **Self-tests** (no disc): keys unique and well formed; every `fallback` and `off` value valid; **every row's default
  equals the one listed in the tables below** (the test holds its own copy of the list, so changing a default means
  changing both); with all defaults in force every feature row reads as its `off` value; `Fix flicker` reads On with
  `graphics.renderer` at High resolution, Off there once set to Off, and Off with the renderer at Original whatever is
  stored; `controls.button_pictures` takes all four values, `auto` included; every label, value and reason fits the
  page's width in the game's font widths; a lint over every text a player can see (labels, values, help, reasons, the
  prompt line) that refuses the brand words Sony, PlayStation, Microsoft, Xbox, Nintendo and Switch and the name
  `mml2`; the INI round trip of every row; `--option` for every row.

### The pages, with every entry's text as shown

Page names as shown: `Controls`, `Graphics`, `Game`. "Key" is the row's key. "Default" is the row's own
default: off (the 1.0 behaviour) unless a user answer, named in the cell, says otherwise. Each row was checked against
parts 5a and 5b of the user's answers: GPU-Q3 is the only one that turns a feature on by default.

**Controls**

| Text as shown | Values as shown | Default | Key | Applies | Greyed out when (reason shown) |
|---|---|---|---|---|---|
| `Control scheme` | `1.0 (original)` / `2.0 (mouse and stick aim)` | `1.0 (original)` | `controls.scheme` | on close | |
| `Mouse sensitivity` | bar, 1 to 10 | 5 | `controls.mouse_sensitivity` | now | scheme is 1.0: `Needs control scheme 2.0` |
| `Stick sensitivity` | bar, 1 to 10 | 5 | `controls.stick_sensitivity` | now | scheme is 1.0: `Needs control scheme 2.0` |
| `Invert right stick` | `Off` / `On` | `Off` | `controls.invert_stick` | now | scheme is 1.0: `Needs control scheme 2.0` |
| `Button pictures` | `△○×□` / `YBAX` / `XABY` / `Auto`; help line for `Auto`: `Follows the type of the connected controller.` | `△○×□` (the original) | `controls.button_pictures` | now | |
| `Key bindings` | opens the bindings sub-page (keyboard, mouse, gamepad; every mouse button bindable, CTL-Q5) | (none: an action) | (action) | now | |

**`Auto`** (config name `auto`; the others are `shapes`, `ybax`, `xaby`) follows the connected pad's type, as the user
accepted with the glyph questions ([glyphs.md](glyphs.md), question 2):

- The pad layer already opens each gamepad through SDL (`src/pc/sdl/pad_sdl.c`, `open_gamepad`); the feature asks SDL
  for the type of the open pad and maps it to one of the three layouts: PlayStation types to `△○×□`, Xbox types to
  `YBAX`, Switch types to `XABY`. The type names stay in code; the player sees only `Auto` and the layouts.
- A generic or unknown type, or no pad connected, gives `△○×□`, the original.
- With more than one pad connected, the pad that last sent an input decides. The pictures are looked up again when a
  pad is connected or removed and when another pad is used, so they change without opening the menu.
- The three fixed values never change by themselves, whatever is connected.

When the last input came from the keyboard or mouse the text boxes show the bound key in place of the button picture,
whatever `Button pictures` says (`Auto` included); that is automatic, not an entry. The next pad input brings the
chosen layout back. The crosshair is part of scheme 2.0 (CTL-Q1), not an entry.
The game's own layout, pitch swap and lock-on settings stay on the game's own options screen, untouched.

**Graphics**

| Text as shown | Values as shown | Default | Key | Applies | Greyed out when (reason shown) |
|---|---|---|---|---|---|
| `Display` | `Windowed` / `Full screen` | `Windowed` (1.0's) | `[game] fullscreen` (existing) | now | |
| `Renderer` | `Original` / `High resolution` | `Original` | `graphics.renderer` | restart (the first build; `now` if the renderer task proves a live switch) | no usable graphics device: `This system has no supported graphics device` |
| `Resolution` | `Original (320x240)` / `Display (WxH)` / the whole multiples between them, as `WxH` | `Original (320x240)` | `graphics.resolution` | now | renderer is Original: `Needs the High resolution renderer` |
| `Upscaler` | `Off` / `FSR 1` / `FSR 2.3` / `FSR 3.1` | `Off` | `graphics.upscaler` | now | per value: `Needs the High resolution renderer` (2.3, 3.1), `Not supported by this graphics device`, `Not included in this build` |
| `Upscaler quality` | `Native` / `Quality` / `Balanced` / `Performance` / `Ultra performance` | `Native` | `graphics.upscaler_quality` | now | upscaler is Off: `Needs an upscaler` |
| `Frame rate` | `30 FPS (original)` / `60 FPS`; help line: `The game itself still runs at 30. Only the drawing is smoothed.` | `30 FPS (original)` | `graphics.frame_rate` | now | renderer is Original: `Needs the High resolution renderer` |
| `Fix flicker` | `Off` / `On` | **`On`** (GPU-Q3); reads Off while the renderer is Original | `graphics.fix_flicker` | now | renderer is Original: `Needs the High resolution renderer` |
| `Scaling` | `4:3` / `Whole multiples` / `Stretch` | `4:3` (1.0's) | `[display] fit` (existing) | now | |
| `Filter` | `Sharp` / `Smooth` | `Sharp` (1.0's) | `[display] filter` (existing) | now | |

`FSR` is the upscaler's own published name, kept as the README has it; DLSS has no row (GPU-Q4). The resolution
list is built at start-up from the display, which is why `values` may be filled by a function.

**Game**

| Text as shown | Values as shown | Default | Key | Applies | Greyed out when (reason shown) |
|---|---|---|---|---|---|
| `Run and shoot` | `Off` / `On` | `Off` | `game.run_and_shoot` | on close | |
| `Fast loading` | `Off` / `On` | `Off` | `game.fast_loading` | next load | |
| `Save anywhere` | `Off` / `On` | `Off` | `game.save_anywhere` | on close | |
| `Play timer` | `Off` / `On` | `Off` | `game.play_timer` | now | |
| `Skip cutscenes` | `Off` / `On`; help line: `Press Start in a cutscene, then hold OK for 3 seconds.` | `Off` | `game.skip_cutscenes` | now | |
| `Mash through text` | `Off` / `On` | `Off` | `game.mash_text` | now | |

`Run and shoot` is on the Game page because the user's list puts it under Game Options ([controls.md](controls.md)
had it under Controls); it works in both control schemes (CTL-Q3). `Play timer` shows or hides the clock on screen
only: the time is always kept in the 2.0 save (SAVE-Q1). The Save prompt and its greyed reasons (SAVE-Q7) are on
the START menu, not here.

## Recommendation

E1 with D3 and the one static table: a prompt line on the START menu's top level and on the title menu, a page
drawn by the overlay layer in the game's font, and `src/pc/features/option_table.c` behind the menu, the config
file and `--option`. It keeps the rule that 2.0 writes no game memory for a menu, it looks like the game at any
resolution, and it costs the least because the text module is needed anyway by the skip prompt, the timer and the
Save prompt. D4 is the stopgap if the font work slips: the table and the keys are the same, only the drawing changes.

### Build order (each task at most a day; the PS1 build is untouched, `make check` stays byte-identical)

| # | Task | Files | Tests |
|---|---|---|---|
| 1 | **The table.** The row type, the three pages, `pc_option()`, pending values and their moments, the first rows as placeholders (`game.fast_loading` wired to nothing yet) | new `src/pc/features/option_table.c`, `option_table.h`; the PC build list | `tests/test_option_table.py` over a small test program: the self-tests above (keys, the listed default of every row, `Fix flicker` under both renderers, widths by a stub width table, the brand-word lint) |
| 2 | **Config and command line.** The `[options]` section through `user_config.c`'s field table; `--option KEY=VALUE`, `--list-options`; developer runs start from the listed defaults | `src/pc/game/user_config.c`, `user_config.h`, `src/pc/game/pc_main.c`, `docs/playing.md`, `docs/commands.md` | INI round trip per row (`controls.button_pictures = auto` among them) and the bad-value warning (extend the existing user-config tests); usage errors; `--list-options` output against the table |
| 3 | **The overlay text module.** The software rasteriser (cells from a font source, width table, whole-number scale, panel and border), the character map, own glyphs for missing characters; the second texture in the presenter | new `src/pc/features/overlay_text.c`, `overlay.c`; `src/pc/sdl/video.c` | a picture test with a test font of our own (no disc); a disc test in MJS that every character of the table's texts has a cell or an own glyph |
| 4 | **The menu model.** Pure logic, no drawing: pages, cursor, value change, greyed rows and the reason, sub-pages, the apply moments; draws through task 3 | new `src/pc/features/options_menu.c` | a table-driven test: a list of presses in, the expected cursor, values and `changed()` calls out; a picture test of each page with the test font |
| 5 | **Entry and input hold.** The prompt line on the START top level and the title menu; Square opens the page; the pad hook holds every button while it is open and until release after it closes; the config is written on close | new `src/pc/features/options_entry.c`; `src/pc/runtime/pad.c` or the `pads_update` handler; no game C (both menus are recognised by reading `Game_work`'s state, `Start_menu_step` and the title task's record) | a scripted-pad run in MJS (`--press-file`): open START, Square, change a toggle, close; the RAM hash at the end equals that of a run that waits the same number of passes with no button pressed in place of the Square part (no game memory written), and the config file holds the new value; the same on the title |
| 6 | **The first real option, end to end:** `Fast loading` (the existing `--cd-timing off`), applied at the next load | `src/pc/features/fast_loading.c`, `option_table.c` | `--option game.fast_loading=on` gives the pass counts of `--cd-timing off` on one stage load; off gives today's |

About 5 to 6 coder-days. **When other features can plug in:** after task 2 a feature adds its rows and reads
`pc_option()`, and is testable by `--option` with no menu at all; after task 5 its rows appear in the menu by being
in the table. Suggested order of the features on top: fast loading (task 6), mash through text, the play timer
(needs task 3), skip cutscenes (tasks 3 and 5's input hold), save anywhere (its prompt line shares task 5), the
control scheme and bindings sub-page, button pictures (its test feeds `Auto` a faked pad type: one of each family,
an unknown one, none, two pads used in turn, and a keyboard press), then the renderer rows as that work lands; a Graphics row
whose feature is not built yet is in the table from the start, greyed with `Not included in this build`.

## Open questions

Each with a recommendation; the notes and the user's answers settle the rest (OPT-Q3, the default of `Fix flicker`, is
not a question: GPU-Q3 decides it).

1. **OPT-Q1. Entry: a prompt line (E1) or real entries in the game's menus (E2)?** Recommended: **E1**, as chosen
   for Save (SAVE-Q6). E2 costs 4 to 6 days more and writes text and art into game memory.
2. **OPT-Q2. The look of the page: the game's font over the picture (D3) or the launcher's look (D4)?**
   Recommended: **D3**; D4 only as a stopgap.
3. **OPT-Q4. The 1.0 display settings (`Display`, `Scaling`, `Filter`) in the game's menu as well as the
   launcher?** Recommended: **yes, both**, on the same config keys; the launcher is left as 1.0 has it. Volume and
   the cards stay launcher-only (no Audio page in the user's list).
4. **OPT-Q5. The prompt buttons: Square for `2.0 Options`, R2 for `Save`** (Select is taken by the game's
   return-to-title question)? Recommended: **yes**, both shown in the chosen button pictures; the build task's
   scripted-pad test confirms the game's text ignores them.

Gaps left for the build tasks: the step table's order past entry 2 and the text engine's choice input (task 5's
test settles both); which characters the font lacks (task 3); whether the renderer can switch without a restart
(the renderer task).
