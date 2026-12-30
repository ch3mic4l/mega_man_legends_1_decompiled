# The flicker: what causes it at each known spot

Task m7-flickcap1, 2026-12-21. This settles the open question of [renderer.md](renderer.md), "F. Flicker", by capture. It is a finding, not a
fix: nothing in the picture changed. The tool is described in `docs/pc-port/video.md`, "Flicker capture".

## Summary

1. **Both named scenes, one cause, proven: `wrap`.** The picture alternates every pass because the renderer tears polygons that lie far *below*
   the screen, and only while it draws into the lower of the two display buffers. A torn polygon covers a large part of the picture. This cause
   was not among the study's hypotheses.
2. **The cure is a new, small fix, F4** (below): do not wrap a corner's position after the drawing offset is added. F1, F2 and F3 do not aim at
   this cause. With the wrap taken out, the three captures (53,776 passes) have no `wrap` pixel left, and no span in which two
   pictures take turns over 20,000 pixels or more.
3. **Camera against walls: two causes.** `wrap` again (F4), and the original's whole-face rejection near the camera (F1), each proven at the
   spots below.
4. **Depth order (F2)** is proven at one place of the opening scene, with small patches. **Detail levels (F3)** cause almost nothing.
   **Buffer timing** is excluded at every spot listed.
5. **Not known: whether a real console does this.** The wrap rule is copied from PCSX-Redux, which shows the same alternation at the door scene.
   No console measurement exists.

## The `wrap` cause

The game draws into two buffers in turn. The upper one has the drawing offset y = 0, the lower one y = 256. For each triangle `gpu_soft.c`:

1. checks the size on the corners as they arrive, and refuses an edge over 1023 x 511 (`tri_too_big`);
2. adds the offset to each corner and wraps the sum to signed 11 bits, -1024 to 1023 (`add_offset`; rule R14 of `docs/pc-redux.md`).

A corner at y = 768 or more, plus 256, is 1024 or more and comes out near the *top*, 2048 lines higher. If another corner of the triangle is
above 768 it stays at the bottom. The triangle is then torn: it reaches from far above the picture to far below it, and paints across it. In
the upper buffer the offset is 0, nothing wraps, and the triangle is out of sight. So the picture alternates at the rate the buffers do.

**Every such triangle should be invisible.** It passed the size check, so its corners are at most 511 lines apart; with one corner at 768 or
lower on the screen, no corner is above line 257, and the screen ends at 239. Triangles whose corners *all* wrap land at y = -769 or higher up,
also out of sight. Leaving out the wrap therefore loses nothing that belongs in the picture.

Which polygons these are: large surfaces close to the camera whose lower edge is far down, such as floor tiles, door leaves, walls and shadows.
That is why close-ups and cutscene cameras show it most.

### Evidence

- **Same input, two pictures.** At passes 5727 and 5728 of the door scene the GPU gets the same 511 polygons: 505 are identical, and in the
  other six no corner moved by more than 1 pixel. One picture is normal, the other mostly dark.
- **Only the lower buffer.** In all three captures every torn polygon (262, 19,593 and 12,054) was drawn into the buffer at y = 256, none into
  the other.
