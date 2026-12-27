# 2.0 design study 2/4: cutscene skip and text mashing

Study only: options and a recommendation, no code. Read at `mml1-2.0` `7b8067e1af` (the line numbers below are that
tree's). Feature definitions and the user's fixed answers: [README](README.md). Revised once after its review
(design2skip1 r1, findings 1 to 4) and after the user's answers of 2026-12-01 23:37: see "Decided".

## Summary

1. **The game already has a cutscene skip.** Each scene's code contains a hand-written skip path by Capcom (stop the text
   and voice, set the flags the scene would have set, place the player, go to the scene's last step). It is taken on a
   Start press for a scene the save has already seen or with the byte `Game_scene_skip_allowed` set, and that byte is 1
   from New Game on (measured, m7-skipcore20a): the released game takes it on a first viewing too.
2. **Recommended skip:** use Capcom's own skip paths for every scene where a replay test shows they leave the right
   state, and fall back to "run the scene fast, unseen and muted" for the rest (option C below).
3. **Text boxes already advance while a face button is held**, after a 10-pass minimum, and Triangle held prints twice as
   fast and cuts a voiced line. Mashing in 2.0 means: a new press finishes the printing of the box at once, the next
   press closes it, and a press during a timed pause ends the pause. Every text command still runs once, in order; the
   mechanism is the bounded "finish the current box" mode under Text T1.
4. **The hold-to-skip prompt** is drawn by the PC layer over the finished picture, never through the game's own drawing
   lists; the PC pad layer decides which presses the game sees while the prompt is up.
5. Everything sits in `src/pc/` plus two or three `PC_HOOK()` sites; with the options off no hook does anything, and
   the PS1 bytes cannot change (1.0 mode was dropped on 2026-12-20, FOUND-Q4).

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
| So today a player can skip, with Start, a scene their save has already completed (for example a boss introduction after dying and loading). A first viewing can be skipped too: see the next row (this row said the opposite until m7-skipcore20a). | follows from the rows around it | C |
| `Game_work +0x5A` is restored from the save (`Game_restore_saved_work`). No code that sets it nonzero was found by name in the C or in the remaining assembly: **It is 1 in every run measured, from New Game on** (m7-skipcore20a, m7-skipcensus1fix1), so Start skips first viewings in the released game. Skip cutscene must not take it for "seen". | `src/main/memcard_save.c:858`; search in Evidence; `tools/pc/skip_compare.py` prints it (`allowed`) | C + run; the writer is **not found** |
| The check is called from about 87 places in 42 C files: the main program and 24 of the stage overlays; two more callers are still assembly (st02, st06). | Evidence, census | C + asm |
| Each call site is followed by a **hand-written skip block**. Typical (stage 3): stop all text windows, clear the player's request, cancel the disc stream, key off the voice channels, queue a sound command, set the flag the scene would have set (`0xA`, `0x607`), put the player at the scene's end position, jump to the last steps. | `src/ovl/st03/area_spawns_and_forest_scenes.c:1082` to `:1094`, `:1716` to `:1728` | C |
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
- **Touches:** `src/pc/` (request state), one hook in `src/main/game_8001DDE4.c` or none. **With the option off:** hook never fires;
  Start keeps its original meaning.
- **Size:** 3 to 4 coder-days, most of it the census and the test below. **Risk:** medium until each scene is tested.

### Skip B: run the scene fast, unseen and muted

- **The player sees:** a short "Skipping" hold (seconds, not minutes), then play resumes.
- **How:** the PC layer stops pacing and presenting, mutes the audio output, and feeds the text windows a held face
  button plus Triangle (which closes boxes and cuts voiced lines, as a player holding them would) until the scene record
  goes idle and the windows close. The game runs every pass it would have run.
- **Sound?** Two separate claims, tested separately (see the test below). (1) *Running unpaced and unseen changes
  nothing*: with the same input, a paced and an unpaced run execute the same passes; disc-cued scenes are safe because
  the CD model runs on the virtual clock, not the wall clock (how the release chain already runs them). (2) *The
  injected buttons do change things*: a held face button shortens text waits and Triangle cancels voice streams
  (`game_800485E4.c:4873`, `:5668`), so the scene takes fewer passes than a plain watch; timers, random-number
  consumption and actors' progress can differ. The state afterwards is one a 1.0 player holding those buttons can
  reach, but it is **not** identical to an ordinary watched run. What must be identical is the story state: flags,
  items, zenny, chapter, stage request.
- **Breaks / limits:** speed is bounded by the CPU (a three-minute scene at ten times speed still takes 18 seconds; the
  factor is not measured). The sound model must keep running silently (the game reads voice status back) and resume
  without a click. A scene with a choice must stop there and hand control back. A wait that needs real input would hang
  the skip: it needs a time-out that returns control. Skipping the rasteriser is a further speed-up only if the game
  never reads the picture back (not checked).
- **Touches:** `src/pc/sdl/video.c` and `audio.c` (pace, present, mute), the pad layer, the frame hooks that exist.
  **With the option off:** nothing runs. **Size:** 6 to 9 coder-days. **Risk:** low for state, medium for feel (the wait).

### Skip C: A where it is proven, B for the rest (recommended)

- A table in `src/pc/` lists the scene modes whose native skip passed the test below; those skip at once. Any other
  scene, and any request no handler took within a short time, is fast-forwarded as in B.
- **Size:** 8 to 11 coder-days (A + B share the prompt and the test). **Risk:** low: every scene is skippable, and no
  untested Capcom path is ever used.

### Skip D: our own per-scene tables (jump to the end and apply recorded effects)

- **The player sees:** the same as A: the scene ends at once.
- **How it would have to work:** for each of the 75 scene modes, a table in `src/pc/` of the scene's effects in the order
  the handler applies them (flag sets and clears, items, zenny, the chapter, the stage request block, the player's end
  position), each tagged with the step of the scene's state machine that applies it. A skip from the middle reads the
  scene record's step byte, treats every effect tagged with an earlier step as done and applies the rest in table
  order, then does the scene's cleanup: stop the text windows, cancel the disc stream, key off the voices, release the
  spawned actors (`Scene_release_spawned_actors`), set the "seen" flag and clear the scene record.
- **Why it is not sound as it stands (unresolved, and the reason it is rejected):** the step byte does not say which
  effects have run. Effects also come from text commands inside the scene's dialogue (`0x9A`, `0x9B`, `0xC8`, `0xA6`)
  and from the scene's actors, whose progress is not in the scene record; handlers apply some effects on conditions
  (a flag already set, a choice made). A table cannot tell "done" from "pending" for those without re-implementing each
  handler, which is what Capcom's skip blocks (A) already are. Ordering between a pending flag set and a pending stage
  request, and actor / voice / CD teardown per scene, would each have to be derived by hand and are not derived here.
- **Touches:** `src/pc/` (75 tables and the applier), one hook in `Scene_step_transition`; subsystems: scenario flags,
  inventory, zenny, chapter, stage request, text windows, CD stream, sound, scene actors. PS1-side effect: none.
- **With the option off:** the hook does nothing, as for A.
- **Acceptance rule it would need:** the watched-against-skipped comparison below, per scene **and per step it can be
  skipped from**, with no finding in flags, items, zenny, chapter or stage request. That is several runs per scene
  where A needs one.
- **Size:** 20+ coder-days. **Risk:** high: every miss is a softlock or a lost item. **Not recommended.**

### The tests for any skip option

Each scene is replayed from the release chain to the scene's start and run to the same later moment (the next area
loaded); states are compared with `tools/statecmp.py`. There are two different comparisons; they prove different things.

