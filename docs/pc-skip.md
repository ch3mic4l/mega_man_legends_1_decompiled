# Skip cutscene

Part of [pc-port.md](pc-port/video.md), "Video"; a file of its own because that one is at the 512 KB limit.

2.0's Skip cutscene (m7-skipcore20a; its drawn prompt m7-skipprompt20a; `docs/design-2.0/cutscene-skip.md`, option C). The option
`game.skip_cutscenes`, on by default for a player and off in a developer run (`--skip-cutscene` turns it on for one run). Until it is first on nothing is installed. Turned off in the
menu, a prompt or a skip ends at once and the handler only passes on; a button it kept from the game stays kept until it is let go. No game hook of its own: it takes `PC_HOOK(pads_update)`, in front of the handler
already there, and edits port 1's buffer just before the game reads it.

- **Opening after New Game.** Press Start once, with either setting. Stage 00, active scene mode 01
  (flag 604 in the stage entry table) runs `St00_step_scene_01` in `src/ovl/st00/scene_cues.c`.
  The hook leaves the mapped pad alone. State 6 checks the Start edge once the fade is over,
  then starts fade 10 and advances to state 7 for the usual handoff. A press during loading
  is not queued. There is no prompt, hold or fast run. The same rule covers repeat viewings.
  See the [scene census](design-2.0/scene-census.md) for the other handlers that check Start.
- **Other cutscenes:** Start shows the prompt and is kept from the game (also in a scene the save has seen). OK held for 3 seconds skips; letting
  go empties the ring; 5 seconds without OK, or a question, hides the prompt; taps
  under half a second are meant for the text and do not keep it up. OK must go down after the prompt came up. The title screen and its demo
  keep their own Start.
