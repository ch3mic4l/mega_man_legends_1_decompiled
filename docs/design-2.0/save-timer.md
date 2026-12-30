# 2.0 design study 4/4: save anywhere and the timer

Study only: options and a recommendation, no code. Read at `mml1-2.0` `66867ba51a` (the line numbers below are that
tree's). Feature definitions and the user's fixed answers: [README](README.md); the skip study's decisions that this
one builds on: [cutscene-skip.md](cutscene-skip.md), "Decided".

## Summary

1. **A 1.0 save already holds where the player stood** (stage, area, position, facing) and the load already rebuilds
   the area and puts the player there. It holds no room state: enemies, doors and scripts are rebuilt from the
   scenario flags. So "load at the area's entrance" needs no new loader: a 2.0 save is the game's own save image with
   the ten position bytes replaced by the entrance the player last came through (option A, recommended).
2. **The Save entry**, an ordinary line of the START menu while save anywhere is on (user, 2026-12-21), opens
   the card handler used by SUPPORT. The PC layer rechecks the START gate after the menu closes. It also checks boss fights and locked rooms
   against the refusal list.
3. **2.0 keeps its own card file** beside the 1.0 one, in the same card format. The 2.0-only data (the timer, a version)
   goes in the 256 bytes of each save block that the game never reads or writes. The 1.0 card is opened read-only, to
   import; nothing is ever written to it.
4. **The 2.0 timer** is a real-time clock kept by the PC layer, outside game memory, stored in the 2.0 save. It is drawn
   over the picture of the START menu (bottom right), shown beside the selected slot in the load menu, and counts through the whole
   ending: it stops when the game's last screen, the clear-time screen of the epilogue, comes up. The game's own clear
   time (taken earlier, when the ending's first scene starts) is left as it is.
5. **The game already has an end screen with a clear time** (its own 30-a-second counter), in the epilogue. The
   recommendation is to add the 2.0 time to that screen rather than build a new one. About 19 to 25 coder-days in all,
   after the 1.0 tag; no PS1 byte changes.

## How it works today

"C" = read in the decompiled C; "doc" = taken from a project document; "not checked" = stated as a gap.

### The save record

| Claim | Where | Read as |
|---|---|---|
| A save is one file of one card block (0x2000 bytes), named `BASLUS-00603-DASH00` to `DASH04`: five slots a card. The game writes 0x1F00 bytes of it and reads 0x1F00 back, so **the last 0x100 bytes of the block are never written or read by the game**. | `src/main/game_80064060.c:1484`, `:1525`; `:510` (blocks = (n + 0x1FFF) >> 13); `docs/pc-card.md`, "T7 r2" (file names, sizes) | C + doc |
| The slot list of the save and load screens reads only the first 0x180 bytes of each file (the header, the place label, the play-time glyphs). | `:1165`; `:991` to `:1004` | C |
| The image is built by `Save_image_build` in the buffer `Cd_sector_ring`: the card header and title, the stage, the eight play-time glyphs (`hh:mm:ss`) at +0x101, 56 single fields of `Game_work` and the player record, and seven block copies. | `:627` to `:705` | C |
| What the fields are, as far as named: the play-time counter (`Game_work +0xC` to image +0x180), the clear-time snapshot and clear count (+0x14, +0x18), the stage and area bytes (+0x50, +0x51 to image +0x194, +0x195), the pending chapter, **the player's position (8 bytes of record +0x14 to image +0x1C0) and facing (+0x56 to +0x1C8)**, life (+0x6E), buster parts and the player's last 0x100 bytes, the scenario flags (`Sce_flag`, 0x100 bytes), two tables of 0xE00 and 0xA00 bytes (stage choices and map visits by their init functions' names; not read further) and 0xF0 bytes of `Game_work +0x84`. | `:641` to `:704`; `include/plwork.h:45`; `src/main/game_800155A4.c:304` (life) | C; several fields unnamed |
| Building the image has a side effect: `Stage_idx_save_choices` stores the current stage's record choices into the persistent table first. The same call is made on every stage change. | `:640`; `src/main/game_800155A4.c:368`; `docs/pc-card.md`, "T7 r2" | C + doc |
| `Save_image_seal` then draws 12 random numbers as seeds and stores checksums over six blocks; `Save_image_check` verifies them after a load. A save therefore advances the game's random-number state. | `:713` to `:775`, `:851` | C |
| **What is not in the save:** the actors of the room (enemies, pick-ups, doors, their state machines), projectiles and effects, the camera, the scene record, the text windows, sound and disc state, and every `Game_work` field not listed above. | follows from the packer's field list | C |

### The load

| Claim | Where | Read as |
|---|---|---|
| After the card screen has read and checked the image, the game restarts its main state machine with the restore bit (`Game_work +0x82` bit 0). `Game_init_state` resets the actor pools and calls `Game_restore_saved_work`, then re-initialises the player, flags, stage choices, map visits and score records "in restore mode". | `src/main/game_800155A4.c:135` to `:168` | C |
| `Game_restore_saved_work` copies the saved fields back and **fills the stage request record** (`D_800C3558`, 0x1A bytes: position x, y, z at +8, facing at +0x12, stage at +0x16, entry at +0x17): position and facing from the saved player values, stage and area from the saved bytes, kind byte 2. | `src/main/game_80064060.c:793` to `:846`; record type `src/main/game_800155A4.c:28` to `:39` | C |
| The same record is what every door and scene fills to send the player somewhere. `Game_entry_state` / `Game_spawn_state` consume it: `Player_place_at_spawn`, then the stage's own area set-up (`Stage_enter_selected_area`). So **a load is an ordinary area entry at the saved position**; the area's contents come from the flags. | `src/main/game_800155A4.c:175` to `:227`, `:451`; three callers of `Player_place_at_spawn` (`:196`, `:216`, `:297`) | C |
| The two timer request bytes (`Game_work +0x64`, `+0x65`) are cleared on load, and two counters (+0x66, +0x67) are zeroed when out of range. | `src/main/game_80064060.c:827` to `:834` | C |

### When the game lets you save, and the START menu

| Claim | Where | Read as |
|---|---|---|
| The save screen is main state 6 (`Game_save_state`: the card screen in mode 1, then back to play). The play state enters it when the request byte `Game_work +0x81` is 2, after the frame's step; value 1 opens the SUPPORT screen. | `src/main/game_800155A4.c:660`, `:323` to `:330` | C |
| No retail writer of request 2 was confirmed. Data opens the card handler inside SUPPORT. | [T9p](../pc-card-t9.md), `src/ovl/support/support_screen.c:2010-2025` | C + doc |
| The START menu (main state 4) opens on Start only when: no scene is active (`Scene_work` byte 0), no fade runs, no text-window flag of the mask `0x0F000000` is set, the player's life is not negative, the player's flag byte +0xBD is 0 and the player's kind is 1. | `src/main/game_800155A4.c:304` to `:308` | C |
| The menu itself is a text-engine screen: `Start_menu_text` opened in window 0 and a table of step routines `D_8008DBB0`. Its items and its cursor list were read later: [options-menu.md](options-menu.md), "The START menu". | `src/main/game_800485E4.c:10237` to `:10262` | C |
| State 6 advances the world even on exit. START Save instead holds play, runs only the card handler in the main task, then stops the windows and effects before returning to play. | `src/main/game_states.c:650-662`, `src/pc/features/start_menu_save.c` (`pc_hook_save_modal`) | C |
| How to tell a boss fight or a locked room from ordinary play: **no single flag was found** in this study. | | gap |

### The card on PC

| Claim | Where | Read as |
|---|---|---|
| A card is one raw 131,072-byte `.mcd` file, held in memory while the game runs and written back when a card call changed it; the BIOS card calls are served by the PC layer (`src/pc/card/`, `src/pc/psyq/libcard.c`). | `docs/pc-card.md`, "T4: host side" | doc |
| The player's card 1 is `$XDG_DATA_HOME/mml-pc/card1.mcd` (or under `~/.local/share`); card 2 is absent unless enabled; paths can be set in the launcher or by `--card1` / `--card2`; `--card1-scratch` never writes the file. | `docs/playing.md:99` to `:104`, `:139` to `:141` | doc |

### Play time and the ending

| Claim | Where | Read as |
|---|---|---|
| The game's play time is a counter in `Game_work +0xC`, plus one per pass of the main game task **in every state**: play, the START menu, the save screen, the maps, loading waits. It is clamped just under 100 hours and shown as `hh:mm:ss` at 30 to the second. | `src/main/game_800155A4.c:106` to `:118`, `:895` to `:904`; `src/main/game_80064060.c:1621` | C |
| It is a pass counter, not a clock: a pass that takes longer than two fields still counts one. It does not run on the title screen (another task). | same | C |
| The save and load screens already show each slot's play time: the eight glyphs saved at image +0x101 are copied to the slot's display buffer. | `src/main/game_80064060.c:1592` to `:1610`; `docs/naming/main-80040000.md` row `Play_time_glyphs` | C + doc |
| **The game already takes a clear time.** When the ending's departure scene starts (stage 0x1B), the play-time counter is copied to `Game_work +0x14`, the clear count goes up, and a byte is set when the time is at most 3 hours (0x4F19F passes) or a mode byte is 2. | `src/ovl/st1b/flutter_story_scenes.c:1281` to `:1288` | C |
| **The game already shows it.** In the epilogue (stage 0x15) a timed step calls `Moji_format_clear_time` (the snapshot as `hh:mm:ss`) and opens a text in window 0; it stays at least 300 passes and ends at 1,500 passes or on Start. | `src/ovl/st15/text.c:414` to `:438`; `src/main/game_80064060.c:1653` | C; the text itself was not decoded and the screen was not seen running |
| **That screen is the last thing the ending shows.** The timed step is the last cue (0x0B) of the epilogue's scene script; after its 300 passes it waits for 1,500 passes or Start, starts fade 0xB and, when the fade is done, advances the scene controller's state and stops all text. The controller `St15_step_epilogue_exit` then (state 5, fade done) cancels the disc stream, gives the player record back, resets the camera and hands the task to the title screen: `Thread_request_reopen(Title_run_task)`. Nothing is shown between the clear-time screen and the title. | `src/ovl/st15/text.c:436` to `:447` (the step's end), `:527` to `:541` (the exit; the title hand-over is `:540`); `docs/naming/st15.md` row `St15_step_timed_epilogue_transitions` (the cue) | C + doc |
| So the game's snapshot is taken at the **start** of the ending (the departure scene, stage 0x1B), and the departure scene, whatever lies between the two stages, and the epilogue up to its clear-time screen all run after it. How long that is was **not measured**, and whether the game offers a save between the two was **not checked**. | the rows above | C; length and save: gap |

## Options

For all of them: 2.0 code in `src/pc/`, reached through `PC_HOOK()` sites that exist only on `mml1-2.0`; a hook does
nothing unless its option is on. PS1-side effect: none in every option (a `PC_HOOK` compiles to nothing in the PS1
build; `make check` proves it). There is no 1.0 mode (user, 2026-12-20): each option is switched off by itself, and 2.0 uses
its own cards even with all of them off (SAVE-Q1).

### Where a load resumes

#### A. The entrance, through the game's own loader (recommended)

- **The player sees:** Save in the START menu opens the usual save screen. A later load starts at the door (or scene
  exit) through which they last entered that area, facing as they did then, with the life, items, zenny and flags they
  had when saving. Enemies and pick-ups of the area are as on any entry.
- **How:** (1) *Remember the entrance.* One hook in `Player_place_at_spawn` (the one function all three area-entry paths
  call) copies the stage request record, 0x1A bytes, into PC-side memory: "the entrance". (2) *Save.* One hook between
  `Save_image_build` and `Save_image_seal` (`game_80064060.c:1481`) replaces, in the built image, the 8 position bytes at
  +0x1C0 and the facing at +0x1C8 with the entrance's. Stage and area bytes are already right (the entry set them). The
  game then seals and writes the image as always. (3) *Load.* Nothing new: the game's loader places the player at the
  position in the image, which is now the entrance.
- **Why this is safe, and its limit:** after such a load the game is in a state made of two things 1.0 does all the
  time: an area entry through a real door, and a load (everything outside the save is reset). What is new is their
  combination *at this place and moment*: state that is not saved, survives a door, and is live when the player saves.
  In 1.0 that state is only ever lost at a save point, where it is at rest. Candidates: a timed mission in progress, a
  boss room entered and sealed, a carried object, the special player modes. Those moments are refused (below), and the
  test looks for the rest.
- **Touches:** `src/main/game_800155A4.c` and `src/main/game_80064060.c` (one hook each), `src/pc/` (the entrance copy,
  the patch). Subsystems: save packer (output only), stage request. **At a save point**, with the option on or off, the image
  is not patched: the save keeps the exact spot, as in 1.0 (SAVE-Q8). Only a save from the START menu gets the entrance
  (`pc_hook_save_pack` in `src/pc/features/start_menu_save.c`).
- **Size:** 2 to 3 coder-days without the menu entry, the refusal list and the tests (separate items below).
  **Risk:** low for the mechanism, medium for the refusal list.

#### B. The exact spot, room rebuilt (what the format does if nothing is patched)

- **The player sees:** a load puts them where they stood, in a freshly built room.
- **How:** A without step 2. It is nearly free, because 1.0's loader already works this way at a save point.
- **Why it is riskier:** only the player comes back. The room is rebuilt from flags, so the player can reappear in the
  air, inside a trigger they had already passed, behind a door that has closed again, or among enemies that have
  respawned at their start positions. Each of those is a state no 1.0 player can reach, and some are softlocks.
  **Not recommended**; the user's answer (Q5) already chose the entrance.

#### C. Entrance kept beside the image, applied at load by a hook

- The image keeps the exact position; the entrance goes into the 2.0 extension; a hook after `Game_restore_saved_work`
  overwrites the request record. Same result for the player as A, one more hook, and the save is no longer safe by
  itself: read without the hook (an old build, or 1.0) it behaves as B. Its one advantage: the exact position stays
  recorded for a later exact-spot feature. **Size:** as A plus 1 day. Not recommended.

#### D. A whole-machine snapshot (a save state)

- **The player sees:** the exact moment back, enemies and all.
- **How:** write the 2 MiB of game memory and the PC layer's hardware models (video memory, sound, CD, timers) to a file.
- **Why not now:** a snapshot holds code addresses of the loaded overlays and the models' internals, so it only loads
  in the build that wrote it, and a port update orphans every save. It is megabytes per save, and it is game memory:
  fine on the player's own disk, never to be shipped or committed (`docs/legal.md`). **Size:** 10+ coder-days and a
  compatibility burden. This is the "exact spot may follow later" of answer Q5; not part of this recommendation.

### Where the Save entry appears

The user's list says the main menu; this study reads that as the START menu in play (the title menu has no game to
save). After START closes, the main task rechecks the START conditions and the refusal list before
its first play step. A failed check drops the pending choice. On success the PC hook consumes request 2
itself. It marks the screen as state 6 for the rest of the engine but bypasses `Game_save_state`.
Like SUPPORT and the map it holds player input and skips world dispatch. Each pass runs
`Card_screen_step(1)` and yields to the ordinary pad, audio, CD, window and effect loop.
The card screen keys off voices 16, 22 and 23 after START closes. As on the map,
every exit resumes the held action sounds, stops all windows and effects and releases the player. The card contains the current
stage choices. Live choices, counters, play time and the gameplay random sequence are preserved.

- **M1. A real entry in the START menu's list** (**decided**, user, 2026-12-21: "Save and options will be in the in game
  menu so there isn't a need for separate buttons to be mapped"): "Save" is a line of the menu like the others, between
  `Options` and `Close`, chosen with the cursor, and greyed out with a short reason when saving is refused. How it is
  added: [options-menu.md](options-menu.md), "The `Save` entry of the START menu". **Size:** 1 to 1.5 coder-days.
- **M2. A prompt line drawn over the START menu** by the overlay layer, with a button of its own. Chosen on 2026-12-06
  (SAVE-Q6) and **superseded** by the ruling above: no prompt line and no button.
- **Option off:** no entry, the menu is exactly the original, and the PC layer never sets the request byte.

### When saving is refused

The entry is shown but greyed out, with the reason, when any of these holds:

1. **Whenever the START menu cannot open** (it is the menu's own gate, so no new test): a scene is active (cutscenes),
   a fade runs (area and stage transitions), a text box is up, the player is dead, or the player is in a special mode.
2. **A stage or area change is pending** (the request record's pending byte, or the request byte +0x81, is set).
3. **A timed event is running** (the timer request bytes `Game_work +0x64` / `+0x65`, which a load clears, or the
   on-screen timers they start).
4. **Boss fights and sealed rooms:** a list in `src/pc/` of (stage, area) pairs, each with the scenario flag that marks
   the fight as won, written from `docs/playthrough/` and checked in play. If a live signal is found when the code is
   read (a boss gauge, the doors' lock state), it replaces list rows.
   As built (`reason()` in `src/pc/features/start_menu_save.c`): refused while a battle display is up, and in these
   places from the flag that starts the fight to the flag after which Continue goes on: Downtown attack (stage 5 area 1,
   9 to 0x59), City Hall raid (6 area 2, 0x626 to 0x640), Cardon Forest woods (0xA, 0x26 to 0x604 and 0x10), 0x13 area 7
   (until 0x53), 0x14 area 4 (0x41 to 0x50), Uptown (0x19 area 0, 0x34 to 0x52), Main Gate arena (0x1A area 15, until
   0x6C). A battle display can end before the flag does: at City Hall 31 passes before, while the last machine falls.
5. **Stages with no ordinary entry:** the flight and vehicle stages, the ending and the epilogue (stages 0x18, 0x1B,
   0x15 as far as seen), until each is shown to load cleanly.

**The place in the lists** (user, 2026-12-29). The game keeps only the stage's number in a save and draws its label from a table. The opening
ruin (stage 0) has no save point in the original, and its label there is the text of an empty slot, "No data!". So the PC layer names a
used slot of stage 0 "Ocean Tower" as it is drawn: in the save list, the load list, the questions and after saving (`pc_hook_save_label` in
`src/pc/features/start_menu_save.c`). The file stays as the original writes it, so older saves show the name too. An empty slot still says
"No data!". The other stand-in labels stay, because no save can be made there: 2, 0x15 to 0x18 and 0x1E are refused above, and START
never opens in 1 and 7, the title and the attract demo. Tests: `tests/test_save_label.py` and, in the real game, `tests/save_label_game.py`.

Unknown areas default to *allowed*; the test below is what moves an area to the list.
**Size:** 3 to 4 coder-days, most of it the list. **Risk:** medium: a missed row is a softlock in a 2.0 save, which
the player's older saves and the import path limit but do not remove.

### 2.0's save files

#### F1. A second card file, same format, extension in the block's spare bytes (recommended)

- **The player sees:** 2.0 has its own saves ("card1-2.0.mcd" beside "card1.mcd", and the same for card 2). The game's
  save and load screens look and work as always. Their 1.0 card is never changed by 2.0.
- **How:** in play the card layer always attaches the 2.0 files, whatever the options say (SAVE-Q1; only a developer's
  explicit scratch card is opened as it is).
  When the game has written a save file, the card layer (`src/pc/card/`, no game hook) writes a **2.0 extension
  record** into bytes 0x1F00 to 0x1FFF of that file's block: a magic word, a format version, flags (imported; saved
  from the menu), the 2.0 timer in milliseconds, a copy of the image's four closing checksum words (so a record that
  no longer belongs to the image beside it is recognised and ignored), and a checksum of its own. The game never reads
  or writes those bytes, so nothing in game memory differs.
- **Never a 2.0 field in a 1.0 card:** the extension is written only by the 2.0 attach path, which never has a 1.0 card
  file open for writing; the 1.0 file is opened read-only, for import only, without a lock or temporary file beside it.
  Test: the 1.0 card's hash before and after a 2.0 session that saves, loads and imports.
- **Touches:** `src/pc/card/card_host.c` (paths, the read-only open), the card model's write path (the extension), the
  launcher's card page.
- **Size:** 3 to 4 coder-days with the import below. **Risk:** low. A side effect worth knowing: a 2.0 card stays a
  valid PS1 card image, and its saves are valid game saves (under A). Moving one back to 1.0 is not a supported
  feature and is not tested, but nothing breaks if a player does it.

#### F2. The same card as 1.0, 2.0 data in a file beside it

- Rejected by answer Q5: every 2.0 save would overwrite a slot of the 1.0 card, and the side file can drift from it.

#### F3. Our own save folder, shown to the game as a synthetic card

- One file per save with our own header. More slots become possible, but the card layer must then fake a directory,
  and the game's screens still show five slots a card. **Size:** 6+ coder-days. Not needed for what was asked.

#### Importing a 1.0 save

- **I1. First start:** when no 2.0 card exists, it is created as a copy of the 1.0 card (every slot). The slots carry
  no extension, so their 2.0 timer starts from the game's own play time (passes / 30) and is flagged "imported".
- **I2. Later:** an "Import 1.0 saves" entry in the options (in the game's menus, per answer Q4) lists the 1.0 card's
  slots with place and time and copies a chosen one into a chosen 2.0 slot, asking before it overwrites.
- Recommended: both. The copy is a card-level file copy; the image is not changed, so its checksums stay valid.

### The 2.0 timer

#### What it counts

- **Fixed (skip study, Q2):** the game's own counter is left alone, and the 2.0 timer counts real elapsed time.
- **Design:** a PC-side accumulator in milliseconds, fed from the monotonic clock once per pass. It is **not in game
  memory**, so it cannot change game state, with the display on or off. Test and replay runs feed it the virtual
  clock, so their results stay reproducible.
- **Runs** from New Game or restore through play, scenes, START, maps and save screens. Disc requests pause it
  from enqueue until the queue drains. Card file reads pause it independently. Neither interval counts, even when
  fast loading is enabled or the two overlap. The title intro and attract demo (`Game_work +0x82` bit 7) leave
  the timer stopped and preserve both the current time and the last saved time.
- **It does not run** on the title screen, while the port itself holds the game (a 2.0 options screen that freezes
  play, the window suspended; the monotonic clock already leaves out system sleep), or after the stop below.
- **It counts through the ending** (review carry, m7-design2save1 #2). The first draft stopped it where the game takes
  its own clear time, `Flutter_begin_ending_departure` (`src/ovl/st1b/flutter_story_scenes.c:1285`; C). That is the *start* of the
  ending: the departure scene and the epilogue would not have been counted, and neither would the difference between
  watching and skipping them. The 2.0 timer is to cover the whole playthrough, so it keeps running there. The game's
  own snapshot (`Game_work +0x14`), its clear count and its 3-hour byte are **not touched**: the game's line on the
  clear-time screen shows what it shows in 1.0.
- **It stops when the last screen comes up:** on the pass in which the epilogue's timed step calls
  `Moji_format_clear_time` and opens the clear-time text (`src/ovl/st15/text.c:423` and `:424`, in its case 2, `:414` to `:425`;
  C; `:432` is case 4, the later dismissal, and is not the stop). That screen is the last thing the ending shows (table above), so every cutscene of the ending is counted in full,
  watched or skipped, and the value on the screen stands still while the player reads it. Not counted: the time the
  player leaves that screen up (up to 1,500 passes, or until Start) and the fade to the title.
- **How the PC layer sees it:** one more hook, `PC_HOOK(clear_time_screen)`, at that call (`:424`), on `mml1-2.0` only
  like every 2.0 hook. This replaces the first draft's "no hook in the stage code": the old signal (the clear-time
  field changing) fires at the wrong moment; a field the PC layer could watch for this step instead was not looked
  for, since one inert hook line is simpler and exact. With the timer off the hook does nothing. If the end screen becomes a screen of our own (E2 below), the stop moves to the
  hand-over to the title, `Thread_request_reopen(Title_run_task)` in `St15_step_epilogue_exit` (`:540`; C), and the
  hook sits there instead; the game's clear-time screen is then counted too.
- **The stopped value** is what the end screen shows. A save made after the stop stores it. A save made during the
  ending before the stop (if the game offers one there: not checked) stores the running value, like any other save.
- **Not possible?** Nothing found says so: the timer is outside game memory and already runs through scenes, stage
  changes and the ending, pausing for loads. The open point is only the unmeasured length (table above), which
  changes no design.
- **New Game** sets it to 0. **A load** sets it to the loaded save's extension value (found by matching the loaded
  image's checksum words against the card's extension records), or, with no extension, to the game's play time. So
  time played after the last save and then lost to a game over or a quit is not counted: the same rule as the game's
  own counter (SAVE-Q3 below).

#### Where it is shown

- **On screen (option; changed by the user 2026-12-24: on by default for a player, and only in the START menu, never during play; before,
  answered Q6: off by default and during play too):** `Real time HH:MM:SS` in the bottom right, drawn by the overlay layer over
  the finished picture at display resolution (the layer the skip prompt uses; the prompt keeps its place above that strip, skip decision
  Q6). Hours simply grow past 99. Hidden on the title screen. **Size:** 1 to 2 coder-days once the overlay layer exists.
- **In the load menu (answered Q6):** while the cursor is on a slot of the load (or save) screen, the overlay shows
  that slot's 2.0 time. The slot's row keeps the game's own time, which the game draws itself.
  - **L1 (recommended):** overlay text beside or below the list: "Play time 12:34:56" for the selected slot, with
    "(imported)" after it for an imported save (SAVE-Q5). No game memory written.
    **Size:** 1 to 2 coder-days (needs the screen's cursor byte read).
  - **L2:** overwrite the slot's eight time glyphs in the game's display buffer with the 2.0 time. One time on screen
    instead of two, but it writes game memory in the card screen and cannot show 100 hours or more. Not recommended.
- **The core** (accumulator, save, load, stop, tests): 2 coder-days.

#### The end screen

The game already shows a clear time in the epilogue (see "Play time and the ending"), from its own counter.

- **E1 (recommended): add the 2.0 time to the game's own clear-time screen.** While the epilogue's clear-time step is
  up, the overlay draws one more line under the game's text: the stopped 2.0 timer, labelled so the two cannot be
  confused (for example the game's line as it is, and "Real time 12:34:56"), with "(imported)" after it when the
  playthrough began from an imported save (SAVE-Q5). Nothing is inserted into the ending, no
  game memory is written, and the screen ends as it does today. **Counting ends** when this screen comes up
  (`src/ovl/st15/text.c:424`); it is the last screen of the ending, after its last cutscene. The two times now differ
  for a second reason besides passes against seconds: the game's stops at the start of the ending, the 2.0 time at its
  end. **Size:** 1 to 2 coder-days.
- **E2: a screen of our own after the epilogue.** When the epilogue's last step ends and before the game returns to the
  title (`src/ovl/st15/text.c:540`), the PC layer holds the game and shows a full-screen card with the 2.0 time until a
  press. **Counting ends** at that hand-over, so the game's clear-time screen is counted as well (up to 50 seconds,
  less if the player presses Start). It is closer to the letter of the user's list ("a screen that shows the in game
  timer") and costs holding the game at a point the release chain passes, which needs its own test. **Size:** 2 to 3
  coder-days.
- **E3: put the 2.0 time into the game's own digits.** Writes game memory (state differs from 1.0 with the option on)
  and wraps at 100 hours. Not recommended.
- **Timer off:** the epilogue is untouched in all three.

### The tests

1. **All off:** dropped with the 1.0 mode (user, 2026-12-20; [README](README.md)): no replay of the release chain on
   every merge.
2. **Round trip at every area entry of the chain:** replay to the first playable pass after an area entry, save from
   the menu, load, and compare. Required: the rebuilt image equals the saved one outside the seeds, checksums and
   time; the player stands at the entrance; the game runs on (the START menu opens, a door works) for a fixed number
   of passes. Approved differences from the unsaved run: pass counters, random-number state, sound and camera state.
3. **Mid-area saves:** the same from later moments in an area (after a fight, with a door opened, during each kind of
   mission the chain contains), to find state that is lost. A finding becomes a refusal row or a fix.
4. **Refusals:** scripted presses at a scene, a fade, a boss room and a timed event show the entry greyed out and no
   request byte set.
5. **Cards:** the 1.0 card's hash is unchanged by 2.0 sessions; an imported slot loads; a block whose extension does not
   match its image is treated as having none; an extension survives the game rewriting the slot.
6. **Timer:** on the virtual clock, exact values after scripted runs (menu, load, skip, save and load); for the ending:
   the timer still runs after the game's snapshot is taken, stops on the pass the clear-time screen opens, and the
   game's own clear-time field, clear count and 3-hour byte equal those of a run with the timer off; game state
   identical with the display on and off.

## Recommendation

**Resume A, files F1 with import I1 + I2, the timer as designed with L1 and E1, the Save entry by M1 (decided,
2026-12-21).** Build order: the timer core and the 2.0 card first (small, and every later save
then carries a time), then A with test 2, then the refusal list with tests 3 and 4, then the displays once the overlay
layer exists. About 19 to 25 coder-days in all, after the 1.0 tag: resume 2 to 3, Save entry 1 to 1.5, refusals 3 to 4,
cards and import 3 to 4, timer core 2, three displays 3 to 6, tests beyond those counted with each item 4 to 5.

Why A: the game's save already is "a place plus the flags", and its loader already is "enter the area at that place".
Replacing the place with a real entrance keeps every load inside what the game does on its own; the 2.0 code is two
hooks and ten bytes. B is the same without the safety, C adds a hook to lose a property, D is another project.

Why F1: the game's screens, checksums and slot handling keep working untouched, the 2.0 data rides in bytes the game
ignores, and "never alter a 1.0 save" becomes a property of which file is open, which a test can prove.

What would change it: if the user wants the exact spot (they said it may follow later), D is the only sound way and it
is its own task. If the user wants more than five saves a card, F3. If the user wants one time on the end screen, not
two, E2 or E3 (SAVE-Q2).

## Decisions (user, 2026-12-06, updated 2026-12-21 and 2026-12-24)

1. **SAVE-Q1.** Always use separate 2.0 cards. Import reads the original card without changing it.
2. **SAVE-Q2.** E1 adds the labelled real time to the original clear-time screen. Stop when it opens.
3. **SAVE-Q3.** Game over or quit returns the timer to the last saved value.
4. **SAVE-Q4.** Count START menu time. Exclude disc and file loads, including fast loads.
5. **SAVE-Q5.** Start an import from the game counter and show “imported” on the slot and end screen.
6. **SAVE-Q6.** M1, an ordinary START entry when save anywhere is on, supersedes M2 (2026-12-21).
7. **SAVE-Q7.** Grey out an unavailable Save entry and explain why.
8. **SAVE-Q8.** Save points retain the exact position even with save anywhere on.
9. **2026-12-24 defaults and timer place.** `Save anywhere` (`game.save_anywhere`) and `Play timer` (`game.play_timer`)
   are **on by default for players** (off in developer runs; `src/pc/features/options/option_table.c:123-126`). The play
   time shows **in the START menu only** (and in the save and load lists, and at the end), never during normal play
   (`src/pc/features/timer_display.c:45`).
10. **2026-12-29 the timer leaves the menus.** The game's menus show its own time, so ours is shown in no menu: not in START, not in the
    save and load lists (L1 above is withdrawn). Counting, the 2.0 save's record and the import of an old save are unchanged. The ending's
    clear-time screen keeps its line `Real time` (E1). `Play timer` is no row of the Options screen; the key `game.play_timer` stays valid
    in the config file and with `--option`, and off hides the ending's line (`src/pc/features/timer_display.c`).
10. **2026-12-24 Escape and Quit game.** Escape never closes the game; `Quit game` is an entry in the START menu
    (`src/pc/features/start_menu_save.c:254`).

The overlay layer (`src/pc/features/overlay/`, `src/pc/gpu/vk/present.c`) and the START menu save/refusal code (`src/pc/features/start_menu_save.c`) are now built.

## Evidence

Run read-only in a worktree at `mml1-2.0` `66867ba51a`; no build, test or MJS job was run, so nothing here is measured
at run time.

- `grep -n` for the function heads of `src/main/game_80064060.c`: the card layer (`Card_*`), `Save_image_build`,
  `Save_image_seal`, `Game_restore_saved_work`, `Save_image_check`, the card screens, `Save_slots_init`,
  `Game_format_play_time`, `Moji_format_clear_time`.
- Read in full: `Save_image_build`, `Save_image_seal`, `Game_restore_saved_work`, `Game_format_play_time`,
  `Moji_format_clear_time`, `Game_run_main_task`, `Game_init_state`, `Game_entry_state`, `Game_spawn_state`,
  `Game_save_state`, `Start_menu_state`, `Game_update_play_time`, the menu and request part of `Game_play_state`
  (`:276` to `:334`), the end of `Flutter_begin_ending_departure` (st1b), the clear-time steps of the st15 epilogue
  handler, the head of `Card_file_write`. Read as comments and call sites only: `Card_load_slots`,
  `Card_slot_save_load`, `Start_step_menu_screen`.
- `grep` for `Card_file_write(` / `Card_file_read(` sizes: write 0x1F00 (`:1484`), load 0x1F00 (`:1525`), slot list
  0x180 (`:1165`).
- `grep` for writers of the clear-time field `D_800C1B24`: the st1b snapshot, the restore, a clear in `game.c:821`.
- Review carry (m7-design2carry1, read at `mml1-2.0` `20bf398249`, where the cited `st1b`, `st15` and main files are
  unchanged from `66867ba51a`): `St15_step_timed_epilogue_transitions` and `St15_step_epilogue_exit` read in full for
  where the ending's last screen opens and where the game returns to the title; `Flutter_begin_ending_departure`
  re-read. The length of the ending after the snapshot was not measured (no run).
- `grep` for callers of `Player_place_at_spawn`: three, all in `game_800155A4.c`.
- `grep` for a store of 2 to `Game_work +0x81`: one hit in C (`src/ovl/st19/near_actors_and_gun_foes.c:2189`); assembly not searched.
- `grep -i boss docs/key-facts.md`: only notes on shot damage records; no boss-fight flag is documented.
- `docs/pc-card.md` ("T4: host side", "T7 r2"), `docs/playing.md:99` to `:141`: the card file, paths and options.
