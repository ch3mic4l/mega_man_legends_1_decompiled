# 2.0 design study: the options menu inside the game, and the option table

Study only: options and a recommendation, no code. Read at `mml1-2.0` `9997f8d6fb` (the line numbers below are that
tree's). Feature definitions: [README](README.md). The user's answers win over a sibling note where they differ (plan
parts 5a and 5b; the later rulings of 2026-12-20: "1.0 mode" and its replay check are dropped, every feature stays an
option, DLSS is dropped). An option's default is the user's answer where there is one, else off. The user's rulings of
2026-12-21 settle the entry, the look and the display rows: one Options screen, reached by the game's own entries on
both menus, holding the game's settings and the new ones; the game's font and window style; `Display`, `Scaling` and
`Filter` in this screen and in the launcher; and `Save` as an ordinary entry of the START menu while Save anywhere is
on. Siblings this note builds on: [controls.md](controls.md), [glyphs.md](glyphs.md), [renderer.md](renderer.md)
(section O, the overlay layer), [save-timer.md](save-timer.md), [cutscene-skip.md](cutscene-skip.md),
[foundation.md](foundation.md) (the option table, its option C).

## Summary

1. **The game's two menus are built in two different ways.** The title menu is four tabs painted from the title
   texture with a hand-coded cursor (`Title_menu_step`). The START menu is a text-engine screen: one text with a
   choice list, and a table of nine step routines chosen by the answer. The game's own options screen is one more
   text (`Pad_layout_message`), shared by the title's third tab and the START menu's fifth screen. Neither menu has a
   free slot: a seventh START answer falls into `default: return 0`, and a fifth title tab has no picture.
2. **One Options screen, the game's own** (user, 2026-12-21). The title's third tab and the START menu's options
   sub-screen both already open it, so no entry, prompt or picture is added to either menu.
   **Recommended: the game's screen stays as the first page, untouched (S1), and the new pages follow it**, turned
   with L2 and R2, which that screen does not read. L1 and R1 keep cycling the START sub-screens.
3. **Drawing: the overlay layer, in the game's font and window style** (user, 2026-12-21). PC code draws the new pages
   over the finished picture, with the font cells read from video memory at run time and the same three windows as the
   game's page, scaled by whole numbers so they stay pixel-sharp at any resolution. The game's five settings are still
   changed, applied and saved by the game's own code.
4. **`Save` and `Quit game` in the START menu** (user, 2026-12-21 and 2026-12-24): `Save` is added between `Options` and `Close` while Save
   anywhere is on, and `Quit game` is an entry in the START menu (Escape never closes the game; `src/pc/features/start_menu_save.c:254`). **Recommended: the game's text engine draws them (T1)**, from a copy of the menu's text that PC code
   extends at run time and keeps outside game memory.
5. **One option table** in `src/pc/features/options/option_table.c`: a row per option with its key, page, text as shown,
   values, its own default, its "off" value, "greyed out with the reason" test and the moment a change applies. The
   menu, the config file (a new `[options]` section of the existing INI) and the command line (`--option KEY=VALUE`)
   all read that one table. A self-test walks it; a lint refuses a brand name in any text a player sees.
6. **Four pages:** General (the game's five settings) and three new ones with 27 entries: Controls (9), Graphics (11),
   Game (7), listed below with their text. **Build order:** six tasks of at most a day each (table, config and command
   line, overlay text module, page model, joining the game's screen, first real option), about 5 to 6 coder-days; after
   task 2 every feature can register its rows, and after task 5 they all appear in the menu with no further menu work.

## How it works today

"C" = read in the decompiled C; "doc" = taken from a project document; "not checked" = stated as a gap.

### The START menu

| Claim | Where | Read as |
|---|---|---|
| Start in play opens main state 4, `Start_menu_state`, only with no scene, fade or text window active and the player free. Its five steps: fade and stop the windows; `Start_init_menu_state`; run `Start_step_menu_screen` every pass and add its answer to the step; sync sounds; wait for the CD and return to state 3. The world is not stepped while the menu is up. | `src/main/game_states.c:468` to `:507`; the opening test: [save-timer.md](save-timer.md), "When the game lets you save" | C + doc |
| `Start_step_menu_screen` draws the backdrop (`Menu_draw_backdrop`, a 7 x 5 chain of 64-pixel sprites) and calls the step routine `Start_menu_step_handlers[step]` (nine entries, 0..8, no bounds check) with the state word `Start_menu_step`: byte 0 the screen, byte 1 its sub-step, byte 4 the choice. | `src/main/collide_moji_hud.c:10071` to `:10079`; `src/main/start_menu.c:1805`; `docs/naming/main-80080000.md` (row `Start_menu_step_handlers`) | C + doc |
| Screen 0, `Start_open_menu_screen`: closes the windows, starts the text `Start_menu_text[0]` in window 0, starts the opening effect, draws the status strip. | `src/main/collide_moji_hud.c:10086` to `:10093` | C |
| **The top level's text** (`Start_menu_text[0]`): one window at x 88, y 80, 12 cells wide and 6 lines high, so it ends at y 152. Six lines, `Normal Items`, `Special Items`, `Buster Parts`, `Special Weapons`, `Options`, `Close`, each led by a choice command `0x96` that holds the entries the four directions go to. Then `0xD6` starts the help text of the cursor's entry in window 2 (y 188): it takes entry 0xDD plus the cursor from the game's text table, or, if the text was started as a table of its own, from that table. Last comes `0x97`: Cross answers with the cursor's entry, Triangle and Start **with the last entry**, whatever it is. | text entries 0xDD to 0xE3 and the menu text decoded locally from the user's own EXE; `src/main/collide_moji_hud.c:5122` to `:5347`, `:5900` | data + C |
| Screen 1, `Start_select_main_step`, is the top level. It draws the status strip, and when the text has an answer (bit 30 of the window flags `D_80098A58`, the choice in the low byte) maps answers 0..5 to screens 2, 3, 4, 5, 6 and 8. **Any other answer does nothing** (`default: return 0`). With no answer, Select (pad bit 0x1) opens screen 7 and Start (0x8) screen 8. No other button is read by the step itself. | `src/main/start_menu.c:44` to `:73` | C |
| Screens 2 to 6 are the five sub-screens; L1 and R1 cycle among them (`Start_choice_cycle`, 2..6 wrapping), Triangle or Start leaves one (`Start_cancel_check`). 2 is the item list (`Start_choice_list_step`), 3 the choice menu with the four player settings (`Start_step_choice_menu`), 4 the buster parts (`Start_buster_screen_step`), 5 `Start_down_menu_step`, 6 the pad layout, the game's options screen (`Start_pad_layout_step`); 7 the two-question return to the title (`Start_confirm_return_to_title`); 8 closes the menu. | `src/main/start_menu.c:86`, `:232`, `:704`, `:847`, `:1008`, `:1055`, `:1120` to `:1153` | C; the order: the nine addresses of `Start_menu_step_handlers`, read locally from the EXE and matched with the symbol list |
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
| **What the options screen shows.** Three windows, 264 pixels wide: the heading `Options` at y 32, the list at y 62, a two-line help text at y 188. The list has six lines, 18 pixels apart: `Turn` (layout byte +0x54), `Free Look` (+0x55), `Sound` (+0x58), `Map` (+0x59), `Lock-On` (+0x56) and `Close`. Each setting line is one command `0xAD` with two values, 0 and 1. | text entries 0x25 and 0x26 decoded locally from the user's own EXE; `Moji_variable_addresses` entries 2 to 6 | data |
| **What it reads.** On a setting line (`Moji_draw_AD_choice_toggle_cursor`): Up and Down move, Left sets 0, Right sets 1, Cross toggles; the byte in `Game_work` changes at once. The end of the list (`Moji_cmd_97_choice_select`): Cross on `Close` answers, Triangle answers from any line, and so does Start while the main state is 4 (the START menu); on the title Start is read by `Title_message_step`. In the START menu L1 and R1 (`Start_choice_cycle`) go to the next sub-screen. **Nothing on this screen reads L2, R2, Square, Circle or Select.** Sounds: 0x81 cursor, 0x82 change, 0x83 leave. | `src/main/collide_moji_hud.c:5209`, `:5667`; `src/main/start_menu.c:1008`, `:1134`; `src/main/game.c:1262` | C + data |
| **How the layout takes effect.** Closing the START screen by `Close`, Triangle or Start calls `Actor_pad_masks_load`. Leaving it with L1 or R1 does not: the layout byte is changed, but the masks follow only at the next stage reset (`Actor_stage_reset`). This is 1.0 behaviour and stays. | `src/main/start_menu.c:1024` to `:1035`; `src/main/actor_actions.c:126` | C |
| **Saved bytes.** The game's options are bytes of `Game_work`, written into the save image and restored by `Game_restore_saved_work`: the button layout +0x54 (`Game_pad_mask_selection`), the pitch-button swap +0x55 (`Game_aim_pitch_button_select`), forced manual aim +0x56 (`Game_manual_aim_forced`), mono sound +0x58 (`Game_sound_mono`), the hidden map marker +0x59 (`Game_map_marker_hidden`). The new-game set-up shown there resets all but +0x56 to 0. The four "player settings" of screen 3 (headgear and the like) are player-record bytes gated by scenario flags, saved with the player record. The difficulty +0x5B is set on the title and travels with a new game. | `src/main/memcard_save.c:853` to `:857`; `src/main/game.c:845` to `:848`; `config/symbols.us.main.txt`; `src/main/start_menu.c:369` | C |

### The PC side

| Claim | Where | Read as |
|---|---|---|
| The player's settings are one INI file with the sections `[game]`, `[keyboard]`, `[gamepad]`, `[display]`, `[audio]`, `[cards]`, `[launcher]`, parsed and written from one field table (`fields[]`: section, key, kind, range, fallback). A bad value warns once and takes its default; a save keeps the rest of the file. | `src/pc/game/user_config.c:20` to `:66`, `:562`; `src/pc/game/user_config.h` | C |
| The launcher (Dear ImGui, inside `pc_game`) edits the disc, scale, full screen, display fit and filter, SDL renderer, volume, cards and the bindings of the sixteen PS1 buttons, before the game starts. | `src/pc/launcher/launcher.cpp:408` to `:800`; `docs/playing.md`, "Launcher" | C + doc |
| Developer runs (a disc argument, `--headless`, the tests) do not read the player's settings; they take everything from the command line (`--scale`, `--fullscreen`, `--cd-timing off|cpu`, `--press`, `--press-file`, `--dump-frame`, ...). | `docs/playing.md:50`; `src/pc/game/pc_main.c:815` to `:1068` | doc + C |
| The picture is presented as one SDL texture of the game's display area (`SDL_UpdateTexture`, `SDL_RenderTexture`); nothing is drawn after it yet. The software GPU's video memory is readable by PC code (`gpu_soft_vram()`, 1024 x 512 words). | `src/pc/sdl/video.c:267` to `:291`; `src/pc/gpu/gpu_soft.h:64` | C |
| `src/pc/features/` does not exist yet. Game C reaches PC code only through `PC_HOOK(name, ...)`, which compiles to nothing on the PS1. | `include/version.h:17` to `:20`; `src/pc/runtime/hooks.h` | C |

## Options

### How the new settings join the game's Options screen

The entry is settled (user, 2026-12-21): "Yes put it on the title and start menu but just call it options if there is
already an options menu just add the new features in there". Both menus have that entry, and both show the same text.
What is left to choose is how the two sets of settings share the screen.

| | The game's five settings | L1 and R1 | Risk | Size |
|---|---|---|---|---|
| **S1. The game's page first, untouched; the new pages follow it** (recommended) | the game's own text, cursor, help and sounds; its own code writes the bytes | as in 1.0, on every page | low: nothing of the game's screen is copied; the seam is that page 1 is drawn by the game and pages 2 to 4 by the overlay, so the windows must match | 1 day on top of the page itself |
| **S2. Our page replaces it and lists the game's settings too** | PC code writes the same five bytes; it must also copy the labels, both values, ten help texts, the shading and the sounds, and still let the game's step apply the button masks on closing | as in 1.0 only if our page passes them on | medium: a second writer of saved bytes, and a copy of the game's behaviour that needs its own equality tests (each setting changed both ways: same `Game_work` bytes, same masks, same save image) | 2 to 3 days more |
| **S3. The game's text is extended with new lines** | the game's own | as in 1.0 | high: the command `0xAD` knows only two values of one byte (no lists, bars or greyed lines), the window is full, and new variables must be placed in game memory | 6 to 9 days |

**S1 in detail:**

- **Turning pages.** L2 goes to the page before, R2 to the page after, wrapping: `General` (the game's page),
  `Controls`, `Graphics`, `Game`. The same on both menus. L1 and R1 are never used by a page: in the START menu they
  leave Options for the next sub-screen from any page, as in 1.0; on the title they do nothing, as in 1.0.
- **How the player finds them.** The heading window has free space to the right of the word `Options`. The overlay
  writes the page name there between the pictures of L2 and R2, on the game's page too: `L2 General 1/4 R2`. That one
  line is all that changes on the game's page. *Built otherwise (m7-optmenu20a):* the game centres `Options`, which leaves too
  little room at its right, so the line is split around it: `L2 General` at the left end, `1/4 R2` at the right, on every page.
- **Which passes count as open.** START menu: main state 4 with `Start_menu_step` at screen 6, sub-step 2. Title: the
  title task in state 6, step 2. Both are only read; no game C and no new hook is needed.
- **Which buttons reach the game on a new page.** Start, Triangle, L1 and R1 pass: the game's step then closes the
  screen or changes the sub-screen itself, with its own sound, CD request and button masks. All others are held back by
  the pad layer (`PC_HOOK(pads_update)`), so the game's cursor waits where it was. On the game's page every button
  passes except L2 and R2. After a page turn a held button counts only once it has been released.
- **Leaving.** As soon as the game's step leaves sub-step 2 the overlay stops drawing, the config file is written and
  the next visit starts at `General`.
- **The bindings sub-page** is the one place that holds back every button (it must be able to read them all); it ends
  by its own `Back` line or Triangle.

#### The bindings sub-page, for whoever draws it

The launcher's Controls page is on the same model (`src/pc/features/options/bindings_launcher.h`, m7-bindings20afix1): the same table, swap
and settings lines, without the question before a swap. A change in either place writes the lines of the cells it changes and no other,
unless the file would then give something else than is shown.

The logic exists (`src/pc/features/options/bindings.h`, m7-bindings20a); this is what the page shows and which call it makes. The page
is built (m7-bindpage20a: `bindings_page.c`; `docs/pc-options-pages.md`, "Key bindings", says where it differs from this list and why),
and the row `Key bindings` is live.

- **Rows:** `pc_bindings_rows()`, 17 today: the sixteen buttons of the input layer's table in its order, then `OK`. Text:
  `pc_bindings_label`. Then two lines of the page's own, `Reset all` and `Back`. 19 lines do not fit one window: show 8 and
  scroll with the cursor, `Reset all` and `Back` always in sight below them.
- **Columns:** `Keyboard`, `Mouse`, `Controller`. The text of a cell is `pc_bindings_cell(row, column).text`; empty shows as `-`. The longest
  default is `Enter, Keypad Enter`. As built (m7-bindnames20a): no name is cut; the columns follow their widest names, brief names
  (`KP Enter`) stand where the whole ones have no room, two names of a cell one under the other, and the help line has the whole text
  of the cursor's cell ([pc-options-pages.md](../pc-options-pages.md), "Key bindings", "Names").
- **A cell that is not the default** (`is_default` 0) is in the colour of a changed value. `follows` is OK without an input of its own: its
  text is Cross's, shaded, and its `normal` is Cross's present input too.
- **Buttons on a cell** (nothing reaches the game while the sub-page is open): Cross or OK `pc_bindings_change`, Square `pc_bindings_clear`,
  Select `pc_bindings_reset`, Triangle leaves. The way out calls `pc_bindings_cancel` and `pc_bindings_save`; call the save after each
  change too, because the window can close at any time (it writes only when something changed). Call
  `pc_bindings_pass` once a pass. OK here is also an input bound to OK alone, which no pad mask holds: the screen hands its press to the
  page as Cross's (`pc_options_screen_ok`; `docs/pc-options-pages.md`, "OK"), on the other new pages too. The page has no Back or Cancel
  binding of its own: Triangle is the only way back besides the line `Back`, and the model never lets Triangle lose its last key.

| State (`pc_bindings_pass`) | Shown in the help line | What the page does |
|---|---|---|
| `IDLE`, no message | `Cross: change   Square: clear   Select: reset`, and `Default: ` with the cell's `normal` | moves the cursor |
| `IDLE`, a message | `pc_bindings_message()` until the cursor moves | moves the cursor |
| `LET_GO` | `Let go of everything.` | nothing; no input reaches it |
| `LISTENING` | `Press the new key.` / `Press the new mouse button.` / `Press the new controller button.`, then `Esc: cancel` and `pc_bindings_seconds()` | nothing; no input reaches it |
| `CONFLICT` | `Already used by Circle.` (the message), then `Swap the two?` with `Yes` and `No`, the cursor on `No` | `pc_bindings_answer(1)` or `(0)` |

**The other messages** (all from `pc_bindings_message`):

| Text | When |
|---|---|
| `Nothing changed.` | Escape, 5 seconds without a press, the window lost the focus, the controller was unplugged |
| `This key opens the menu.` | Escape as a key (the wait already ends on it, so only a caller that asks for it by itself sees this) |
| `This key turns full screen on and off.` | F11 |
| `This key cannot be used.`, `This button cannot be used.` | it has no name the settings file could keep |
| `No controller is connected.` | the Controller column without one |
| `Used by L1, which has no other. Change L1 first.` | a swap would leave the other row with nothing |
| `Cross must keep a key or mouse button of its own.`, the same for Triangle, Up, Down, Start and R2 | the change would leave menus without a confirm, a way back or a way to the other lines, or (Start, m7-bindpage20a) the game without a way past the title picture and into the START menu, where this page is, or (R2, m7-bindpage20afix3) the Options screen without a way to its Controls page, where this page is. A controller does not count: it can be unplugged; nor, but for Cross, a mouse button that is OK too; nor, for R2, the right click it has together with L2 under control scheme 2.0 |

**Rules the page can rely on:** a change acts at once; what is held at that moment, the new input included, reaches nobody before it is let go and
pressed again (the wheel: until it has rested for a quarter of a second). An input is in one row of its column; only OK may share, with Cross, and on the mouse with any button (the left button is OK in
menus and may fire in play). The mouse's defaults are none under control scheme 1.0; under 2.0 Square has the left button and L2 the
right one (`pc_bindings_refresh` when the scheme changes).

### How the pages are drawn

The user settled the look on 2026-12-21: "Use the games own font and window style so it all matches in game". That
leaves three ways to draw it. The launcher's look (D4, Dear ImGui) is refused, also as a stopgap.

| | Look | Scale at higher resolutions | Risk to game state | Size |
|---|---|---|---|---|
| **D1. The game's text engine**, fed a PC-written text in game memory | exactly the game's | with the picture: pixel art, scaled (GPU-Q2) | **high**: text bytes, a window record and variables in game memory; the limits named under S3 | 6 to 9 days: the command set must be decoded far enough to author texts |
| **D2. PC code adds primitives** (the game's font and window quads) to the game's ordering table | the game's | with the picture | **medium**: primitives are game memory; a long page can overflow the packet buffer ([cutscene-skip.md](cutscene-skip.md), "Where it draws", refused it for that reason) | 3 to 4 days |
| **D3. The overlay layer** (recommended) | the game's font cells and a window in its style, compared with the game's own page in a picture test | whole-number multiples of the 12 x 12 cell, placed at the output's resolution: sharp at any size, never blurred by an upscaler (drawn after it; [renderer.md](renderer.md), O) | **none** from drawing | 3 days: the text module (1.5, shared with the skip prompt and the timer) and the page (1.5) |

Details of D3:

- **The font.** The module reads the 12 x 12 cells from the font page in video memory when the screen is opened (the
  game uploads it at every reset), with the game's own width table for spacing, so no font pixel is ever stored in
  the repository or the binary ([legal.md](../legal.md)). A table in PC code maps characters to glyph codes; it holds
  code numbers only.
- **Missing characters.** The page has 126 glyphs. The build task lists the characters the entries need (letters,
  digits, `:`, `.`, `(`, `)`, `/`, `x`) against the cells; a character with no cell gets a small glyph of our own art in
  the same 12 x 12 size. The button pictures are the cells glyphs.md's swap already provides, so the L2 and R2 pictures
  and the bindings sub-page follow `Button pictures` with no extra work.
- **The windows.** The same three as the game's page, at the same places: the heading with the page name, the list,
  and the help text (which also carries a greyed entry's reason). They cover the game's own windows exactly and are
  opaque there, so the waiting game page does not show through. The colours are read from the game's window, not
  guessed. *Built otherwise (m7-optmenu20a):* the game's windows are translucent, so ours are too, and the packets of the
  waiting game page are left out of the picture instead (`docs/pc-options-pages.md`). In the list window (nine lines of 12 pixels) Controls and Game keep the game's 18-pixel step; Graphics, with
  eleven entries, uses 12 and shows nine at a time: it moves on with the cursor, and a thin bar in the right margin says where it is. Label left, value right, the inactive value shaded as the game does it.
- **One software rasteriser.** The module draws into its own RGBA buffer at a whole-number scale; the presenter
  uploads it as a second SDL texture after the game's (later a last Vulkan pass). A test can therefore draw the page
  without a window and compare the buffer with a stored picture made with a test font of our own, and the headless
  runs never touch it.
- **While a new page is shown** the game is not frozen from outside (stopping the passes would stop the sound sequencer
  on held notes): its step waits for an answer, and music and the backdrop go on. The 2.0 timer keeps running (SAVE-Q4:
  it runs in the START menu).
- **Input on a new page:** Up and Down move, Left and Right change a value, Cross (and the left mouse button, CTL-Q5)
  changes it or opens a sub-page, L2 and R2 turn the page, Triangle or Start leaves; the mouse may point and click.
- **Sounds.** The pages use the game's three cues through the call the game's page makes (`Sound_queue_command` with
  0x81 and 0x82; 0x83 comes from the game's own step), made on the game's thread from the pad hook. Silent pages beside
  a sounding one would not match. The sound queue is then the only game state a new page writes, and only on a press.

### The `Save` entry of the START menu

Settled (user, 2026-12-21): "Save and options will be in the in game menu so there isn't a need for separate buttons to
be mapped". `Save` is chosen with the cursor like the others and is there only while Save anywhere is on. This replaces
the prompt line of SAVE-Q6. The place is between `Options` and `Close`: `Close` has to stay last, because Triangle and
Start answer with the last entry.

| | How | Look and cursor | Game memory | Window | Size |
|---|---|---|---|---|---|
| **T1. A longer text for the game's text engine** (recommended) | PC code copies the game's text at run time, adds the line and starts window 0 with the copy | the game's own in every point: font, cursor, repeat, sounds, help text | none for the text if it lies in a PC-only address window (below); the window records then hold other addresses and one more entry, only while the option is on | grows by the engine itself from 6 to 7 lines: y 80 to 164, still above the help text at y 188 | 1 to 1.5 days |
| **T2. PC code draws the menu** | the overlay covers the game's window and draws all seven lines, with its own cursor and help text | a copy of the game's; the engine does not know the line, so its own cursor must be hidden and every direction and answer handled by PC code | none | drawn by the overlay, same size as T1 | 2 to 2.5 days |

T2 cannot draw just the one line: Down from `Options` goes to `Close` in the game's text, so the whole list would have
to be ours. T1 lets the engine do what it already does.

**T1 in detail:**

- **The text.** Built each time the menu's top level opens, from the text in game memory, so no game text is stored in
  the repository. It is a table of its own: entry 0 the menu, entries 1 to 7 the help texts. That form is needed, not
  a nicety: with the plain form the seventh cursor place would take its help from table entry 0xE3, which is an
  unrelated text, and `Save` would show the help of `Close`. Changed in the copy: the line count 6 to 7, the new line,
  the neighbours in the choice commands (Up from the first entry, Down from the new one, `Close`), one more target in
  `0x97`, and the `0xD6` index. About 500 bytes.
- **Where it lies.** The engine follows PS1 addresses and writes its cursor glyph into the text, so the copy must be
  writable and reachable by `PS1_P`. Recommended: a small PC-only window past the RAM mirrors that `ps1_to_host`
  accepts (the constant in `include/memmap.h`, tested after the existing ranges, so no present address changes). The
  other place, the text area `START_TEXT`, is shared with other data and would need proof that nothing is lost.
- **The answers.** The new list answers 5 for `Save` and 6 for `Close`; `Start_select_main_step` knows 5 as close and
  ignores 6. One `PC_HOOK` line before it reads the answer notes a chosen `Save` and passes `Close` on as 5. Both then
  close the menu by the game's own screen 8; after a `Save` the PC layer sets the save request
  (`Game_work +0x81` = 2) once play is back ([save-timer.md](save-timer.md), "Where the Save entry appears"). A second
  `PC_HOOK` line, after the text start in `Start_open_menu_screen`, starts the longer text instead.
- **Where saving is refused** (SAVE-Q7) the line is darker (the shade command `0xB0` in the copy), its help text is the
  reason, and the pad layer drops Cross while the cursor is on it. The reason is worked out when the menu opens; the
  world does not run behind it.
- **Option off:** neither hook does anything; the game starts its own text, with six entries and the original window.
- **Not checked:** whether the taller window touches the status strip or another picture of the menu (a frame of it, in
  the build task).

### The option table

One file, `src/pc/features/options/option_table.c`, holds the whole list in menu order; its header `option_table.h` gives
every feature a named index. The list is static (a table of rows, not calls at start-up), so the order is the
menu's order, a self-test can walk it before anything runs, and no feature can exist outside it.

| Field | Meaning |
|---|---|
| `key` | the one name of the option: its key in the config file and on the command line, e.g. `game.run_and_shoot` (lower case, `page.name`) |
| `page` | Controls, Graphics or Game |
| `label`, `help` | the text as shown, and the explanation line under the page (may be empty) |
| `kind` | toggle (Off / On), choice (a list of value texts), range (low, high, step; shown as a bar and a number) or action (opens a sub-page, e.g. the bindings) |
| `values` | for a choice: per value its config name (`fsr1`) and its text as shown (`FSR 1`); a toggle's names are `off` and `on` |
| `fallback`, `player` | The row's default follows the user's answer where there is one and otherwise matches `off`. The table in `option_table.c` gives separate player defaults (the user, 2026-12-24 and 2026-12-25): the rows marked `PLAYER_ON`, `Drops last longer`, and `Auto` for Button pictures (△○×□ in a developer run). |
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
- **Player defaults** include Control scheme 2.0, Fix flicker and all Game toggles (`Run and shoot`, `Fast loading`, `Save anywhere`,
  `Pause in background`, `Skip cutscenes`, `Mash through text` and `Drops last longer`), plus `Auto` for `Button pictures`.
  In developer runs `pc_option_default` uses the original controls and turns those Game toggles off (it decides, in one place).
  Until the player chooses, the settings file has no key of them; a choice, 1.0's way too, is written and holds.
- **`Fix flicker` is on for a player with either renderer until they set it** (the user, 2026-12-25; m7-padcross20a), and a
  saved Off stays Off. It can be used with both (m7-flickfix1). In a developer run it is the one feature row whose default
  follows another row (GPU-Q3): until set it reads On once High resolution is in force and Off with Original
  (`pc_option_default`); a value that was set holds with both.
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
  Developer runs do not read the player's file; they start from the listed defaults, the on-by-default rows above and `Button pictures` from their `off` value (`Fix flicker` follows the renderer), unless `--option` says otherwise.
  With those, every feature reads as its `off` value (`Fix flicker` too, since `Renderer` is Original), which keeps the
  release replay on 1.0 behaviour now that the separate "1.0 mode" switch is dropped. `--option` is each feature's
  test handle.
- **Self-tests** (no disc): keys unique and well formed; every `fallback` and `off` value valid; **every row's default
  equals the one listed in the tables below** (the test holds its own copy of the list with a player's and a developer run's default of
  every row, so changing a default means changing both); with a developer run's defaults in force every feature row reads as its `off` value; in a developer run `Fix flicker` reads On with
  `graphics.renderer` at High resolution and Off with Original while nobody set it, for a player On with both, and as set with both once it is; `controls.button_pictures` takes all four values, `auto` included; every label, value and reason fits the
  page's width in the game's font widths; a lint over every text a player can see (labels, values, help, reasons, the
  prompt line) that refuses the brand words Sony, PlayStation, Microsoft, Xbox, Nintendo and Switch and the name
  `mml2`; the INI round trip of every row; `--option` for every row.

### The pages, with every entry's text as shown

The screen's name as shown is the game's own, `Options`. Page names as shown: `General`, `Controls`, `Graphics`, `Game`.

**General** is the game's page as it is: `Turn`, `Free Look`, `Sound`, `Map`, `Lock-On`, `Close`. These five settings
have no row in the option table, no config key and no `--option`: they live in `Game_work` and in the save, as in 1.0.
The other three pages come from the table.

 "Key" is the row's key. "Default" is the row's own
default: off (the 1.0 behaviour) unless a user answer, named in the cell, says otherwise. Each row was checked against
parts 5a and 5b of the user's answers: FLICKER-Q1 turns Fix flicker on with either renderer; on 2026-12-24 the user added the ones marked **bold** below, which `Pause in background` joined
(plus `Button pictures` = `Auto`; a player's default; a developer run has the other value).

**Controls**

| Text as shown | Values as shown | Default | Key | Applies | Greyed out when (reason shown) |
|---|---|---|---|---|---|
| `Control scheme` | `1.0 (original)` / `2.0 (mouse and stick aim)` | **`2.0 (mouse and stick aim)`** | `controls.scheme` | on close | |
| `Mouse sensitivity` | bar, 1 to 10 | 5 | `controls.mouse_sensitivity` | now | scheme is 1.0: `Needs control scheme 2.0` |
| `Stick sensitivity` | bar, 1 to 10 | 5 | `controls.stick_sensitivity` | now | scheme is 1.0: `Needs control scheme 2.0` |
| `Invert right stick` | `Off` / `On` | `Off` | `controls.invert_stick` | now | scheme is 1.0: `Needs control scheme 2.0` |
| `Crosshair` | `Off` / `On` | **`On`** | `controls.crosshair` | now | scheme is 1.0: `Needs control scheme 2.0` (and it reads On: 1.0 has no mark to hide) |
| `Crosshair color` | white / red / orange / yellow / green / cyan / blue / pink | white | `controls.crosshair_color` | now | scheme is 1.0: `Needs control scheme 2.0`; Crosshair is off: `Crosshair is off` |
| `Crosshair size` | 1..10 | 4 | `controls.crosshair_size` | now | scheme is 1.0: `Needs control scheme 2.0`; Crosshair is off: `Crosshair is off` |
| `Crosshair opacity` | 10 / 20 / 30 / 40 / 50 / 60 / 70 / 80 / 90 / 100 | 100 | `controls.crosshair_opacity` | now | scheme is 1.0: `Needs control scheme 2.0`; Crosshair is off: `Crosshair is off` |
| `Button pictures` | `△○×□` / `YBAX` / `XABY` / `Auto`; help line for `Auto`: `Shows what is on your controller or keyboard. Works at once.` | `Auto` (first `△○×□`; the user, 2026-12-24) | `controls.button_pictures` | now | |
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
chosen layout back. The crosshair is part of scheme 2.0 (CTL-Q1); the row `Crosshair` only shows or hides its mark (the user, 2026-12-29), and aim, shots and lock-on never read it.
The page has ten rows for nine lines, so it scrolls and has the position bar.
The game's own layout, pitch swap and lock-on settings stay on the `General` page, untouched.

**Graphics**

| Text as shown | Values as shown | Default | Key | Applies | Greyed out when (reason shown) |
|---|---|---|---|---|---|
| `Display` | `Windowed` / `Full screen` | `Windowed` (1.0's) | `[game] fullscreen` (existing) | now | |
| `Renderer` | `Original` / `High resolution` | `Original` | `graphics.renderer` | restart | the value High resolution, when it did not start: `This system has no supported graphics device`; after a crash at the start: `It stopped the game at its last start. Choose it again to retry.`; lost in play: `The graphics device stopped. Original is used until a restart.`; the row, in a build without it: `Not included in this build` |
| `Resolution` | `Original (320x240)` / `2x (640x480)` / `3x (960x720)` / `4x (1280x960)` / `6x (1920x1440)` / `8x (2560x1920)` / `Display` (follows the window; its help says the scale in force) | `Original (320x240)` | `graphics.resolution` | now | High resolution is not running: `Needs the High resolution renderer` |
| `Smooth edges` | `Off` / `On` | `Off` | `graphics.smooth_edges` | now | renderer is Original: `Needs the High resolution renderer`; above 4 times: `Only up to 4 times the original resolution`. Its help, where nothing comes of it: `Not enough graphics memory for this at the present resolution.`; `This window can only show the original size.` |
| `Upscaler` | `Off` / `FSR 1` / `FSR 2.3` / `FSR 3.1` | `Off` | `graphics.upscaler` | now | FSR 1 can report `Not supported by this graphics device`. For 2.3 and 3.1 the second line gives the reason once when shared. Possible reasons are `Not included in this build` (also without Vulkan), `Needs the High resolution renderer`, `Not supported by this graphics card` and `Needs depth and motion data`; since fsrlive20a also `Works at 30 FPS` (while `Frame rate` is 60) and `Stopped on this graphics card` (it failed while playing; another Resolution, Quality or window size tries again). The first line keeps the selected value's help. |
| `Upscaler quality` | `Native` / `Quality` / `Balanced` / `Performance` / `Ultra performance` | `Native` | `graphics.upscaler_quality` | now | Off gives `Needs an upscaler` and FSR 1 gives `Needs FSR 2.3 or 3.1`. The help of a value names both sizes: `Draws 640x480 for 1280x960. Works at once.` |
| `Frame rate` | `30 FPS (original)` / `60 FPS`; help line: `Smoother motion at 60. Game logic stays at 30. Works at once.` | `30 FPS (original)` | `graphics.frame_rate` | now | renderer is Original: `Needs the High resolution renderer`; the value 60 while Upscaler is FSR 2.3 or 3.1: `FSR 2.3 and 3.1 work at 30 FPS`. Neither row ever changes the other |
| `Fix flicker` | `Off` / `On` | **`On`** with both renderers until set (the user, 2026-12-25); a developer run's follows the renderer until set: Original `Off`, High resolution `On` (GPU-Q3) | `graphics.fix_flicker` | now | |
| `Steady models` | `Off` / `On`; help line: `Less wobble at 2x or higher or with Smooth edges. Works at once.` | `Off` | `graphics.steady_models` | now | renderer is Original: `Needs the High resolution renderer`; the value On, while the scene is drawn at the original size (Resolution is Original and Smooth edges is off): `Needs a resolution above the original` (m7-steady20a; `steady-models.md`). Its help in a window without the larger picture: `This window can only show the original size.` |
| `Scaling` | `4:3` / `Whole multiples` / `Stretch` | `4:3` (1.0's) | `[display] fit` (existing) | now | |
| `Filter` | `Sharp` / `Smooth` | `Sharp` (1.0's) | `[display] filter` (existing) | now | |

`FSR` is the upscaler's own published name, kept as the README has it; DLSS has no row (GPU-Q4). `Display`, `Scaling`
and `Filter` are in the launcher too, on the same config keys (user, 2026-12-21: "yes to both"); volume and the memory
cards stay in the launcher only. The resolution list is a static `const` table of the seven fixed choices above
(`src/pc/features/options/option_table.c:34-37, 98-99`, read by `src/pc/features/options/options_menu.c:86-89, 283-290`);
window dimensions change only the scale that `Display` selects (`pc_render_scale_window`, `src/pc/features/render_scale.c:102-109`).

**Game**

| Text as shown | Values as shown | Default | Key | Applies | Greyed out when (reason shown) |
|---|---|---|---|---|---|
| `Run and shoot` | `Off` / `On` | **`On`** | `game.run_and_shoot` | on close | |
| `Fast loading` | `Off` / `On` | **`On`** | `game.fast_loading` | next load | |
| `Save anywhere` | `Off` / `On` | **`On`** | `game.save_anywhere` | on close | |
| `Skip cutscenes` | `Off` / `On`; help line: `Start skips opening. Otherwise, Start + hold OK 3s. Works at once.` | **`On`** | `game.skip_cutscenes` | now | |
| `Mash through text` | `Off` / `On` | **`On`** | `game.mash_text` | now | |
| `Drops last longer` | `Off` / `On`; help line: `Drops can last twice as long after landing. Works at once.` | **`On`** | `game.long_drops` | now | |
| `Pause in background` | `Off` / `On` | **`On`** | `game.pause_background` | now | |

`Run and shoot` is on the Game page because the user's list puts it under Game Options ([controls.md](controls.md) had
it under Controls); it works in both control schemes (CTL-Q3). The play time is no row of the page (the user, 2026-12-29: the game's menus show its own time): it is always counted and kept in the 2.0 save (SAVE-Q1), nothing of it is shown in START nor in the save and load lists, and the key `game.play_timer` (on for players; config file and `--option` only, `not on screen` in `--list-options`) shows or hides its one line on the ending's clear-time screen. While `Save anywhere` is on, the START menu has the entry `Save`,
greyed with its reason where saving is refused (SAVE-Q7).
`Drops last longer` (the user, 2026-12-24) is, like every other row of this page, on for a player who has not chosen (`--play`, the
launcher, no arguments) and off in a developer run, so that a developer run stays the unchanged game: the row's `player` cell in
`option_table.c` says so, and `--list-options` prints a player's default. Switched while a drop lies, it counts for each step that drop
has not yet reached (its second wait, its blink): [pc-port.md](../pc-port/extern-object-bounds-and-decl-vs-decl-alias-hazards-m7-pcbounds1-r1-m7-pcbounds1fix-r1.md), "Drops last longer".

## Recommendation

S1 with D3, T1 and the one static table: the game's Options screen, reached as today from the title and the START menu, with
its own page first and three new pages behind L2 and R2, drawn by the overlay layer in the game's font and windows, and
`src/pc/features/options/option_table.c` behind the pages, the config file and `--option`. The player sees one screen with all
settings, as the user asked. The game's settings keep working and saving as in 1.0 because the game's own code still
does it, which S2 would have to prove setting by setting. The text module is needed anyway by the skip prompt and the
timer. `Save` joins the START menu as a seventh line of the game's own text, so it looks and moves like the other six.

### Build order (each task at most a day; the PS1 build is untouched, `make check` stays byte-identical)

| # | Task | Files | Tests |
|---|---|---|---|
| 1 | **The table.** The row type, the three new pages, `pc_option()`, pending values and their moments, the first rows as placeholders (`game.fast_loading` wired to nothing yet) | new `src/pc/features/option_table.c`, `option_table.h`; the PC build list | `tests/test_option_table.py` over a small test program: the self-tests above (keys, the listed default of every row, `Fix flicker` under both renderers, widths by a stub width table, the brand-word lint) |
| 2 | **Config and command line.** The `[options]` section through `user_config.c`'s field table; `--option KEY=VALUE`, `--list-options`; developer runs start from the listed defaults | `src/pc/game/user_config.c`, `user_config.h`, `src/pc/game/pc_main.c`, `docs/playing.md`, `docs/commands.md` | INI round trip per row (`controls.button_pictures = auto` among them) and the bad-value warning (extend the existing user-config tests); usage errors; `--list-options` output against the table |
| 3 | **The overlay text module.** The software rasteriser (cells from a font source, width table, whole-number scale, the three windows in the game's style), the character map, own glyphs for missing characters; the second texture in the presenter | new `src/pc/features/overlay_text.c`, `overlay.c`; `src/pc/sdl/video.c` | a picture test with a test font of our own (no disc); a disc test in MJS that every character of the table's texts has a cell or an own glyph, and that the three windows lie on the game's own (place, size and colours, read from a frame of the game's page at test time, no picture stored) |
| 4 | **The page model.** Pure logic, no drawing: the page order with `General` first, L2 and R2, cursor, value change, greyed rows and the reason, sub-pages, the apply moments; draws through task 3 | new `src/pc/features/options_menu.c` | a table-driven test: a list of presses in, the expected cursor, values and `changed()` calls out; a picture test of each page with the test font |
| 5 | **Joining the game's screen.** Recognise the open screen on both menus; the page name and the L2 and R2 pictures in the heading; the buttons that pass and those held back; the cues; the config written on leaving | new `src/pc/features/options_screen.c`; `src/pc/runtime/pad.c` or the `pads_update` handler; no game C (the state is read from `Game_work`, `Start_menu_step` and the title task's record) | scripted-pad runs in MJS (`--press-file`), each on the title and in the START menu: (1) R2, change a toggle, leave: the config file holds the new value and `Game_work` equals that of a run that only waited on `General` for as long; (2) **the 1.0 settings:** each of the five changed both ways on `General`, before and after a visit to a new page: same bytes, button masks and save image as with the overlay off; (3) START menu: L1 and R1 from every page reach the same sub-screen as in 1.0; (4) L2 and R2 alone leave the game's page unchanged |
| 6 | **The first real option, end to end:** `Fast loading` (the existing `--cd-timing off`), applied at the next load | `src/pc/features/fast_loading.c`, `option_table.c` | `--option game.fast_loading=on` gives the pass counts of `--cd-timing off` on one stage load; off gives today's |
| 7 | **The `Save` entry** (T1), built with the save-anywhere feature, not before it: the PC-only text window, the text builder, the two hooks, the refused state | new `src/pc/features/start_menu_save.c`; `src/pc/runtime/ps1ram.c`, `include/memmap.h`; one `PC_HOOK` line each in `Start_open_menu_screen` (`src/main/collide_moji_hud.c`) and `Start_select_main_step` (`src/main/start_menu.c`) | a builder test on a made-up menu text (no disc); scripted-pad runs in MJS: option off, state equal to a build without the feature at every pass; option on, each of the seven entries, Triangle, Start and Select reach the right screen, every entry shows its own help, a refused `Save` does nothing, a frame shows the taller window clear of its neighbours; `make check` |

About 5 to 6 coder-days for tasks 1 to 6, and 1 to 1.5 for task 7. **When other features can plug in:** after task 2 a
feature adds its rows and reads `pc_option()`, and is testable by `--option` with no menu at all; after task 5 its rows
appear in the menu by being in the table. Suggested order of the features on top: fast loading (task 6), mash through
text, the play timer (needs task 3), skip cutscenes (task 3, and task 5's holding back of buttons), save anywhere (with
task 7), the control scheme and bindings sub-page, button pictures (its test feeds `Auto` a faked pad type: one of each
family, an unknown one, none, two pads used in turn, and a keyboard press), then the renderer rows as that work lands;
a Graphics row whose feature is not built yet is in the table from the start, hidden for players (`pc_option_shown` in `option_table.c:190`) and greyed with `Not included in this build` in developer runs.

## Open questions

None for the user. OPT-Q1 (one Options screen on both menus), OPT-Q2 (the game's font and window style), OPT-Q4
(`Display`, `Scaling` and `Filter` here and in the launcher) and OPT-Q5 (`Save` is an entry of the START menu; no
button of its own) were answered on 2026-12-21; OPT-Q3 (`Fix flicker`) is settled by FLICKER-Q1.

Gaps left for the build tasks: whether the heading
window has room for the longest page name with both pictures (it has, split around `Options`: m7-optmenu20a), and which characters the font lacks (built in `src/pc/features/overlay/`); the renderer applies on restart (`PC_OPTION_RESTART`, `option_table.c:94`).
