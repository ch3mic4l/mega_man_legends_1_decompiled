# m7-d16macros1: the four-field and computed-pair macros, a measured trial, the sweep plan

Task m7-d16macros1 r1 (lane6), from `769b8f98b`, no master merge. The user's rulings of 2026-11-10 (`docs/lane-rules.md`, "User 2026-11-10"):
a named four-field macro for a **constant** word over 3 or 4 adjacent fields (classes C-wide, C-prim where constant), and a named macro that
stores a **computed** value over a pair of adjacent fields (classes E, C-wide-computed where the target is a pair). Classes as in
`docs/hard/hard-m7-d16study1.md`, "Step 1".

## The macros (`include/ps1ops.h`; stage names `STG_...` in `include/ovl/stgrec.h`)

| Macro | Fields (address order) | Values | PS1 (also PERMUTER, M2CTX) | PC |
|---|---|---|---|---|
| `PS1_SET_BYTE_QUAD(f0, f1, f2, f3, v0, v1, v2, v3)` | 4 bytes | 4 constants | one word store, each value masked to 8 bits | 4 plain stores |
| `PS1_SET_HALF_BYTE_BYTE(h0, b2, b3, v0, v2, v3)` | halfword, byte, byte | 3 constants | one word store | 3 plain stores |
| `PS1_SET_BYTE_BYTE_HALF(b0, b1, h2, v0, v1, v2)` | byte, byte, halfword | 3 constants | one word store | 3 plain stores |
| `PS1_SET_HALF_PAIR_WORD(lo, hi, word)` | 2 halfwords | any value | `*(u32 *)&lo = (u32)(word)` | `word` once into a temporary, low half to `lo`, high half to `hi` |
| `PS1_SET_BYTE_PAIR_HALF(lo, hi, half)` | 2 bytes | any value | `*(u16 *)&lo = (u16)(half)` | the same, 8-bit halves |

**The three-field shape.** A word over a halfword and two bytes (st0b `func_80114A14`, `func_80114B44`: `f20` s16, `f22`, `f23`) gets its own
macro instead of the four-byte one: naming the halfword as two bytes would invent two fields the record does not have, and one macro that took the
word whole would hide which value goes to which field. Each shape names its real fields and gives each its own value; the macro's name says the
widths in address order, so the PS1 side knows the shifts and devicelint can check them against the layout. `BYTE_BYTE_HALF` has no game site
today; it is there so the other order does not need a new ruling.

**Limits** (in the header comment; devicelint D16 checks them): real named fields of one base, adjacent in address order with no padding, the first
aligned to the store's width, no field named twice, a base without side effects (the PC form evaluates it once per field); the four-field macros
take constants only. The computed value is evaluated exactly once on both builds.

**Tests.** `tests/test_ps1_macro_identity.py`: 9 cc1 identity pairs (each macro against the cast store it replaces: a zero and a mixed quad, a
negative byte, both three-field shapes, the computed pairs from a variable, `PS1_A`, a field read and `rand()`). `tests/test_ps1ops_pc.py`: a host
program built `-DVERSION_PC` checks the stored bytes equal the PS1 word or halfword (little-endian), that a computed value is evaluated once, and
that the bytes around the fields are untouched.

## Tools

- `tools/devicelint.py`, D16: every named field-store macro call (the 2026-11-08 pairs too) is checked against the limits above. Over the whole
  tree (`--tree src/main src/ovl src/logo`) the existing pair-macro calls give no finding. `--classify` now prints, besides the class A call,
  the four-field call for a C-wide / C-prim constant, the computed-pair call for an E store, and `by hand: why` where none can be written.
- `tools/formlint.py`: the new macros' field arguments are stores (`LVALUE_MACROS`), so a pair written twice is no reread finding; the value
  argument stays a read.
- r2 (review P1): a call that names an array element is no longer skipped. Each argument is resolved on its own (an element by its constant
  indices, each within its own bound) and checked like the scalar fields: no pad member (a store into padding is refused, 2026-11-10), the
  macro's widths, adjacent in address order, the first aligned. Array elements are allowed in a `MATRIX` only (any other array is class B), and a
  call the lint cannot resolve (unknown record, variable index, unknown bounds) is refused. Over the whole tree the output is unchanged (846
  lines): the 5 array-argument calls in MATCHING code (shl_09 `func_800D8F50` x4, st1a `func_80121164`) are real adjacent MATRIX pairs.
- r2 (review P2): the PC forms of the two computed-pair macros pass the value and the fields' addresses to an inline function (a field of
  another width does not compile), so the macro declares no identifier a caller's name could collide with. `tests/test_ps1ops_pc.py` covers
  a caller's `ps1_word_` / `ps1_half_` in the value and as a field base, and the helpers' parameter names as caller names.

