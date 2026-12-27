# P2 • The lookup of the exact corners

Plan row P2 ([renderer-plan.md](renderer-plan.md), "R2: precise vertices and depth"). The game rounds every corner of
a 3D shape to a whole pixel. P1 ([gte-record.md](gte-record.md)) keeps the exact place of a projected corner under the
address the game stored the rounded one at. P2 brings that exact place to the renderer, counts what it finds, and
draws nothing differently. P3 ([steady-models.md](steady-models.md), built in `m7-steady20a`) draws with it.

Code: `src/pc/features/precise/lookup.{c,h}`, the watcher in `src/pc/gpu/gpu_select.{c,h}`, the developer switch in
`src/pc/features/renderer_opt.c`. Tests: `tests/pc_precise.c` (run by `tests/test_pc_precise.py`),
`tools/pc/precise_check.py` (the game runs) with `tests/test_precise_check.py`.

## The definition

**With the lookup on, every GP0 word that reaches either renderer, the game's RAM, its timing and every picture are
the same as with it off.** The named exceptions: the counters, the side table, the ids in the kept frame lists'
`record` words, and the report on stderr.

It is tested against its twin run, not a table of cases: `precise_check.py twin` runs the game twice per case and
renderer mode, `--precise off` against `--precise count`, both with `--precise-trace`, and compares every pass's
running hash of everything that reached the GPU's ports (the pass a word arrives in is part of the line, so moved
timing differs too), the RAM hash chains, three pictures byte for byte and the renderer switch's own lines. The first
differing pass is printed. In a Vulkan mode each of the two runs must also, by itself, have started on the renderer
that was asked for, never lost it and ended on it (its startup line, no `Vulkan stopped` / `Vulkan cannot start` line,
its closing `gpu_select: renderer=... fallbacks=0` line): twins that both fell back have equal lines and would prove
nothing. `tests/pc_precise.c twin` does the same with random command streams (fixed seeds) on the
three renderer modes.

## The packet's address

The ordering-table walker hands its sink the words of a packet where they lie in the arena, not a copy
(`gpu_classic.h`). That host address is the key of P1's record, and it is known only in the sink switch, before a
renderer copies the words. `gpu_select_watch_polygons(fn, user)` names a watcher that is told every polygon (GP0 20h
to 3Fh) on its way to a renderer, in every renderer mode, once, in input order, with `source`: where the polygon's
first word was read from (a packet may hold several commands; word i of the polygon lies at `source + i`).

A command that has no packet address says so:

| Command | What the watcher gets |
| --- | --- |
| a polygon in an ordering-table packet | `source` = its address in the packet |
| a polygon written straight to GP0 (a library call, a test card) | `source` = NULL: class "no address" |
| an upload's data words (by DMA or by port writes), whatever they look like | not told |
| fills, copies, lines, rectangles, environment words | not told (no corner record is asked for them) |
| a kept frame list drawn again | not told (its polygons were, when they came) |

The software GPU never sees the address. With no watcher (the default) and the original renderer, the walker's sink
is the software GPU's own, exactly as before.

## The answer per polygon