- **Counterfactual.** Each capture was run twice at the same revision, the second time with the wrap removed (one line, in the job's own copy).
  The per-pass lines agree in every column except the picture's own (`holes`, `flicker_px`): the same moments, primitives, rejects and order.
  Only the picture differs:

| Capture | Passes | `wrap` pixels as is | without the wrap |
|---|---|---|---|
| `newgame` | 1 to 6000 | 6,925,305 | 0 |
| `kattelox` | 1 to 26660 | 97,252,896 | 0 |
| `husband` | 26600 to 47715 | 40,375,201 | 0 |

- **Unit test.** `tests/test_pc_flickcap.py`, scene `wrap`: one still wall at y 760 to 780 flickers through the whole picture in the lower buffer.

## The spots

All replays are `pc_game --press-file` runs with the default CD timing. "Pixels" are flicker pixels in patches of 24 or more, summed over the passes. "Without wrap" is what the
counterfactual run still shows in the same passes. Buffers are in step in every row (the `timing` column is empty), so timing is excluded there.

### Named scene 1: the opening, just after the door opens

Replay `config/pc_frame_newgame.press`. (`kattelox` skips this scene with START.)

| Passes | Moments | Cause | Evidence | Without wrap | Fix |
|---|---|---|---|---|---|
| 5209-5255 | cd:12+952..998 | **wrap** | 3,131,375 px, all from the door leaf (object 800bf1cc) | nothing | **F4** |
| 5709-5795 | cd:12+1452..1538 | **wrap** | 3,793,930 px, mostly the door leaf (object 800bf17c) | 3,248 px `shade` (open) | **F4** |
| 5170-5208 | cd:12+913..951 | **order** | 450 px: a map model (8015c090) and a character's shadow (800ace00) swap places | 450 px `order` | **F2** |

### Named scene 2: after the first boss

Replay `config/pc_play_kattelox.press`. The scenes run from the load of area 4 (cd:56) through the next load (cd:59).

| Passes | Moments | Cause | Main source | `wrap` pixels | Without wrap | Fix |
|---|---|---|---|---|---|---|
| 13809-13851 | cd:56+35..77 | **wrap** | shadow 800ace0c | 1,913,343 | `shade` 41,438 | **F4** |
| 14043-14265 | cd:56+269..491 | **wrap** | shadow 800ace0c, tile 3f3e | 5,048,989 | `shade` 15,519, `order` 378 | **F4** |
| 14315-14417 | cd:56+541..643 | **wrap** | tile 3f3e | 4,643,842 | `order` 1,602, `shade` 421, `gone` 319 | **F4**, rest F2 |
| 14560-14732 | cd:56+786..958 | **wrap** | tiles 3f3e, 403e | 3,318,327 | `shade` 14,820, `screen` 1,739, `split` 348 | **F4**, `screen` F1 |
| 15619-15657 | cd:59+791..829 | **wrap** | map models 8015df68, 8015df74 | 2,727,624 | `shade` 1,903, `gone` 96, `order` 36 | **F4** |
| 15759-15950 | cd:59+931..1122 | **wrap** | object 800c3b24, model 8015df68 | 10,691,797 | `shade` 124,882, `gone` 134 | **F4** |
| 16287-16317 | cd:59+1459..1489 | **wrap** | model 8015df68 | 1,012,649 | `size` 76 | **F4**, rest F1 |
| 16593-16728 | cd:59+1765..1900 | **wrap** | models 8015df74, 8015e094 | 6,688,900 | `shade` 115,266, `gone` 93 | **F4** |
| 16775-16875 | cd:59+1947..2047 | **wrap** | object 8009f108, model 8015e094 | 2,279,740 | `gone` 132 | **F4** |
| 17235-17288 | cd:59+2407..2460 | **wrap** | model 8015df74 | 2,870,680 | nothing | **F4** |

### The camera close to walls and floors

"Close" is read from the log: map faces refused for being nearer than 0xC1, or corners too near to project. The pictures of these spots were not
looked at, and the user has not named them.

| Replay, passes | Moments | Cause | Evidence | Fix |
|---|---|---|---|---|
| `kattelox` 3805-3878 | cd:32+383..456 | **facenear** | 78,348 px: faces of map model 8015c504 refused as too near, 288 rejects; no torn polygon | **F1** |
| `kattelox` 3971-4025 | cd:33+2..56 | **wrap** | 2,934,441 px from floor tile 3e34, the camera still; only `shade` 5,772 without the wrap | **F4** |
| `husband` 35150-35246 | cd:105+147..243 | **screen, facenear, size, cull**, and **wrap** | 68,367, 61,189, 54,690 and 5,806 px left without the wrap; `wrap` itself 238,345 px | **F1** and **F4** |
| `husband` 40475-40508 | cd:109+240..273 | **size** | 15,233 px: faces of model 8015c144 sent, then refused by the GPU as over 1023 x 511; no torn polygon | **F1** |
| `kattelox` 7649-8117 | cd:47+677..1145 | **screen** | 208,777 px: faces of models 8015cc24 and 8015cb10 left out by the game's screen test | **F1**, if it covers this test |

`wrap` also shows in many short bursts of the `husband` run (for example 30521-30531 and 32065-32073) and in one span of 1,210 passes
(27769-28978, tile 3b41).

## Causes and fixes

| Cause | What happens | Fix |
|---|---|---|
| `wrap` | a polygon below the screen is torn by the lower buffer's offset | **F4** (new) |
| `facenear`, `size`, `cull` with a corner too near | a face near the camera is dropped whole | **F1** |
| `screen` | the game drops a model face with no corner and no diagonal midpoint on the screen, though the face covers part of it | **F1**, only if its hook also lists this site (`PC_DRAW_FACE_SCREEN`); the study's list of sites did not have it |
| `order` | two surfaces swap places in the ordering table | **F2** |
| `level` | a detail level goes back and forth | F3; 12,973 px in all of `kattelox`, 161 in `husband`, none in `newgame`: not worth building |

**F4. No wrap after the drawing offset.** In `add_offset` the sum stays as it is (the one-line change of the counterfactual), behind the "Fix flicker"
option. It is renderer code only: no hook in game code, no change to game memory. It does not need the GPU renderer, so it can come first and work
with today's software renderer. **The GPU renderer (R1) must not copy R14 when the option is on**, or it copies the flicker. **Risk:** low by the
argument above; the comparison pictures against PCSX-Redux need the option off, because Redux wraps. **Test:** the `wrap` scene with the option
on shows no flicker, with it off the frames are today's byte for byte.

**F4 is built** (m7-flickfix1): the option `graphics.fix_flicker`, "Fix flicker" (`src/pc/features/fix_flicker/`). **A player has it on with either renderer until they choose; a saved Off stays Off**
(the user, 2026-12-25, after the first-play finding F11: the running jump in Cardon Forest flashed for a player who had chosen nothing; m7-padcross20a,
`tests/test_fix_flicker_screen.py` plays that jump with no settings file and with Off saved). A developer run (no `--play`: replays, hashes, comparisons) keeps the earlier default:
off with the original renderer, on with the high-resolution one (GPU-Q3), and there the active renderer sets the default even after a switch or fallback.
A tool that starts the program with `--play` and compares names that earlier value itself (`tools/pc/original.py`: `options(renderer=...)` writes the renderer and the value that was its default in one list, `checked` refuses a command where they do not fit; `tests/test_original_callers.py`).
Both `gpu_soft.c` and `vk/gpu_vk.c` use `add_offset` with the same wrap flag. Shadow displays the original and uses its default on both sides. The rule covers these kinds:

| Kind | Included | Why |
|---|---|---|
| polygons, 3 and 4 corners, every shading | yes | every corner goes through `add_offset`; these are all the torn shapes of the three captures |
| lines and line chains | yes | the ends go through `add_offset` too, and the same tear shows: 299 single lines in the replays of the release check |
| rectangles and sprites | nothing to change | the corner is wrapped before the offset is added, as it arrives, and the sum never was: none of 742 million is torn |

The size check comes before the offset and is the same either way. Measured with `tools/pc/wrap_compare.py long`, the option on against off:

| Replay | Passes | Passes that differ | Changed pixels, all from torn polygons | Wrapped polygons, off | On |
|---|---|---|---|---|---|
| `newgame` | 6,001 | 136 | 8,098,780 | 262 | 0 |
| `kattelox` | 26,661 | 2,620 | 144,516,558 | 19,593 | 0 |
| `husband` | 47,716 | 4,128 | 237,656,346 | 31,647 | 0 |

(Pixels are counted in both display buffers, after every pass.) The game's memory is the same after every pass, and with the option off the pictures
are those from before the option.

**The replays of the release check**, 372 of 373 (`wrap_compare.py arm` and `judge`; `support-continue-save3` did not run with or
without the option: the release check handed it no card, because it looked for the save in the 1.0 file; repaired by m7-releasecard20a). The option changes the picture in 329 of them, in 1,220,114 of 10,214,283
passes, always by a primitive the wrap tore:

| Kind | Sent | Torn (part of it wrapped) | Moved whole | Pixels these painted, off | On |
|---|---|---|---|---|---|
| polygons with a texture | 5,302,231,363 | 9,903,968 | 7,672,641 | 56,844,418,349 | 368,415 |
| polygons without a texture | 17,034,379 | 0 | 0 | 0 | 0 |
| single lines | 995,948 | 299 | 379 | 13,920 | 0 |
| rectangles and sprites | 742,888,221 | 0 | 0 | 0 | 0 |

What a torn shape painted lies almost all in the picture by mistake: its true place is below the screen. 312 more changed pixels, in 5 replays, belong
to whole polygons whose texture is the display buffer itself: they copy pixels a torn polygon had changed. No changed pixel is left without a cause.
The hash of the game's memory leaves out 64 words (the fourth words of two position vectors in the 32 records of `Pool_class60_records`): the game
copies them from a local it never sets, and they differ between two runs with the option off as well.

**The opposite harm**, a shape the wrap used to hide and that now shows, does not happen: no primitive in these replays paints a pixel with the fix
that it did not paint without it.

**Switched in play** (`tests/test_fix_flicker_screen.py`): on or off in the Options screen, from the title and from START, the row acts in the pass of the
press; both named scenes then play without, or with, the torn shapes, and the game's memory is the same. Random buttons from three fixed seeds, 9,000
passes each, give the same memory (RAM and scratchpad, but for the 64 words above) on every pass with the option on and off, and the same picture but
for the torn shapes.

**Order of work:** F4 first, then look at the scenes again with the user. F1 next, for the walls. F2 only if the small order swaps still disturb.

## Open

- **A real console.** Whether its GPU wraps the sum is not known. psx-spx says nothing about it, and R14 was measured on PCSX-Redux only.
- **`shade`** (the same surface, another colour, the camera still): it remains after the boss, mostly on objects 800c40c8 and 800c3b24. The capture
  does not tell an intended light or fade from a fault.
- **`gone`** (left out with no report from the drawing code): `kattelox` 8153-8273, 206,323 px, cause not known. `kattelox` 17391-17415, 130,799 px,
  sprites 800a3d04 and 800a3d4c change between two texture boxes, which looks like an animation; not proven.
- **A smaller alternation in the flight scenes:** `kattelox` 21305-21497, about 6,900 px a pass without the wrap, hidden under `wrap` as it is. Many faces
  of model 8015c024 and object 800c3b24 change places a little; cause `moved`, which may be a shaking craft. Not proven.
- **Lines** wrap by the same rule, and F4 covers them. The capture checks polygons only; `wrap_compare.py` checks both.
- **Ids are sources, not certainties:** what an overlay draws with its own code carries the id of the source reported before it.

## Run it again

```
build/pc/pc_game --chd disks/us/MEGAMAN_LEGENDS.chd --no-card1 --press-file config/pc_frame_newgame.press --frames 6000 \
    --flicker-log build/pc/f.tsv
.venv/bin/python tools/pc/flicker_report.py build/pc/f.tsv --passes 5170:5800
```

`kattelox`: `config/pc_play_kattelox.press`, `--frames 26660`. `husband`: `config/pc_play_husband.press`, `--frames 47715 --flicker-passes 26600:47715`.
The table above was made at `fbf7d98646`; the logs and pictures are not kept in the repository.
