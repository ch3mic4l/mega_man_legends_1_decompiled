# 2.0 design study 2/4: cutscene skip and text mashing

Study only: options and a recommendation, no code. Read at `mml1-2.0` `7b8067e1af` (the line numbers below are that
tree's). Feature definitions and the user's fixed answers: [README](README.md).

## Summary

1. **The game already has a cutscene skip.** Each scene's code contains a hand-written skip path by Capcom (stop the text
   and voice, set the flags the scene would have set, place the player, go to the scene's last step). It is taken on a
   Start press, but only for a scene the save has already seen, or with a debug byte set.
2. **Recommended skip:** use Capcom's own skip paths for every scene where a replay test shows they leave the right
   state, and fall back to "run the scene fast, unseen and muted" for the rest (option C below).
3. **Text boxes already advance while a face button is held**, after a 10-pass minimum, and Triangle held prints twice as
   fast and cuts a voiced line. Mashing in 2.0 means: a new press finishes the box at once, the next press closes it,
   and timed pauses end on a press. Only counters are shortened, so every text command still runs once, in order.
4. **The hold-to-skip prompt** is drawn by the PC layer over the finished picture, never through the game's own drawing
   lists; the PC pad layer decides which presses the game sees while the prompt is up.
5. Everything sits in `src/pc/` plus two or three `PC_HOOK()` sites; with the options off no hook does anything, so 1.0
   mode replays the release chain unchanged and the PS1 bytes cannot change.

## How it works today

"C" = read in the decompiled C; "asm" = seen only as a call in assembly not yet decompiled; "doc" = taken from a project
document; "not checked" = stated as a gap.

### Scenes

There is no script interpreter that runs a cutscene as data. A cutscene is **a C state machine per scene**, in the stage's
overlay (two are in the main program), driven once per game pass.

| Claim | Where | Read as |
|---|---|---|
| A scene starts with `Scene_start_transition(mode)`: it marks the scene record `Scene_work` active (byte +0 = 1), stores the mode (byte +1) and clears the counters. Refused while the player's life is negative. | `src/main/game_8001DDE4.c:29` | C |
| Every pass in the play state, `Scene_step_transition` calls the handler `Scene_mode_handlers[mode]` with the record. While no scene is active it calls the stage's idle hook, which is what starts scenes. | `src/main/game_80017618.c:3507` | C |
| When the handler clears byte +0 the scene is over, and the scenario flag `0x380 + mode` is set: "this scene has been seen". | `src/main/game_80017618.c:3521` | C |
| `Scene_mode_handlers` has 100 slots: 25 empty, 2 in the main program, 73 pointing into the stage overlay window. | table at `0x80089024` (`docs/naming/main-80040000.md`, row `Scene_mode_handlers`); counted from the local disassembly | doc + count |
| A handler is a `switch` on a step byte of the record. Example, the Flutter take-off: wait for the player, queue a disc read, wait, fade, run the scene, then at the end write the next stage's request block, set flags `0x2EB` (in its group) and `0x55`, and advance the story chapter. | `src/main/game_envelope.c:637` to `:697` | C |
| **Effects are plain calls inside those handlers**, not commands in data: flags by `func_8001DA8C(n)` (set; some flags set others) and `Sce_flag_clear`, the chapter by `Game_advance_pending_chapter`, a stage change by writing the request block `D_800C3560..D_800C3571` and queueing the disc read, the player's position by direct stores, fades by `Fade_start_task`. | `src/main/game_80017618.c:3550`, `:3629`, `:3495`; `src/main/game_envelope.c:681` to `:696` | C |
| Two small data-driven helpers run under a handler: the **timeline** (`Scene_step_script_record`: 8-byte records, each a duration and two selector bytes that the scene's actors compare against; four frame counters) and the **camera script** (`Camera_step_scene_script`: 32-bit commands: wait for a frame count, wait for a selector, set a position / target / rate vector, fog set-up, end marker `0xFF`). Neither changes flags, items or money. | `src/main/game_8001DDE4.c:676`, `:565` | C |
| Scene actors are spawned from 0x14-byte spawn records (`Scene_spawn_record`, `Scene_spawn_list`) and tracked in 32 slots, released at the scene's end (`Scene_release_spawned_actors`). | `src/main/game_8001DDE4.c:508`, `:107`, `:147` | C |
| Scene dialogue is ordinary text-engine text (next section). Text commands can themselves set and clear flags, add or take zenny, request a stage jump, start sounds and disc reads. | `src/main/game_800485E4.c:5563`, `:5570`, `:6806`, `:6813`, `:5763`, `:5195`, `:5209` | C |
| Some scenes are cued by the disc (their names say so: `St19_step_cd_cued_scene`, `Stg_step_scene_disc_cue_08`), so they depend on the CD model's time. | `src/ovl/st19`, `src/ovl/st07` | C (names and callers only; the cue logic was not read) |

### The skip that is already there

| Claim | Where | Read as |
|---|---|---|
| `Scene_check_skip_request()` returns 1 when **Start** (pad bit `0x08`) was pressed this pass **and** either the byte `Game_work +0x5A` (`D_800C1B6A`) is nonzero or the flag `0x380 + mode` is set (the scene has been seen). | `src/main/game_8001DDE4.c:64`; Start = `0x0008` in `src/pc/runtime/pad.h:16` | C |
| So today a player can skip, with Start, a scene their save has already completed (for example a boss introduction after dying and loading). A first viewing cannot be skipped. | follows from the two rows above | C |
| `Game_work +0x5A` is restored from the save (`Game_restore_saved_work`). No code that sets it nonzero was found by name in the C or in the remaining assembly: most likely a development switch. | `src/main/game_80064060.c:843`; search in Evidence | C; the writer is **not found** |
| The check is called from about 87 places in 42 C files: the main program and 24 of the stage overlays; two more callers are still assembly (st02, st06). | Evidence, census | C + asm |
| Each call site is followed by a **hand-written skip block**. Typical (stage 3): stop all text windows, clear the player's request, cancel the disc stream, key off the voice channels, queue a sound command, set the flag the scene would have set (`0xA`, `0x607`), put the player at the scene's end position, jump to the last steps. | `src/ovl/st03/text.c:1082` to `:1094`, `:1716` to `:1728` | C |
| A skip is accepted only in some steps of a scene (`f06 - 3 < 8`, `f06 < 0x10`, ...): not while it loads, not once it is ending. | same lines | C |
| Which of the 73 overlay modes have a skip path is **not fully mapped**: a direct search finds the check under 27 of them; 34 dispatch through a second table by step, which the search cannot follow; 12 show none. | Evidence, census | partial |

### Text boxes (the `Moji` engine)

| Claim | Where | Read as |
|---|---|---|
| Five text windows (`Moji_work`, 0xC4 bytes each). Once per pass `Moji_run_windows` runs each active window's text: bytes below `0x84` are glyphs, the rest are commands looked up in a table. | `src/main/game_800485E4.c:4845`; `include/mojislot.h` | C |
| Each window gets its own copy of the pad: held buttons and new presses. The copy is zeroed while a choice menu owns the pad. | `:4866` to `:4872` | C |
| Glyphs appear one per `speed` passes. **Triangle held** (`0x1000`) halves that. Speed 0 prints a whole stretch in one pass: the engine can already print instantly. | `:4879` to `:4903` | C |
| A **voiced line** is a disc stream started by the text command `0x8F`; the window carries flag `0x40000` while it plays. **Triangle held cuts the voice** (cancels the stream) and the text carries on. | `:5209`; `:4873` to `:4876` | C |
| **Wait for a button** (`0x9F`): a fixed 10-pass minimum, then the box closes if **any of the four face buttons is held** (mask `0xF000`; held, not newly pressed) or if a voiced line is playing (voiced boxes advance by themselves). Holding a face button therefore already runs through every unvoiced box, at about 3 boxes a second plus printing time. | `:5662` | C |
| Timed pauses: `0x8B` and `0x87` (a frame count), `0x84` (a frame count, then stops the voice stream: this is what times a voiced line), `0xA4` (a frame count, only while a voice plays), `0x9D` (a delay, then a scroll). | `:5153`, `:5112`, `:5064`, `:5691`, `:5602` | C |
| Waits on the game, not on time: another window (`0x8D`), the disc starting (`0x8F`), a camera move (`0xA5`), a draw handler (`0xA8`), the life and weapon refills (`0xB2`, `0xB3`). | `:5181`, `:5209`, `:5721`, `:5803`, `:5983`, `:5995` | C |
| Input the player must really give: choices (`0x96`/`0x97` and the list forms; **Cross** confirms), name entry (`0xCE`), number entry (`0xE9`). | `:5404`, `:6990`, `:7848` | C |
| Commands with effects run inline as the text reaches them: set / clear a scenario flag (`0x9A`, `0x9B`), add zenny (`0xC8`), pay (`0xD2`, `0xC4`, `0xBC`), stage jump (`0xA6`), screen effect (`0xA7`), sound (`0x8E`). | `:5563`, `:5570`, `:6806`, `:6813`, `:6743`, `:6539`, `:5763`, `:5788`, `:5195` | C |

### The frame loop and the PC layer

| Claim | Where | Read as |
|---|---|---|
| One pass: wait for the vertical blanks, draw the previous list, read the pads, run the game threads, sound, CD, text windows, effects. | `src/main/game.c:129` | C |
| PC hooks already sit at the top of the pass, in the vertical-blank wait and at the start of the pad read. | `src/main/game.c:146`, `:150`, `:308`; `include/pc_hooks.h` | C |
| In a window the PC build paces itself to 60 fields a second in `src/pc/sdl/video.c`; headless runs advance the same virtual clock with no wall-clock wait. The release chain (373 milestones) runs the whole game that way, scenes included. | `docs/playing.md:204` to `:214`; `docs/commands.md` (`make release-check`) | doc |
| The play time is a pass counter in `Game_work +0xC`, 30 to the second, kept in the save. | `src/main/game_800155A4.c:899`; `docs/key-facts.md:54` | C + doc |
| Whether it counts during a scene, whether the game reads the picture memory back (which would forbid skipping the rasteriser), and how fast an unpaced run is against real time: **not checked** in this study. | | gap |

## Options

For all of them: 2.0 code in `src/pc/`, reached through `PC_HOOK()` sites; a hook does nothing unless its option is on.
"PS1-side effect" is none in every option (a `PC_HOOK` compiles to nothing in the PS1 build; `make check` proves it).

### Skip A: Capcom's own skip, unlocked

- **The player sees:** after the hold completes, the scene fades out as it does today when a seen scene is skipped, and
  play resumes after it.
- **How:** while a skip is requested the PC layer makes `Scene_check_skip_request` answer 1 (one new `PC_HOOK` in that
  function, or no source edit at all: present a Start press and set the "seen" flag `0x380 + mode`, which the scene's end
  sets anyway). The request stays up until a handler takes it, because a scene accepts a skip only in some steps.
- **Sound?** Each effect is applied once by code Capcom wrote for exactly this purpose. Risks: a skip path that players
  could never reach (a scene that cannot be seen twice) may never have been tested by Capcom; a scene with no skip path
  cannot be skipped at all. The state after a skip is **not** the state after watching: frame counters, random calls,
  positions and the play time differ by design.
- **Breaks:** nothing in sound (the skip block stops voice and stream itself). Random calls and timers differ from a watch.
- **Touches:** `src/pc/` (request state), one hook in `src/main/game_8001DDE4.c` or none. **1.0 mode:** hook never fires;
  Start keeps its 1.0 meaning.
- **Size:** 3 to 4 coder-days, most of it the census and the test below. **Risk:** medium until each scene is tested.

### Skip B: run the scene fast, unseen and muted

- **The player sees:** a short "Skipping" hold (seconds, not minutes), then play resumes.
- **How:** the PC layer stops pacing and presenting, mutes the audio output, and feeds the text windows a held face
  button plus Triangle (which closes boxes and cuts voiced lines, as a player holding them would) until the scene record
  goes idle and the windows close. The game runs every pass it would have run.
- **Sound?** Yes by construction: it is the same sequence of passes as a player who watched while holding the buttons,
  so the state afterwards is one a 1.0 player can reach. Disc-cued scenes are safe because the CD model runs on the
  virtual clock, not the wall clock (how the release chain already runs them).
- **Breaks / limits:** speed is bounded by the CPU (a three-minute scene at ten times speed still takes 18 seconds; the
  factor is not measured). The sound model must keep running silently (the game reads voice status back) and resume
  without a click. A scene with a choice must stop there and hand control back. A wait that needs real input would hang
  the skip: it needs a time-out that returns control. Skipping the rasteriser is a further speed-up only if the game
  never reads the picture back (not checked).
- **Touches:** `src/pc/sdl/video.c` and `audio.c` (pace, present, mute), the pad layer, the frame hooks that exist.
  **1.0 mode:** nothing runs. **Size:** 6 to 9 coder-days. **Risk:** low for state, medium for feel (the wait).

### Skip C: A where it is proven, B for the rest (recommended)

- A table in `src/pc/` lists the scene modes whose native skip passed the test below; those skip at once. Any other
  scene, and any request no handler took within a short time, is fast-forwarded as in B.
- **Size:** 8 to 11 coder-days (A + B share the prompt and the test). **Risk:** low: every scene is skippable, and no
  untested Capcom path is ever used.

### Skip D: our own per-scene tables (jump to the end and apply recorded effects)

- Record what each scene changes and replay those changes. This duplicates by hand what Capcom's skip blocks already do,
  for 75 modes, and every miss is a softlock or a lost item. **Size:** 20+ coder-days. **Not recommended.**

### The test for any skip option

For each scene: replay the release chain to the scene's start, then run it twice, **watched** and **skipped**, to the
same later moment (the next area loaded), and compare the game state with `tools/statecmp.py`. Under B the two must be
identical apart from the pad history. Under A the differences are listed once per scene and each is classed as expected
(timers, random calls, camera, sound state) or a finding (a flag, an item, zenny, the chapter, the stage request). A
scene enters C's table only with no finding. All-options-off is covered by the existing release chain.

### Text T1: finish and close on a press (recommended)

- **The player sees:** a press while text is printing completes the box; the next press closes it; a press during a timed
  pause ends the pause; a press during a voiced line cuts the voice and moves on. Choices, name entry and number entry
  are untouched.
- **How:** one `PC_HOOK` in `Moji_run_windows` (per window, per pass) that, on a new press and only when the window's
  current command is a glyph or one of the timed waits (`0x84`, `0x87`, `0x8B`, `0x9D`, `0x9F`, `0xA4`), zeroes the
  window's delay counter and lets the stretch print at once. The engine then takes its own exits, including its own
  "stop the voice stream" in `0x84`. Waits on the game (`0x8D`, `0x8F`, `0xA5`, `0xA8`, `0xB2`, `0xB3`) are never shortened.
- **Sound?** Yes: only counters are shortened, so every command with an effect still runs once and in order. Risk: a
  scene that times an actor's move against a text pause by frames could look out of step (no softlock: its handler
  still waits for its own conditions). To be found by the replay test with mashing input.
- **Touches:** `src/main/game_800485E4.c` (one hook), `src/pc/`. **1.0 mode:** hook inert; today's "hold a face button"
  stays as it is. **Size:** 3 to 4 coder-days. **Risk:** low to medium.

### Text T0: pad-only ("any press counts as a held face button")

- No hook: the pad layer presents a face button as held while a box waits. Boxes still take the 10-pass minimum and the
  printing time, so it is barely faster than holding a button today. **Size:** 1 to 2 coder-days. Not what was asked.

### The hold-to-skip prompt

- **Where it draws:** in the PC presentation layer, over the finished picture and at window resolution (bottom right:
  "Skip Cutscene", the OK button's picture or key name, a ring that fills in 3 seconds). Not through the game's
  ordering tables: those primitives are game memory, and adding to them would change state and could overflow a buffer.
  The renderer study (3/4) must keep such an overlay layer whichever renderer wins; the glyph art and the name of the
  "OK" binding come from the controls study (1/4). In the US game the confirm button in text menus is Cross.
- **When it is offered:** only while a scene is active (`Scene_work` byte +0 nonzero), outside loading steps. The same
  test serves "save anywhere is disabled in cutscenes".
- **Input split** (in the pad layer, before the game reads the pads, hook at `src/main/game.c:308`):
  1. Scene active, option on: a Start press is kept from the game and shows the prompt.
  2. Prompt up: the OK button is kept from the game (so holding it does not also run through text); every other button
     passes. The ring fills while OK is held and empties on release; the prompt hides after about 5 seconds idle.
  3. Ring full: the skip request goes to the chosen skip option; all buttons are kept from the game until it ends.
- **1.0 mode:** the layer is not installed; Start reaches the game as always (so the game's own skip of a seen scene
  still works there).
- **Size:** 3 to 4 coder-days with its tests (a scripted-pad test of the three states, a picture test of the overlay).

## Recommendation

**Skip C, text T1, the prompt as above; build order: the scene census and the watch-against-skip test first** (they
decide how many scenes can use Capcom's path), then the prompt and A, then B as the fallback, then T1. About 15 to 19
coder-days in all, after the 1.0 tag.

Why C: the user's rule is that a skip must still do everything the scene does. Capcom's skip blocks are the only code
that was written to do exactly that, and they are instant; B covers every scene they do not, with a state a 1.0 player
can reach. D is the only option that can silently lose an effect.

What would change it: if the user wants the state after a skip to be **identical** to watching (question 1 below), the
answer is B alone. If the census shows nearly every scene has a clean native path, B can be dropped to a later step.

## Open questions for the user

1. **May a skipped scene leave Capcom's skip state** (same flags, items and story, but different counters and random
   numbers than watching)? Recommended: yes, for scenes that pass the test.
2. **Play time:** the game's own counter runs on under B (the scene's whole length is counted) and not under A.
   Recommended: leave the game's counter alone; what the 2.0 timer shows is the save-and-timer study's decision.
3. **With the option on, does a plain Start press still skip at once a scene the game itself lets you skip?**
   Recommended: no, always the prompt, so there is one behaviour.
4. **Does a press cut a voiced line?** Recommended: yes (Triangle held does today), with a sub-option "let voices finish".
5. **Which buttons mash?** Recommended: the four face buttons and whatever is bound to OK; not Start (the prompt), not the
   pad or shoulders.
6. **The prompt and the play timer both want the bottom right.** Recommended: the prompt sits above the timer.
7. **A scene with a choice in it:** recommended: the skip stops at the choice and resumes after it.
8. **Mashing applies to every text box** (shops, talk), the prompt only to scenes. Recommended: yes.

Still open from the plan, laid out without a recommendation, as asked:

- **Renderer (Q3).** The prompt needs an overlay drawn after the game's picture. With the software renderer that is a
  pass in `video.c`; with a GPU renderer it is a last draw at display resolution; with an upscaler it must be drawn
  after the upscale. This study assumes none of them.
- **Where byte-neutral source work lands.** The two or three new `PC_HOOK` lines change no PS1 bytes. They can live (a) on
  `mml1-1.0` as inert sites, which avoids merge conflicts in those functions but puts 2.0 hook names in the 1.0 source,
  or (b) only on `mml1-2.0`, which keeps 1.0 free of them and costs a conflict whenever 1.0 edits those functions.

## Evidence

Run in a worktree at `mml1-2.0` `7b8067e1af` and a lane tree whose cited files have the same line numbers; read-only.

- `grep` for the `Scene_`, `Sce_`, `Moji_` names in `src/main` and `include`: about 250 names; the scene core is in
  `game_8001DDE4.c`, `game_80017618.c`, `game_envelope.c`, the text engine in `game_800485E4.c`.
- `grep -c 'Scene_check_skip_request()'` over `src/main src/ovl`: 121 mentions in 42 files (main and 24 overlays), about
  87 of them call expressions; `grep 'jal Scene_check_skip_request'` in the local disassembly: 2 files (st02, st06).
- Search for a writer of `D_800C1B6A` / `D_800B5F4E` in `src/` and the local disassembly: only the save restore.
- A throwaway script (not committed) read the 100 words of `Scene_mode_handlers` from the local disassembly, matched each
  address to the overlay symbol files and looked for the skip check in that function and two call levels below: 25 null,
  2 in main, 73 overlay slots; check found under 27, 34 are step dispatchers (`Stg_dispatch_f04*`) it cannot follow, 12
  none found. An address can belong to more than one overlay, so this is a lower bound, not a map.
- Read in full: `Scene_start_transition`, `Scene_check_skip_request`, `Camera_step_scene_script`,
  `Scene_step_script_record`, `Scene_step_transition`, `func_8001DA8C`, `Sce_flag_clear`, `Scene_step_flutter_takeoff`,
  `Moji_work_stop_all`, the parse half of `Moji_run_windows`, the text commands `0x84`, `0x87`, `0x8A`, `0x8B`, `0x8D`,
  `0x8E`, `0x8F`, `0x9D`, `0x9F`, `0xA4`, the frame loop, `Pads_update`, `include/pc_hooks.h`; the skip blocks of stage 3.
  The other text commands are cited from their header comments.
- No build, test or MJS job was run: nothing here is measured at run time.