`pc_precise_polygon(source, words, count, &prim)` asks `pc_precise_lookup(source + at, words[at], ...)` for each
corner (P1's rule: the address and the word must both match). `PcPrecisePrim` holds, per corner, exact or whole-pixel
(`exact` bits, `id[i]`, 0 = whole-pixel), and the polygon's class:

| Class | Meaning |
| --- | --- |
| all | every corner has an exact place |
| some | at least one has, at least one has not |
| none | the address is known and no corner has one |
| no address | the command did not come through an ordering table |

## The side table

A copy of every exact corner's record (`PcVertex`), found by **id**, never by address: an id names one answer of one
lookup, so it cannot give another primitive's corner or a later frame's.

- The lookup has users (`PcPreciseUser`: `--precise`, Steady models, the 60 FPS pictures, the upscaler's text layers). Each takes and
  gives back its own part with `pc_precise_lookup_use`; the first one switches the lookup on, the last one off.
- Made only while the lookup is on: one allocation, when the first user comes, of `PC_PRECISE_TABLE_VERTICES`
  (131,072) records; nothing is allocated later; freed when the lookup goes off.
- Ids are not reused while the record they named can still be asked for; 0 is never an id. An id that no longer
  answers is refused for good (`pc_precise_vertex` gives NULL, counted as `expired`). Never a stale record.

**How long an id answers: two clocks** (m7-precise20afix1). They are different clocks and neither is read off the other.

| Clock | One step | Who counts it |
| --- | --- | --- |
| the recorder's | an **epoch**: one clear of P1's record (`pc_precise_clears`: a new pass of the frame loop, a GTE reset, `pc_precise_clear`) | `lookup.c`, before every answer (`pc_precise_polygon` and `pc_precise_vertex`). Every clear is an epoch, also several with no polygon looked up between them. |
| the display's | a GP1(05h) flip: the current frame list becomes the previous one, the previous one is gone (V10, `src/pc/gpu/vk/framelist.h`) | the lists themselves; `lookup.c` asks them (`framelist_info`) each time, so a flip, a drop and a list begun again are seen without being told. |

The game may run any number of passes, so any number of epochs, between two flips (`framelist.h`: "passes the game draws
without a flip between them are one frame").

A record is **owned** by the frame list whose entry holds its id: a list entry already has four free `record` words, and
the switch puts the polygon's four ids there when the list kept an entry for it (`framelist.c` is unchanged). A polygon
no list kept an entry for has records nobody owns: the original renderer, the frame-list option off (then
`framelist.c` is not asked at all), or a list over its ceiling.

**An id answers while (a) its record is one of the last three epochs' (`PC_PRECISE_EPOCHS`: the epoch in hand and the two
before it), or (b) the list that owns it is still kept (current or previous), however many epochs have passed.**

| Case | The id ends |
| --- | --- |
| nobody owns it | with its third epoch |
| a kept list owns it | at the second flip after the list began, if its three epochs are over by then; else with them |
| its list is dropped or begun again early (a change of renderer, a failure of the Vulkan GPU, the option off) | at that moment, if its three epochs are over; else with them |

So every id found in a kept list answers, although P1 has cleared its own record many times by then.

**Bounded.** The table is a ring: room comes free only from the oldest end, so a record that no longer answers can stay
stored (and refused) behind an older one that still does. When the ring is full, or the allocation failed, a corner
gets no id. It is a whole-pixel corner for every reader and is counted (`overflow`, `no table`); nothing given before is
touched. A display frame of very many passes therefore cannot grow the table: it fills it, and the rest is counted.

The tests (`tests/pc_precise.c`): `owned` plays the sequences by hand in any build (seven epochs inside one display
frame, then the flip, then the second flip; clears with no lookup between them; a list dropped and a list begun again
early; a polygon without an entry among owned ones; a table of 8 through a display frame of many passes). `kept` reads
every corner of every kept list back by id through the real switch on the Vulkan modes, with a flip in every pass and
with three to five passes in one display frame. `twin` fails on any refused id of a kept list.

The largest epoch in the game runs below held 3,737 records, the most stored at once 11,142 of 131,072 (stage 3;
measured by m7-precise20a with the original renderer, where nobody owns a record and three epochs are stored).

## The developer switch

No option row of its own; P3 (`graphics.steady_models`, [steady-models.md](steady-models.md)) turns the lookup on with its option.

- `pc_game --precise off|on|count`: `on` keeps the GTE record and looks every polygon up, whichever renderer draws;
  `count` also prints the counts at exit on stderr (lines `precise: ...`): per stage the polygons by class, the
  corners, the exact share in permille and the whole-pixel corners by code group; per stage and GP0 code the classes;
  the corner patterns of class "some"; the table's line.
- `pc_game --precise-trace N`: one line per pass with the running hash, every N-th with a hash of the whole RAM and
  the scratchpad. Works with the lookup on or off.

A run without a picture (no window, no dump) has no GPU: its report says `precise: no polygon reached a renderer`.

## Counts per stage, beside P1's

This is the count before P5. Since the hand-made corners report themselves (P5, joined in m7-precisejoin20a) `stages`
judges by P5's own table (`gte-record.md`, "Continue sweep after P5"): exact corners, all corners and the whole-pixel
corners by group, per stage. The table below is kept as the record of what the lookup found without P5.

`precise_check.py stages --stages 0-30 --frames 12000` (MJS 261222-125003-6e8863 at 5df4144e96; the same Continue
routes and frame count as P1's first sample, whose table the tool parses from `gte-record.md`). **Every row is P1's:
the same hits, the same corners, the same miss groups, in all 31 stages; no difference to explain.** P1 counted at the
GPU tap with a probe build; P2 counts in the regular build at the sink, so the equality also says that no polygon
reaches a renderer without passing the watcher, and none twice. Stages 10 and 17 have no polygon under their own
number, as in P1's sample. No polygon had no address: everything the game draws as a polygon comes through an ordering
table. Total: 132,800,835 exact of 205,313,076 corners (646 permille).

| Stage | exact of corners (permille) | polygons all / some / none |
| ---: | ---: | ---: |
| 0 | 8015699 of 12602475 (636) | 2092091 / 117657 / 1140625 |
| 1 | 0 of 3301269 (0) | 0 / 0 / 834019 |
| 2 | 3499478 of 3500102 (999) | 984399 / 0 / 156 |
| 3 | 8940969 of 25877037 (345) | 2150503 / 708052 / 4048956 |
| 4 | 3567213 of 3845533 (927) | 1004727 / 0 / 69580 |
| 5 | 3470542 of 3471166 (999) | 976063 / 0 / 156 |
| 6 | 2042712 of 24589452 (83) | 277920 / 931032 / 5287548 |
| 7 | 3504001 of 3866285 (906) | 985672 / 0 / 90571 |
| 8 | 3553924 of 3831204 (927) | 1000983 / 0 / 69320 |
| 9 | 3484379 of 4147931 (840) | 979900 / 0 / 165888 |
| 10 | no sample | |
| 11 | 3512021 of 3875137 (906) | 987929 / 0 / 90779 |
| 12 | 3569261 of 3847741 (927) | 1005304 / 0 / 69620 |
| 13 | 3565168 of 3843328 (927) | 1004151 / 0 / 69540 |
| 14 | 3517512 of 3933372 (894) | 988483 / 0 / 103965 |
| 15 | 3569772 of 3848292 (927) | 1005448 / 0 / 69630 |
| 16 | 3574886 of 3853806 (927) | 1006889 / 0 / 69730 |
| 17 | no sample | |
| 18 | 9083046 of 17454802 (520) | 2320750 / 361036 / 1982351 |
| 19 | 3479932 of 3895072 (893) | 978899 / 0 / 103785 |
| 20 | 6644394 of 7143942 (930) | 1769715 / 0 / 124887 |
| 21 | 13441574 of 13721094 (979) | 3513368 / 0 / 69880 |
| 22 | 3574375 of 3853255 (927) | 1006745 / 0 / 69720 |
| 23 | 3479431 of 3839167 (906) | 978758 / 0 / 89934 |
| 24 | 3575397 of 3854357 (927) | 1007033 / 0 / 69740 |
| 25 | 3543696 of 3820176 (927) | 998101 / 0 / 69120 |
| 26 | 3469889 of 3939021 (880) | 976073 / 0 / 117283 |
| 27 | 5049616 of 8006438 (630) | 1345428 / 138492 / 678615 |
| 28 | 3572842 of 3851602 (927) | 1006313 / 0 / 69690 |
| 29 | 8926264 of 15848418 (563) | 2278244 / 367386 / 1541646 |
| 30 | 3572842 of 3851602 (927) | 1006313 / 0 / 69690 |

Per GP0 code over the 31 routes' own stages (all / some / none): 24h 12540963 / 0 / 4131085; 2Ah 0 / 0 / 49635;
2Ch 22862681 / 2444071 / 12342017; 2Eh 232558 / 179584 / 655105; 38h 0 / 0 / 57778; 3Ah 0 / 0 / 804.

## Polygons with only some exact corners (for P3; nothing is decided here)

2,623,655 of 55,496,281 polygons (4.7%), in six of the 31 stages (0, 3, 6, 18, 27, 29). Patterns over all routes and
all stages (corner 0 first, 1 = exact):

| Code | Corners | Polygons | What it is |
| --- | --- | ---: | --- |
| 2Ch | 1000 | 2443731 | The splitters' first quad corner. In stages 0 and 6 the "some" count of the stage (117,657 and 931,032) is exactly P1's hit count of `Model_split_quad` in its last-writer table. The corner is a CPU copy whose address and word happen to match a live record. |
| 2Eh | 1100 | 172660 | Corners 0 and 1 stored by the GTE, 2 and 3 not. This is the shape P1's writer list gives `Model_draw_billboard` (two direct corners, two extrapolated). Not proven by a last-writer sample: none of P1's three sampled stages drew one. |
| 2Eh | 1000 | 6924 | Not attributed. |
| 2Ch | 1101, 1100, 1010, 1001, 1011 | 334, 3, 1, 1, 1 | Rare. Not attributed; a split quad whose copied corner meets a live record at the same address with the same word would look like this. |

What was found about them:

1. A "some" polygon drawn with its exact corners beside its whole-pixel ones would move its corners by different
   amounts (up to half a pixel each way), against each other and against a neighbour that shares the corner. The
   whole-pixel form is what the game draws today.
2. For 93% of them (2Ch 1000) the one exact corner is not proof of where the corner came from: P1's note says address
   and word equality cannot prove provenance after a CPU copy. P5 has to give that corner its own record too.
3. The class is known per polygon before anything is drawn (`PcPrecisePrim.cls`), so P3 can treat the three classes
   apart at no further cost.
4. After P5's work on the splitters the class should be left only where a corner has no projection of its own (the
   billboard's extrapolated corners, the sprites' spliced ones).

## The share P5 should reach

The rule: **every corner whose last writer projects it (or copies a projected word) is exact: 1000 permille of those.**
Corners of screen-space polygons (HUD, text windows, map, title) have no projection and stay whole-pixel by design.
So a stage's goal is 1000 permille less its screen-only share. Per group of writers (P1's writer list and last-writer
samples in `gte-record.md`):

| Group | Today | P5 goal | Reason |
| --- | --- | --- | --- |
| The 13 writers that store the GTE's result directly (`Tile_draw`, `Model_draw_entry_mode0` to `3`, the `Mesh_draw_*` set, `Shadow_draw_queued_quad`, ...) | every corner exact in the three samples | keep 1000 permille | nothing to add |
| The three splitters (`Tile_split_quad`, `Model_split_quad`, `Model_split_quad_copy`) | only the first quad corner, by coincidence (stage 6: 931,032 of 18,377,460 corners) | 1000 permille, the first corner by its own record too | every corner is an indexed copy of a scratch word that P1 has a record for at construction |
| The three block drawers (`Model_draw_block_bounded`, `Model_draw_jointed_block`, `Model_block_draw`) | 0 (the reload clears the record before the store) | 1000 permille | the scratch +0x100 table holds the record of every corner, the CPU-written fourth included |
| The splices and the billboard (`Effect_draw_queued_sprites`, `Effect_draw_queued_squares`, `Model_draw_billboard`) | two corners of four at best | either all four by a construction rule of their own, or none; not counted in the goal until that rule exists | two or three source projections only; the other corners are computed in screen space |
| Screen-only writers (`Hud_draw_sprite`, the map, the text window, the title screens, the radial mesh) | 0 | 0 | no projection exists |

As numbers, for the three stages P1 sampled by last writer: stage 0: 11,866,887 of 12,602,475 corners (941 permille;
735,588 are screen-only); stage 1: 1,305,673 of 3,301,269 (395 permille; the rest is the title screen); stage 6:
24,588,972 of 24,589,452 (999 permille; 480 HUD corners). For the other stages the rule is the goal; the number needs
P5's own last-writer sample of that stage (the tool counts whole-pixel corners by code group, not by writer). The
check for P5: `precise_check.py stages` again, where class "some" is 0 except for the splice and billboard group.

## Cost

In the game, stage 3 (the busiest of the sample: 25,877,037 corners in 12,000 passes), the original renderer, best of
3 runs each, processor time (MJS 261222-125003-6e8863):

| Run | µs a pass |
| --- | ---: |
| the base program (before this work) | 5885.1 |
| lookup off | 5991.7 |
| lookup on (with the GTE record) | 6102.8 |

Runs of one kind spread by up to 185.2 µs a pass. Off against the base: +106.6, inside the spread: nothing measurable
(off, no function of `lookup.c` is called and the walker's sink is the software GPU's own). On against off: +111.2
(7,913,313 polygons looked up, 8,940,969 exact corners copied: about 169 ns a polygon if all of it were real), also
inside the spread: it cannot be told from it at this sample size. `pc_precise bench` gives the walk's own time without
the game around it.

## What the checks cannot skip

A check that cannot judge fails. `precise_check.py`'s header lists each way a run could leave something out (a run
that stops early, a log without trace lines, a GPU that heard nothing, a lookup that looked nothing up, an "off" run
that counted, a missing picture or hash chain, a table that overflowed, a stage without its line, P1's or P5's table
not found or not agreeing, a Vulkan run that was not on its renderer from its first line to its last); `tests/test_precise_check.py` has a
test for each. `tests/test_pc_precise.py` builds mutants of the sources
and requires each to fail, and requires every kind of polygon class to have occurred in the random streams.