1. **Pacing-neutral (B's machinery):** the scene run **paced and presented** against the same scene run **unpaced,
   unseen and muted**, with the *identical scripted input* in both (the same buttons on the same passes). The two
   states must be identical in every field. This proves that switching off pacing, presenting and audio output changes
   nothing the game can see. It says nothing about the injected buttons.
2. **Watched against skipped (A, and B with its injected buttons, and text mashing):** the scene watched with no
   buttons against the scene skipped (or mashed through). The states are *expected* to differ. The differences are
   listed once per scene and each is classed as **approved** (pass and frame counters, the game's play-time counter,
   random-number state and call count, camera, sound and CD stream state, text-window scratch, pad history, and actor
   animation phase where the actor is released at the scene's end) or a **finding** (a scenario flag, an item, zenny,
   the chapter, the stage request, the player's position and area after the scene, anything kept in the save). A scene
   passes only with no finding.

A scene enters C's table of native skips only when comparison 2 passes for Capcom's path; a scene on the fallback must
pass comparison 1 once for the machinery and comparison 2 with B's buttons. All-options-off is covered by the existing
release chain.

### Text T1: finish and close on a press (recommended)

- **The player sees:** a press while text is printing completes the printing of the box; the next press closes it; a
  press during a timed pause ends the pause; a press during a voiced line cuts the voice (decided, Q4). Repeated
  presses cannot answer a choice or enter a name or number. Holding a button still runs through boxes as in 1.0 (after each box's 10-pass
  minimum).
- **Why zeroing the counter once is not enough** (review finding 1): the print loop reloads the delay `cnt` from `speed`
  after every glyph (`game_800485E4.c:4880` to `:4902`), so one zeroing prints one glyph; the wait commands load their
  own delay on first entry and would overwrite a zero written before it (`0x84`: `:5065`; `0x9F`: `:5663`); and `0x9F`,
  even with its counter spent, closes only with a face button held or a voice playing (`:5668` to `:5677`).
- **The mechanism: a per-window "finish the current box" mode**, kept in `src/pc/` (not in the window record), driven
  from hooks in `Moji_run_windows`. Per window and per pass, **at most one press is taken and it does exactly one of
  the three things below**, chosen by the window's current command at the top of the pass:
  1. **Printing** (a glyph below `0x84` or an inline command such as a newline, speed change or flag set):
     the mode switches on. While it is on, the print loop
     treats each glyph's delay as spent and does not leave the loop after a glyph, which is the path the engine already
     takes for a speed-0 window (`:4893`, `:4901`); the window's `speed` field is not changed. Commands in the stretch
     (colour, line break, speed, flag set / clear, zenny, sound) run through the unchanged command table, once each, in
     text order. The mode switches off, and the pass ends for that window, at the **first command that asks to hold**
     (returns 0): any timed wait, the button wait, a choice, name or number entry, a wait on the game, a window effect.
     It never acts on that command: the wait starts as usual. Bounds: off when the window closes or is stopped; a cap
     of one window's worth of glyphs per pass, so a malformed text cannot spin.
  2. **In a timed wait** (`0x84`, `0x87`, `0x8B`, `0x9D`, `0xA4`) **that is already initialised** (window flag
     `0x1000000` set, so its own first entry has loaded the delay) **and whose delay counter `cnt` is still above 0**:
     the counter is set to 0, a value each of these commands reaches by itself when its delay runs out, and the command
     then does on this pass what it does at the end of its delay. That is not the same for all five (table below). A
     wait not yet initialised, or one whose counter is already 0 or below, is left alone for this pass: the press is
     not taken and not kept for later.
  3. **In the button wait** (`0x9F`), **initialised, counter above 0**: the 10-pass counter is set to 0. The pressed
     button is a face button, so the window's own held-button test (`:5668`) is true on this pass and the command
     closes the box by its own code. A mash button that is not a face button on the pad (the key bound to OK) is
     presented to the text windows' pad copy as Cross by the pad layer, so this stays true. (With the counter already
     spent the hook does nothing and the same press closes the box by the game's code alone.)
  A press at a choice, entry, window effect or game wait (`0x8D`, `0x8F`, `0xA5`, `0xA8`, `0xB2`, `0xB3`) never starts finishing.
- **Answering after mashing** (2026-12-21 ruling). Once a window takes a mash press, all windows hide face-button
  and OK presses from choice, name and number handlers, including the cursors that read input while drawing.
  Release all those buttons for 15 consecutive passes (half a second), or move the d-pad or stick, then press to
  answer. Holding a button restarts the count each pass. Directions always reach the window. The count runs once
  per window update across all five slots. With the option off, input reaches the game unchanged.
  A description restarted by a list has a zero counter at the text start. Its first press belongs to the list.
  Clearing a page with `0x87` also moves the text start, but sets a five-pass delay. A press during that delay
  finishes the new page.

  | Menu | Which press gets through |
  | --- | --- |
  | Stage shop | Choices answer normally, after the pause if the line before was mashed. In the shop replay, Cross at 8100 confirms the purchase. At 8112 it shortens the thank-you line's button wait in window 3. Only 12 passes later, the root menu cannot take Cross at 8124. With mashing off that press selects a row. |
- **The timed waits are not interchangeable** (review carry, m7-design2save1 #1; each read in C,
  `src/main/game_800485E4.c`):

  | Command | What the counter is | With the counter set to 0 on a press | Returns |
  |---|---|---|---|
  | `0x8B` wait (`:5153` to `:5165`) | a plain delay | leaves the wait on this pass: clears the first-entry flag, steps the text by 3 | 0 |
  | `0x87` wait, then colour reset (`:5112` to `:5131`) | a plain delay | leaves on this pass with its own end work: colour set reset, +0x71..+0x73 cleared, text + 3, mask `0x200000`, and it loads `cnt` = 5 itself (`:5120`), so the next glyph still waits the 5 passes it always waits | 0 |
  | `0x84` wait, then stop the voice (`:5064` to `:5088`) | a plain delay | sets flag `0x20000`; then, **without** window flag `0x4000000`, leaves on this pass: text + 3, its own "stop the voice stream" (`:5080` to `:5082`); **with** flag `0x4000000` it calls the window's draw handler and stays on the command (`:5072` to `:5076`): from then on it is a wait on the game, and later presses do nothing (the counter is no longer above 0) | 0 |
  | `0xA4` wait while a voice plays (`:5691` to `:5704`) | a plain delay that only counts while the voice flag `0x40000` is set | leaves on this pass: `cnt` = 0, clears the first-entry flag **and** the hold flag `0x10000000`, text + 3. (A press on a voiced window also cuts the voice, Q4; with the voice flag gone the command leaves by its second condition anyway.) | **1** on leaving, 0 while it counts |
  | `0x9D` delay, then scroll (`:5602` to `:5632`) | **two things:** above 0 it is the delay before the scroll; below 0 it is the scroll's progress: each pass it goes down by 1 and the line offset `lineh` moves by the step `b3A`, until `cnt * b3A` has passed the scroll height (`b3B * 12`) | **delay phase only** (counter above 0): the delay ends; the command itself takes the counter to -1 and does the first scroll step on this pass, as it does one pass after a delay that ran out. **Scroll phase** (counter below 0): never written. Setting it to 0 there would restart the progress while `lineh` keeps the distance already moved, so the window would scroll too far, and again on every further press. | 0 |

  So the rule "counter above 0" does three things: a plain delay is ended; a `0x9D` scroll that has begun is **left
  alone** and runs its full length (scroll height / step passes; no shortened or instant scroll in this design); and a
  `0x84` that is holding on its draw handler is not touched. The draw and window effects that hold the text (`0xA8` and
  the other game waits listed above) are not timed waits and are never written.
- **Which presses count:** the window's own copy of the newly pressed buttons (`hBA`, `include/mojislot.h:52`), so a
  window whose pad the game has zeroed (a choice menu owns the pad, `:4866`) cannot be mashed; buttons per decision Q5.
  Windows the engine excludes from Triangle's fast print (flag `0x8000000`, `:4873`, `:4881`) are excluded from mashing
  as well. In `src/main/collide_moji_hud.c`, scripts bracket protected stretches with commands 0x94 and 0x98.
  Frame handlers 0, 1 and 8 also save and set this bit during animation, then restore it.
  The developer switch `--mash-text` respects it even when 0x94 occurs in the middle of fast printing.
- **One press, one action:** a press is an edge that lasts one pass, the hook takes it once per window per pass and
  keeps no queue. After action 1 the window is at a wait that has not started. After action 2 or 3 **the hook itself
  ends the window's pass as soon as that command returns, whatever it returned.** It cannot rely on the engine's own
  exit test (`:4901`: leave the loop when the window's `speed` is not 0 or the hold flag `0x10000000` is set): `0x84`,
  `0x87`, `0x8B`, `0x9D` and `0x9F` return 0 with the hold flag set, which does end the pass, but `0xA4` returns 1 on
  leaving and has cleared the hold flag (`:5697` to `:5701`), so the parser would carry on into the next command or
  glyph in the same pass (`:4898` to `:4900`). The hook's exit at the loop's exit test is therefore unconditional after
  a taken press; the window then stands at the next command at the end of a pass, a state the engine reaches by itself
  after every printed glyph. So the press that finished the printing cannot also close the box, the press that ended a
  pause cannot also print or close what follows, and the press that closed a box cannot also finish the next one.
- **Normal printing resumes** by itself: the mode is off at the first hold, and the next box prints at the window's own
  `speed` until a new press.
- **Voiced lines (Q4):** a taken press on a window whose voice flag (`0x40000`) is set also presents Triangle in that
  window's pad copy for that pass, so the engine's own cut (`:4873` to `:4876`: clear the flag, cancel the stream) runs.
- **Sound?** Every command with an effect still runs once and in text order, because the mode only removes the pauses
  between glyphs and ends at the first hold; choices and waits on the game are never passed. Risk: a scene that times
  an actor's move against a text pause by frames could look out of step (no softlock: its handler still waits for its
  own conditions). Found by comparison 2 with mashing input.
- **Touches:** `src/main/game_800485E4.c` (hooks in `Moji_run_windows` only: after the pad copy, at the glyph delay, at
  the loop's exit test, the last one placed so that it also sees a command that returned nonzero; no command function is
  edited), `src/pc/`. **With the option off:** hooks inert; today's "hold a face
  button" stays as it is. **Size:** 4 to 5 coder-days. **Risk:** low to medium.

### Text T0: pad-only ("any press counts as a held face button")

- No hook: the pad layer presents a face button as held while a box waits. Boxes still take the 10-pass minimum and the
  printing time, so it is barely faster than holding a button today. **Size:** 1 to 2 coder-days. Not what was asked.

### The hold-to-skip prompt

Built in m7-skipprompt20a: `docs/pc-skip.md`, "The prompt on screen", has what it does now.

- **Where it draws:** in the PC presentation layer, over the finished picture and at window resolution (bottom right:
  "Skip Cutscene", the OK button's picture or key name, a ring that fills in 3 seconds). Not through the game's
  ordering tables: those primitives are game memory, and adding to them would change state and could overflow a buffer.
  The renderer study (3/4) must keep such an overlay layer whichever renderer wins; the glyph art and the name of the
  "OK" binding come from the controls study (1/4). In the US game the confirm button in text menus is Cross.
- **When it is offered:** only while a scene is active (`Scene_work` byte +0 nonzero), outside loading steps. The same
  test serves "save anywhere is disabled in cutscenes".
- **Input split** (in the pad layer, before the game reads the pads, hook at `src/main/game.c:308`):
  1. Opening (00/01): leave Start to St00_step_scene_01. Other eligible scenes, option on: a Start press is kept from the game and shows the prompt.
  2. Prompt up: the OK button is kept from the game (so holding it does not also run through text); every other button
     passes. The ring fills while OK is held and empties on release; the prompt hides after about 5 seconds idle.
  3. Ring full: the skip request goes to the chosen skip option; all buttons are kept from the game until it ends.
- **With the option off:** the layer is not active; Start reaches the game as always (so the game's own skip of a seen scene
  still works there).
- **Size:** 3 to 4 coder-days with its tests (a scripted-pad test of the three states, a picture test of the overlay).

## Where running fast stops

A skip runs unseen until the game waits for the player. These are all the places where the game reads controller 1 (m7-skipcore20afix1; found from the
code). `tests/test_pc_skip.py` holds the same list by function name and fails when the game has a reader that is not in it. It searches twice: the C
code by the names of the pad's variables, and the original object code of all programs by the addresses of the two pad records, the player's copy and
the windows' copies. The object search cannot follow an address that comes in as an argument; the search by names covers those.

In the replays compared, a running scene gave the pad to the player in 00/00 (a door: 2 of 160 passes, from pass 20) and 0d/22 (its last pass of 590).
No replay reaches a round of a mini-game: that stop is tested on a made-up game only. `St0d_animation_preview_step` belongs to scene mode `0x53`;
nothing found starts that mode (by reading). It would not end by itself, so a skip in it would give up as described below.

| Reads the pad | Waits for | The skip |
|---|---|---|
| `0x97`, `0xE8`, `0xEA`: `Moji_cmd_97_choice_select` | Cross newly pressed (Triangle where the list may be left) | stops |
| `0xCE`: `Moji_cmd_CE_name_entry` | new presses, a name letter by letter | stops |
| `0xD9`: `Moji_cmd_D9_choice_answer` (yes / no and other lists) | Cross or Triangle newly pressed | stops |
| `0xDC`: `Moji_cmd_DC_list_choice_answer` (shop lists) | Cross newly pressed; Triangle, read by `Moji_draw_B7_scroll_choice_cursor`, leaves | stops |
| `0xE2`, `0xE4`, `0xEC`: `Moji_cmd_E2_answer_branch`, `Moji_cmd_E4_answer_swap`, `Moji_cmd_EC_swap_answers` (equipment lists) | Cross newly pressed | stops |
| `0xE9`: `Moji_cmd_E9_number_entry` | Cross or Triangle newly pressed | stops |
| `Player_step_input` while a scene runs: the player walks, or plays a round of a mini-game. `Stg_step_score_round` reads the pad itself too, `Effect_radial_check_gate` and `Shl_test_player_effect_end` the player's copy | the player | stops while the pad moves the player: record active, normal mode, and none of the flags "no input", "scripted input" and "held still" (`pc_skip_player_plays`) |
| Main states 4 and up: START pages, support screen, card screens, map, game over, debug menu | new presses | ends there ("stopped at a menu") |
| `0x9F`: `Moji_cmd_9F_wait_button` | any face button **held** | goes on: Cross and Triangle are held |
| Printing speed and voice cut (`Moji_run_windows`) | nothing; Triangle held shortens | goes on |
| Cursors of the lists above (`Moji_draw_96_`, `AD_`, `B7_`, `D7_`, `DD_`...) | nothing by themselves: their window stands at one of the commands above | stops there |
| `St04_step_held_player_message_music` | a button held, or the voice's end | goes on |
| `St15_step_timed_epilogue_transitions` | Start, or 1,500 passes | goes on, by time |
| `Scene_check_skip_request` | nothing: optional | goes on; the scene's own skip uses it |
| `Camera_step_behind_player` (SELECT: the camera's distance), soft reset (Start and SELECT) | nothing | goes on; neither button reaches the game |
| `Game_play_state` (Start, SELECT) | asked only while no scene runs | not reached |
| Title task, its demo and intro (`Title_*`) | Start or Cross | not reached: modes `0x47` and `0x0A` are left out |
| Controller 2, debug tools, `St0d_animation_preview_step` | debug input | not reached |

The other waiting commands wait for time or for the game: `0x84`, `0x87`, `0x8B`, `0x9D`, `0xA4` (passes), `0x8D` (another window), `0x8F` (disc), `0x93`,
`0xA5`, `0xA8` (camera and draw handlers), `0xB2`, `0xB3`, `0xB4` (gauges). The scene timeline and the camera script (`Scene_step_script_record`,
`Camera_step_scene_script`) read frame counts only. If something is still missing here, a skip gives up after 60 seconds of game time without progress and
says so in the log.

## Recommendation

**Skip C, text T1, the prompt as above; build order: the scene census and the two comparisons first** (they decide how
many scenes can use Capcom's path), then the prompt and A, then B as the fallback, then T1. About 16 to 20 coder-days
in all, after the 1.0 tag.

Why C: the user's rule is that a skip must still do everything the scene does. Capcom's skip blocks are the only code
that was written to do exactly that, and they are instant; B covers every scene they do not. Neither gives the state
of an ordinary watched run: A differs by design, and B differs because of the buttons it holds. Both are accepted on
the same rule: identical story, item and money effects, with the approved differences of comparison 2. D is the only
option that can silently lose an effect.

What would have changed it: a requirement that the state after a skip be **identical** to plain watching. No option
with injected buttons meets that; only B run with *no* injected input does (comparison 1), and then a skip lasts as
long as the scene's text waits allow. The user decided otherwise, for the game's own skip path and for B (Q1 and Q1b below).

## Decided

The user answered all eight questions on 2026-12-01 23:37 ("go with your recommendations"). As recorded in the plan:

- **Method:** option C. The game's own skip path is used for a scene where a watched-against-skipped replay test finds
  no difference in flags, items, zenny, chapter or stage request; every other scene is run fast, unseen and muted.
  Text: a press finishes the box, the next press closes it (T1).
- **Q1:** yes: a skipped scene may differ from a watched one in counters and random numbers, for scenes that pass the
  test.
- **Q1b (2026-12-02):** yes: the Q1 allowance also covers running a scene fast (B), not only the game's own skip path (A).
  B may hold the mash buttons, so text waits are shorter and voices are cut. Flags, items, zenny, chapter and stage request
  must still be identical.
- **Q2:** the game's own play-time counter is left alone. The 2.0 timer counts real elapsed time, so a skipped scene
  costs the seconds it really took, whichever way it was skipped (the save-and-timer study builds on this).
- **Q3, revised by the user 2026-12-27** ("You can keep quick skip"): Start skips the opening after New Game immediately. Other eligible scenes keep the prompt and three-second OK hold.
- **Q4:** a press cuts a voiced line. There is no "let voices finish" sub-option; turning the option off serves that.
- **Q5:** the four face buttons and whatever is bound to OK mash; not Start, the d-pad or the shoulder buttons.
- **Q6:** the prompt sits above the timer, bottom right (since 2026-12-24 the play timer is hidden during play, while
  the prompt keeps the same bottom-right place above that strip: `src/pc/features/skip/skip_prompt.c:23`).
- **Q7:** a scene with a choice: the skip stops at the choice and resumes after the player chooses.
- **Q8:** mashing applies to every text box (shops and talk too); the prompt only to scenes, and not to the two that are shops. Choices, name entry and
  number entry are untouched.
- **Defaults (user, 2026-12-24):** `Skip cutscenes` (`game.skip_cutscenes`) and `Mash through text` (`game.mash_text`)
  are **on by default for players** (developer runs keep them off; `src/pc/features/options/option_table.c:127-132`).
- **Where the new `PC_HOOK()` lines live:** only on `mml1-2.0`, so `mml1-1.0` stays exactly as tagged. The cost is a
  small merge conflict when 1.0 work edits the same functions, looked at again only if that cost grows. This holds for
  every 2.0 feature's hook lines, not only the skip's.

Settled elsewhere ([README](README.md)): the renderer (a GPU renderer at the display's resolution, Vulkan the likely
API, upscalers by version).

Where source work for these features lands is the last bullet above, and nothing else: every 2.0 feature's hook lines
(`PC_HOOK()` sites in the shared game code) and the `src/pc/` code behind them are committed on `mml1-2.0` only (user,
2026-12-01 23:37). Since 1.0.1 (2026-12-21), `mml1-2.0` is the integration branch (`README.md:8-12, 28-30, 41`), so
ordinary byte-neutral work and record typing land on `mml1-2.0` too; `mml1-1.0` is frozen except for outside pull
requests, which merge `mml1-1.0` -> `mml1-2.0` on demand.

### Integration details (resolved)

- **The overlay's place in the renderer's frame (built):** `src/pc/game/frontend.c:544-549, 688-689` composes the
  shared overlay layers; the SDL presenter draws them after the game texture (`src/pc/sdl/video.c:426`), and the Vulkan
  presenter draws them at display resolution in the final pass after picture filtering (`src/pc/gpu/vk/present.c:996-1017, 1141`).
  The skip prompt keeps the bottom-right slot by default (moving up around text boxes, `src/pc/features/skip/skip_prompt.c:66-74`),
  while the play timer appears only in the START menu, card lists and ending (`src/pc/features/timer_display.c:43-55`).
- **Unpaced speed (measured, m7-skipcore20a):** B runs about 580 to 840 passes a second in a window, 19 to 28 times the
  game's 30: the 99 s opening takes 5.1 s, a 67 s scene 2.4 s. The frame buffers are not drawn meanwhile (the opening
  took 18 s when they were). That is safe: the game never reads the picture back into memory, and its only VRAM copies
  (`SetDrawMove`, 25 calls in five overlays) scroll texture strips in place. The scenes compared and their times come
  from `tools/pc/skip_compare.py`.
- **The census (done):** [scene-census.md](scene-census.md) records every scene mode's skip path and replay verdict
  (`m7-skipcensus1`, `m7-skipcensus1fix1`).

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
- Review carry (m7-design2carry1, read at `mml1-2.0` `20bf398249`, where `src/main/game_800485E4.c` is unchanged from
  `7b8067e1af`): the six wait commands `0x84`, `0x87`, `0x8B`, `0x9D`, `0x9F`, `0xA4` and the parser loop of
  `Moji_run_windows` (`:4877` to `:4904`) re-read in full for what each does with a spent counter and what it returns;
  `grep` for the writers of the hold flag `0x10000000`: set by every wait, cleared only at `:5699` (`0xA4`) and `:5755`.
- No build, test or MJS job was run: nothing here is measured at run time.