## Trial

77 sites in 25 files (16 overlays and main), every site in a function that was MATCHING and stays MATCHING. Per site: the macro in, `nice ninja`,
`tools/diff.py FUNC --unit UNIT` against the linked ELF (by address); then `make check` byte-identical over each file's commit. **No miss**, so
the miss table is empty.

| Class | Value kind | Sites | MATCH |
|---|---|---|---|
| C-wide | constant | 25 | 25 |
| C-prim | constant | 1 | 1 |
| E | variable | 18 | 18 |
| E | word arithmetic or compound expression | 9 | 9 |
| E | field read | 9 | 9 |
| E | address (`PS1_A`) | 8 | 8 |
| E | `rand()` | 7 | 7 |
| **all** | | **77** | **77** (100 %) |

| File | Sites | Classes and value kinds | Functions |
|---|---|---|---|
| `main/collide_moji_hud.c` | 1 | C-prim 1 | `Map_draw_marker_frame` |
| `ovl/shl_02/text.c` | 3 | field 2, var 1 | `func_800D8C4C` |
| `ovl/shl_08/text.c` | 1 | field 1 | `Shl08_initialize_homing_shot` |
| `ovl/shl_0b/text.c` | 1 | var 1 | `Shl_initialize_timed_effect` |
| `ovl/shl_0c/text.c` | 1 | var 1 | `Shl_initialize_player_bound_effect` |
| `ovl/shl_0d/text.c` | 1 | var 1 | `func_800D8AB8` |
| `ovl/st00/text_80102C9C.c` | 4 | addr 1, rand 1, var 2 | `func_80104078`, `func_80104544`, `func_801045EC`, `func_80104864` |
| `ovl/st04/text.c` | 2 | C 1, rand 1 | `func_80101C1C`, `func_801055F0` |
| `ovl/st05/text.c` | 7 | C 7 | `func_80101330`, `func_801019DC`, `func_80101A70`, `func_80101C24`, `func_801024FC`, `func_80102AA8` |
| `ovl/st05/text_8010AECC.c` | 1 | rand 1 | `func_8010C37C` |
| `ovl/st05/text_80113E6C.c` | 5 | field 2, rand 1, var 2 | `func_80116380`, `func_801167C0`, `func_80116B70` |
| `ovl/st06/text.c` | 5 | C 5 | `func_80100804`, `func_8010130C` |
| `ovl/st09/text.c` | 8 | addr 6, field 1, var 1 | `func_801017F0`, `func_80101C3C`, `func_80101EA8`, `func_80102844`, `func_80102B4C`, `func_80102F30`, `func_801031E8` |
| `ovl/st09/text_801059D4.c` | 2 | rand 2 | `func_80107E54`, `func_8010870C` |
| `ovl/st0c/text.c` | 2 | C 2 | `func_80100168` |
| `ovl/st10/text.c` | 2 | C 1, rand 1 | `func_80100C10`, `func_80104EC4` |
| `ovl/st10/text_80108C68.c` | 11 | arith 2, field 3, var 6 | `Stg_shot_init`, `func_80108FC4`, `func_8010988C`, `func_801098FC`, `func_80109AA8`, `func_80109E50`, `func_8010AC08`, `func_8010B3A4` |
| `ovl/st10/text_8010C1E8.c` | 7 | addr 1, arith 5, var 1 | `func_8010C4F0`, `func_8010D410`, `func_8010D818`, `func_8010DC1C` |
| `ovl/st14/text_80108290.c` | 2 | arith 2 | `func_8010B98C`, `func_8010C068` |
| `ovl/st15/text.c` | 3 | C 3 | `func_801008BC`, `func_80100B34` |
| `ovl/st17/text_8011552C.c` | 3 | C 3 | `func_80116B04`, `func_80117CEC`, `func_80118CD0` |
| `ovl/st19/text_8010F628.c` | 1 | C 1 | `func_801103DC` |
| `ovl/st1b/text.c` | 1 | C 1 | `func_80101CB0` |
| `ovl/st1b/text_801022D4.c` | 1 | C 1 | `func_801022D4` |
| `ovl/st1b/text_80109988.c` | 2 | var 2 | `func_8010A1A8`, `func_8010A220` |

**Evaluation order never forced a shape.** On the PS1 the computed-pair macros expand to the very store they replace
(`*(u32 *)&lo = (u32)(value)`), so cc1 sees the same tree whatever the value is: a call (`rand()`), a field read, an address. Nothing had to be
moved into a local first. On the PC the value is read once into a temporary before the field stores, which is the order C gives the cast store too.