- **Shops:** the talk with the Junk Shop's keeper runs as a scene, but there is nothing to skip, so no prompt comes up and Start and OK do what they
  do without the option (m7-skipshop20a). The rule: a scene whose own text opens a price list or takes a payment is a shop. `pc_skip_shops`
  (`skip_scenes.c`) holds the two there are, 04/09 (Apple Market) and 10/1D (Yass Plateau). `tools/pc/skip_talks.py` reads every message text and the
  code of every scene from the disc's files and fails when the list differs. No other text of a stage does either, and no scene's code takes a payment
  (City Hall's contributions are paid in a talk held as scene FF, which has no prompt); what else gives money (command `C8`) are
  prizes and rewards. Saving, the support car, START and the map are main states of their own, and other talk is no scene: no prompt there either.
- **The pad under the prompt:** until the hold is over the game sees what it would see without the option, less Start and less the buttons the
  input bound to OK presses, both from the pass the prompt opens until that input is let go. Every other button goes through at once. The input
  layer names OK's buttons (`pc_input_ok_bits`): Cross while OK follows it, none for a key or a mouse button that is OK alone, and that button for
  one that is OK and a button. Once a skip runs, all buttons are kept from the game, and one held then stays kept until it is let go.
- **For the prompt** (`src/pc/features/skip/skip.h`): `pc_skip_state` gives hidden, shown or skipping, and 0 to 1.
- **After a hold**, the game's own skip is limited to repeat viewings of the stage and mode pairs in `skip_scenes.c`. The flag at
  `0x380 + mode` identifies a repeat. Neither that flag alone nor `Game_scene_skip_allowed` proves a safe skip.
  In the charged replays below, watching and skipping agreed at the first return of control on flags, items, zenny,
  chapter, stage request, save data and pose. Music agreed after 120 passes. To repeat the comparison use
  `tools/pc/skip_compare.py --seen` with the corresponding `--scene` arguments.

  | Stage/mode | Replay | Passes watching / skipping (m7-skipseen20a) |
  | --- | --- | --- |
  | 07/24 | `seg_lake_takeoff:07/24` | 2287 / 283 |
  | 18/30 | `seg_lake_takeoff:18/30` | 3084 / 277 |

  Every other confirmed hold runs fast, including scenes with a choice. For example, the native skip in 06/1A bypassed
  a question and changed the player's position. In 09/17 it left a different scenario flag. With the option off,
  Start goes to the game as usual. For an approved skip, Start is given every other pass until the scene moves to another step, so an answer that comes too early is given again. Not taken in 2
  seconds, or not over 5 seconds later: the rest is run fast.
- **Run fast:** In the Downtown raid (05/0C), dialogue keeps its normal pass count so the script has time to set flag 61E. Elsewhere Cross and Triangle are held, never newly pressed, so boxes close and voiced lines are cut but nothing can be confirmed. The window is black
  (30 pictures a second), what only the frame buffers would show is not drawn (below), nothing waits for the clock, and the sound is mixed but not sent to the device, which fades out and in as after a stall.
- **What is not drawn:** while the window is black, a polygon, line or rectangle whose draw area ends left of x 320, where the two frame buffers are, is
  read and not drawn. One rule (`gpu_soft_unseen_at`) for the software GPU and the Vulkan GPU. Uploads, copies, fills, reads by the game, and drawing
  that reaches further right (texture pages) go on as ever, and so do the state and the counters the game can ask for. Shadow mode draws everything:
  it compares full pictures. `gpu_select_set_unseen` holds the flag; it is on only while a scene is run fast, and it outlives a change of renderer, so a
  skip during which Vulkan fails goes on hidden on the original one. A black picture, of a skip or with the game's display off, never asks for the
  VRAM, nor does the text over it (it keeps the font last read): on Vulkan each look is a readback.
  Nor is the window told to take it from the graphics device, as it does with the pictures Vulkan draws. The check: `make pc-vk-skip` (`docs/commands/pc.md`).
- **Black a little longer:** when the run ends, the frame buffers still hold pictures from before it. The window stays black for 6 vblanks and
  while the game shows a frame buffer it has not cleared since (`gpu_select_picture_old`). In play it clears before each picture; a loading screen
  does not (`Load_screen_begin_step`) and draws over the last picture, which nobody drew: that stays black until the game clears again.
- **It stops** where the game waits for the player, with picture, sound and pace back, and goes on afterwards: at a text command that needs a
  press (choices, equipment lists, a name, a number: `skip_waits.c`), and while the scene lets the pad move the player (a round of a mini-game). Start
  stays kept from the game there: it would set off the scene's own skip at once. A menu, map, save or support screen ends it. The whole list: `docs/design-2.0/cutscene-skip.md`, "Where running fast stops". It gives up,
  with a line in the log, after 60 seconds of game time in which no scene step, script position or text moved, or after 10 minutes in all.
- **Each skip** prints `pc_game: skip: stage SS scene MM HOW: passes, seconds of the game, real seconds`.
- **Tests:** `tests/test_pc_skip.py` (the states, random buttons compared in every pass, and each wait of the table, on a made-up game; the list of
  the game's pad readers against its code). `tools/pc/skip_compare.py --scene first-fights:00/01 --windowed`
  compares one Start press with the option off and on under scheme 2.0. Both runs must enter the exit fade
  immediately and agree on its pass, state at first control and settled music. Other scenes compare watching
  with holding OK. Stage, position, money, items, flags, save and music must be equal.
  `tools/pc/skip_shop.py` (`tests/test_pc_skip_shop.py`): both shops with random Start, OK and list presses, the game's memory equal after every pass
  with the option off and on.
- **Two such runs in one tree** (two tests at once) keep apart: `release_check.run_local` tells its caller its run folder, whose name is also in the
  cards' names, `release_check.build` runs one at a time, and `tools/pc/probe_link.py` puts a finished probe in place in one step.

## The prompt on screen

`src/pc/features/skip/skip_prompt.c`, a layer of the overlay (`docs/pc-port/video.md`, "Overlay layer"). It reads `pc_skip_state` once for each picture
and changes nothing; while the state is hidden, when no scene runs (the skip sees a scene's end a pass late, and runs on while its last text closes)
and over the Options screen, it draws nothing.

- **What it shows:** a window in the game's style with "Skip Cutscene", the input to hold and a ring. The ring is `progress` as it is.
- **The input** is OK's on the device used last (`pc_glyph_ok`, `glyph_input.c`): on a gamepad the button's picture by the option "Button
  pictures", with the keyboard or the mouse the input's name as the Key bindings page writes it. OK without an input of its own shows Cross's. A
  device without any input for OK, or with only the wheel, which lets go between its notches, shows another's. The shapes come from the game's
  font page, also when that page holds other pictures.
- **While it skips:** "Skipping" and a full ring. A scene run fast has a black window, so nothing else is on it; the game's own skip keeps its picture.
- **Place:** bottom right, above the strip the play timer had until 2026-12-24 (its clock is now in the START menu only), 8 of the game's pixels from the right edge. If a text box (`Moji_work`, frame included) has
  rows in common with it, top right; if that is taken too, the lowest free rows between. Rows alone decide, because in "Stretch" the prompt
  covers other columns. It moves only when a box would touch it, also while the scene's own skip runs, which keeps the
  picture; a new prompt starts at the bottom right. A closed box counts for 8 vertical blanks more, since the picture on show is up to two
  passes old.
- **Size:** in the game's pixels like all of the overlay, inside the game's picture at every window size and scaling mode, never in the black bars.
- **Tests:** `tests/test_pc_skip_prompt.py` (the opening with held and repeated Start, then the prompt in 00/02 with a scripted pad: its life, the
  devices and no difference without Start; 06/1A for a text box; 00/02 and the bright 07/24 for window sizes, scaling modes and the
  text's contrast, at least 4.5 to 1; random buttons in three scenes, first viewings and seen ones, against what the buttons promise and the
  letters the GPU drew; random bindings of OK on real SDL devices, the shown input held). The runs of one scene are forks of one game start that
  stands at the scene's first pass (class `Served`), compared in the tests with runs that have a start of their own. `tools/pc/skip_prompt_shots.py` takes pictures of real scenes and compares whole routes, option off against on.