**What the trial changed besides the store.** A `/* PS1-layout */` tag on a macro line went away where the line no longer has byte-offset
arithmetic (70 lines; the decomp lane's A1 sweep did the same), and `/* PS1-layout: X */` kept its text `X`. Two lines keep the tag: st10
`func_8010D410`'s values still read `*(s32 *)((u8 *)record + 0x48)` (word reads stay until per-kind record types, 2026-11-10).

**Lints over the range.** `devicelint --range` lints whole functions, so the trial's functions brought their other D16 sites with them:
33 class A sites (A1 11, A2 20, A-neg 2) in 9 files took the 2026-11-08 pair macros the classifier writes (all MATCH, one commit per file).
The 11 left (4 C-wide compound, 7 C-wide-computed) have no allowed form and stay as they are (no tier change, per the brief). `formlint
--range` found 28 PLAIN MATCHES in 10 of the trial's functions (applied, all MATCH) and 11 NEEDED sites in 6, now commented with their
figures; `extentlint` one `player[0]` for `PL_WORK.f00` (st19 `func_801103DC`, fixed).

**Measuring note.** `tools/diff.py` after a one-object `ninja` compares relocations by name (the linked ELF is stale), and 13 sites read as
misses that way, all with the same lines on the untouched baseline. Rebuilt with a full `nice ninja` (the ELF relinked), all 13 MATCH. A sweep
should build the whole target, not the object alone.

**Observation for the user.** Six C-wide constants are counters, not four bytes: st04 `func_80101C1C` and st10 `func_80100C10` set f0C..f0F to
0xA and later `-= 1` the word (C-wide compound, by hand), st1b `func_80101CB0` / `func_801022D4` set 0x32 / 0x14 ("a countdown word at 0x0C").
The ruling covers the constant store; the macro names four byte fields that act as one word in those object kinds.


## Sweep plan

From `tools/devicelint.py --classify` at the trial's last commit. The remaining sites with a macro call: **267** (164
`STG_SET_HALF_PAIR_WORD`, 52 `STG_SET_BYTE_PAIR_HALF`, 47 `STG_SET_BYTE_QUAD`, 2 `STG_SET_HALF_BYTE_BYTE` (st0b), 2 `PS1_SET_BYTE_PAIR_HALF`
(shl_09)). Groups are whole overlays, so they share no file. Branch overlaps are `git diff --name-only master...<branch>` for `farmhits`,
`swfix`, `decomp`, `lane3`, `lane4` on 2026-11-10: sweep those files after that branch merges, or expect routine conflicts.

- **Group 1: 90 sites in 32 files (56 in files another branch changes)**: shl_09 (1 files, 0 C + 2 E), st04 (1 files, 0 C + 4 E), st06 (10 files, 15 C + 14 E), st08 (4 files, 0 C + 15 E), st0d (2 files, 2 C + 4 E), st10 (1 files, 2 C + 1 E), st14 (5 files, 3 C + 5 E), st17 (5 files, 2 C + 11 E), st1d (3 files, 0 C + 10 E)
- **Group 2: 89 sites in 22 files (82 in files another branch changes)**: st02 (2 files, 0 C + 6 E), st05 (5 files, 4 C + 18 E), st0a (3 files, 4 C + 10 E), st0c (2 files, 2 C + 9 E), st11 (2 files, 2 C + 6 E), st13 (3 files, 0 C + 6 E), st15 (1 files, 0 C + 1 E), st16 (1 files, 0 C + 3 E), st19 (3 files, 0 C + 18 E)
- **Group 3: 88 sites in 28 files (76 in files another branch changes)**: st00 (3 files, 2 C + 15 E), st03 (3 files, 0 C + 8 E), st09 (5 files, 1 C + 9 E), st0b (3 files, 6 C + 9 E), st0e (3 files, 2 C + 3 E), st12 (3 files, 0 C + 7 E), st1a (6 files, 2 C + 20 E), st1b (2 files, 0 C + 4 E)

| File | Sites | Branch that changes it |
|---|---|---|
| `st00/scene_actors.c` | 2 | lane3 |
| `st00/ruin_objects.c` | 13 | lane3 |
| `st02/opening_flight_scene.c` | 2 | swfix |
| `st02/flight_motion.c` | 4 | swfix |
| `st03/near_actors.c` | 1 | swfix |
| `st03/leash_objects.c` | 1 | swfix |
| `st03/walkers.c` | 6 | swfix |
| `st04/awards.c` | 4 | swfix |
| `st05/roamers_and_spawns.c` | 2 | farmhits |
| `st05/near_actors.c` | 2 | swfix |
| `st05/vertical_scene_actors.c` | 1 | decomp |
| `st05/stage_objects.c` | 15 | lane3 |
| `st05/tossed_object.c` | 2 | farmhits |
| `st06/flag_steps_and_scene_slots.c` | 3 | decomp |
| `st06/path_movers_and_talkers.c` | 1 | decomp |
| `st06/flyers_and_routes.c` | 10 | lane3 |
| `st08/near_actors.c` | 2 | decomp |
| `st08/walkers_and_painter.c` | 6 | decomp |
| `st08/awards_and_trials.c` | 6 | decomp |
| `st08/puff_and_tile_fx.c` | 1 | decomp |
| `st09/ground_objects.c` | 5 | farmhits |
| `st09/slam_and_throwables.c` | 2 | lane3 |
| `st09/leapers.c` | 1 | farmhits |
| `st0a/woods_scenes_and_hopper.c` | 2 | swfix |
| `st0a/shots_and_particles.c` | 9 | lane3, swfix |
| `st0b/effects_and_shots.c` | 12 | lane3, swfix |
| `st0c/turning_and_leashed_actors.c` | 5 | decomp |
| `st0c/route_and_facing_actors.c` | 6 | decomp |
| `st0d/boat_shop_scenes.c` | 2 | lane4 |
| `st0d/near_actors_and_awards.c` | 4 | lane4 |
| `st0e/ruins_actors.c` | 1 | lane4 |
| `st0e/switches_and_objects.c` | 3 | swfix |
| `st11/npcs_and_shooters.c` | 6 | decomp |
| `st11/sprite_fx_tile_cube.c` | 2 | decomp |
| `st12/near_actor_modes.c` | 1 | swfix |
| `st12/npcs_and_leash_obj.c` | 1 | swfix |
| `st12/walker_route_actor.c` | 5 | swfix |
| `st13/stage_entry_and_ruins_foes.c` | 2 | lane3 |
| `st13/objects_and_actors.c` | 1 | lane4 |
| `st14/stage_objects.c` | 1 | farmhits |
| `st14/boss_and_lake_group.c` | 4 | lane3, lane4 |
| `st16/flight_actors_fx.c` | 3 | farmhits |
| `st17/part_motion_particles.c` | 2 | decomp |
| `st17/glow_sparks.c` | 1 | decomp |
| `st17/point_actors_shots.c` | 8 | swfix |
| `st19/near_actors_and_gun_foes.c` | 4 | decomp |
| `st19/proximity_actor_shots.c` | 9 | decomp |
| `st19/awards_and_effects.c` | 5 | decomp |
| `st1a/main_gate_scenes.c` | 3 | swfix |
| `st1a/ground_actors.c` | 3 | swfix |
| `st1a/boss_and_shots.c` | 6 | swfix |
| `st1a/quad_actors_shutters.c` | 2 | swfix |
| `st1a/effects.c` | 7 | swfix |
| `st1b/leash_obj.c` | 1 | swfix |
| `st1d/key_door.c` | 1 | decomp |

How: take the group's rows from `devicelint.py --classify --tsv --files <overlay dirs>`, put each macro call in place of its store, keep the
right-hand side's own text (and a `PS1-layout` tag only where it still has byte-offset arithmetic), full `nice ninja`, `tools/diff.py`, one
commit per file with `make check` green. The trial ran 77 sites in this way with a scratch driver in about 25 minutes including the commits;
each group is about 1 lane-hour plus review. A committed driver (`--apply` on the classifier, like the A1 rewriter) would make it mechanical:
proposed, not built here.

**No allowed form: 80 sites** (the classifier prints `by hand`), left as they are:
- 43 E and 4 C-wide **compound** stores (`*(u32 *)&r->f44 += K`, `-= 1` on f0C..f0F): a read-modify-write of the word. The macro could
  take `word read + K`, but that keeps a cast word read; the 2026-11-10 ruling leaves word reads as they are until per-kind record types.
- 23 C-wide-computed and 8 C-prim computed stores: a **computed** value over three or four fields (`PS1_A(...)` over fA4..fA7, `(rand() &
  0x1F) + 0x10` over f0C..f0F, primitive colour words in main `func_8005D298` and `Map_backdrop_draw`). The four-field ruling is for constants.
- 2 in main `Island_map_reset` (`step` with `spare1[3]`, `mode, cursor, spare6`): array members in the span, a typing pass (class B in practice).


## Questions for the user

1. The 47 compound stores and the 31 computed stores over three or four fields have no allowed form. Leave them until per-kind record types
   (post-1.0), or rule on a form now (for example the computed-pair macro taking `cast word read + K`)?
2. The counter words at f0C..f0F (six constant sites above, and their `-= 1`): keep the four-byte macro, or wait for the per-kind types?
