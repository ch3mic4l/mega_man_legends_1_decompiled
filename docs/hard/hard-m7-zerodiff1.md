# m7-zerodiff1: the zero-diff FUNCTIONAL functions

Task m7-zerodiff1 r1 (2026-12-16, lane swfix, BASE `356271f19b`). The survey `docs/hard/hard-m7-tailtool1.md` ("Pinned and best
other") gives a masked score of 0 at the project compiler for 17 FUNCTIONAL rows. This log takes each of them, and every other
FUNCTIONAL function whose own comment says it builds byte-identical, and records: the diff now, the rule that holds it, the action,
and the question that would unlock it.

**Result: no tier move.** Every row is held by a ruling that names its device or the function itself; none of the current rules
([P1]-[P5], the FAKEMATCH classes of [P3], RULES-Q1 (a), the PS1-exact pilot [P21]) allows a promotion without a new answer from the
user. Four rows of the survey are already done in the PS1-exact pilot (m7-ps1exact1). One question, ZERODIFF-Q1 below, covers the
other 13 and the three rows (18 to 20) that their own comments bring in: 16 functions.

## Diff now

`tools/diff.py FUNC --unit UNIT --nonmatching` at `28ae2a14e8` (code equal to mml1-1.0 `43be8f0b55`), one MJS job: `261216-183627-226cf7` (code-portable; `ninja` 0, `make expected` 0; 15 rows `MATCH`, row 2 `17 differing lines (score 85)`).
Row 2's 17 lines are the `j` targets of an unlinked object, the count `docs/hard/hard-m7-fableswarm1.md` records for this byte-identical
body ("17 for F088"); no instruction differs otherwise.
The mode compares unlinked objects, so a byte-identical body can still show relocation-only lines (`docs/hard/hard-m7-fableswarm1.md`,
F085 / F088); the survey's score masks them. "Survey" is the tailtool1 masked score at `e686006678`.

## Rows

| # | Function | Unit, file | Bytes | Survey | diff.py now | Device | Holding rule | Action | Unlock |
|---|---|---|---:|---:|---|---|---|---|---|
| 1 | `Stage_effect_pickup_test` | main, `stage_fx.c` | 296 | 0 | MATCH | indexes past the linked tables (`Pickup_amounts`, `Pickup_life_amounts`, `Pickup_reach`) | done: `PS1EXACT(P5 bound-overrun)`, two arms: the PC arm reads the three tables through the RAM image (m7-ps1exact2, ZERODIFF-Q1 (a), `089b14d70e`); held before by: [P5] `bound-overrun` (user 2026-11-01; never FAKEMATCH); FC-Q1 (2026-11-30) | none | - |
| 2 | `Moji_cmd_CE_name_entry` | main, `collide_moji_hud.c` | 1316 | 0 | 17 lines, relocation-only | the `position` read whose value C never uses (a dummy read) | done: `PS1EXACT(P13/M1 dummy read)`, single body (m7-ps1exact2, ZERODIFF-Q1 (a), `6d058de1ab`); held before by: [P13], [M1]; F088-Q1 (a), user 2026-12-06: stays FUNCTIONAL | none | - |
| 3 | `Player_step_request` | main, `request_screen_fx.c` | 704 | 0 | not run | unchecked `u8` index of a four-word table | done: `PS1EXACT(P5 bound-overrun)`, two arms (pilot) | none | - |
| 4 | `Shl05_initialize_shot` | shl_05, `text.c` | 616 | 0 | MATCH | the signed player byte +0x51E indexes the eight-row `D_80089C6C` | done: `PS1EXACT(P5 bound-overrun)`, two arms: the PC arm reads the scale through the RAM image; functest levels -128, -1, 8, 127 added (m7-ps1exact2, ZERODIFF-Q1 (a), `089b14d70e`); held before by: user 2026-11-29: FUNCTIONAL until the 0..7 bound is proved ([P5] `bound-overrun`); the bound is not proved (`docs/hard/hard-m7-fabletest1.md`) | none | - |
| 5 | `Shl09_update_attachment_matrix` | shl_09, `text.c` | 732 | 0 | MATCH | the signed player byte +0x53C indexes three eight-row tables | done: `PS1EXACT(P5 bound-overrun)`, two arms: the PC arm reads the three tables through the RAM image; functest levels -128, -1, 8, 127 added (m7-ps1exact2, ZERODIFF-Q1 (a), `0e47e8e80d`); held before by: the same ruling (user 2026-11-29) | none | - |
| 6 | `Stg_breakable_tip_over` | st00, `ruin_objects.c` | 432 | 0 | MATCH | a `MATRIX` view at +0x18 whose translation overlaps the live heading +0x30 (word stores through `u32 *`), and the frame pad `pad[8]` | [P5] (incompatible view, hand cast), [M34]; group "D1 rotation" of FC-Q1 (2026-11-30: no); `frame-pad` alone would be a [P3] class | none | done: `PS1EXACT(P5/M34/D5)`, single body (`2f005d2986`) |
| 7 | `St04_step_player_message_scene` | st04, `text.c` | 548 | 0 | not run | cast-wide `s32` accesses over byte fields | done: `PS1EXACT(P5/M11/M34)`, single body (pilot) | none | - |
| 8 | `Stg_spawn_player_orbit_shot` | st05, `stage_objects.c` | 368 | 0 | MATCH | three raw stores read back and shifted (D10 stores), raw +0x442 and +0xC4 views | [M1] (a statement order nothing in the logic explains); no [P3] class; group "D10 stores" of FC-Q1 (no) | none | done: `PS1EXACT(M1/D10)`, single body (`77e8f695ce`, P19 plain u32 heading `29c0243524`) |
| 9 | `St05_set_message_value_by_count` | st05, `trial_opening.c` | 204 | 0 | not run | mid-record extern `D_800C1BA0`, frame pad, unchecked index | done: `PS1EXACT(P5/M26/M31)`, single body (pilot) | none | - |
| 10 | `St05_step_message_35` | st05, `timed_trial.c` | 432 | 0 | MATCH | the same mid-record extern `D_800C1BA0` (D8), indexed by the signed byte f0F | [M1] overlapping view (D8); `symbol-view` and `column-view` are scoped to other functions ([P3]) | none | done: `PS1EXACT(M1/D8)`, single body (`5e8038f16f`, PS1 declaration `b311602f17`) |
| 11 | `Stg_linked_slot_create` | st06, `flyers_and_routes.c` | 276 | 0 | not run | slot-table address round trip, cast-word pair stores | done: `PS1EXACT(P13/M27)`, single body (pilot) | none | - |
| 12 | `Stg_init_entry_object` | st0e, `switches_and_objects.c` | 1084 | 0 | MATCH | the word store at +0x28 that also writes the `MATRIX` padding +0x2A..+0x2B; the record converted to the matrix view inside the body; with `pad[4]`, the `D_800C1CA4` address across three calls, the raw +0x2C pointer and the narrow height copy | promoted 2026-11-29 (P-Q1, P-Q2 (b)) and returned the same day (`8dd9382ca4`): "pending a padding-store ruling" (`include/ovl/stgrec.h`, `StgTurnGateMatrixRec`); a hand conversion in a `ps1-split` body is D17 ([P4]) | none | done: `PS1EXACT(M34/P4/D17/D7)`, single body (`14f819a83d`) |
| 13 | `Stg_init_entry_object` | st13, `objects_and_actors.c` | 1084 | 0 | MATCH | as row 12 | as row 12 | none | done: `PS1EXACT(M34/P4/D17/D7)`, single body (`14f819a83d`) |
| 14 | `Stg_init_entry_object` | st14, `stage_objects.c` | 1084 | 0 | MATCH | as row 12 | as row 12 | none | done: `PS1EXACT(M34/P4/D17/D7)`, single body (`14f819a83d`) |
| 15 | `Stg_actor_variant_step` | st13, `objects_and_actors.c` | 2324 | 0 | MATCH | the words at +0x350 and +0x08 with no typed view; `MATRIX` views at +0x228 / +0x268, `StgPos` copies, `*(u16 *)cnt` | devicelint D22 (plain C) and D17 (`ps1-split`), [P4] / [P5]; group "D17" of FC-Q1 (no) | none | done: `PS1EXACT(D22/D17/P4/P5)`, single body (`fe154a9840`) |
| 16 | `Stg_entry_setup` | st1d, `text.c` | 360 | 0 | MATCH | `STAGE_RECT_*`: the game table at its fixed address through a `memmap.h` constant, and a `u32` cast read of byte storage | [M27] (its exceptions name other functions), [P5] cast read | none | done: `PS1EXACT(M27/P5)`, single body (`556c290ee0`) |
| 17 | `Stg_init_object_with_children` | st1d, `gunner_and_patrol.c` | 404 | 0 | MATCH | the pair copy's source as a raw record displacement (`(u8 *)parent + index * 8 + offset`); the typed source misses by one commuted add | RB3 (user 2026-11-29: keep the refusal "P181 raw byte offset"), [M4] | none | done: `PS1EXACT(RB3/M4)`, single body (`af87699a91`) |
| 18 | `Effect_scale_start` | main, `effect_scale_radial.c` | 848 | 212 | MATCH | byte-offset casts outside [P4]; its two copies and matrix reset already go through `PS1_COPY_OVERLAP` / `PS1_SET_BYTES_MATRIX` | done: `PS1EXACT(P4/P5 cast-read)`, single body (m7-ps1exact2, ZERODIFF-Q1 (a), `31c57216fd`); held before by: F066-Q1 (a) and F066FM-Q1 (user 2026-12-05 / 12-06): stays FUNCTIONAL | none | - |
| 19 | `Stage_fade_step` | main, `stage_fx.c` | 1296 | 324 | MATCH | called through `ObjFn`, `void(u8 *)`: the parameter's conversion to the record is a hand cast in a `ps1-split` body (D17); a typed parameter is `incompatible-call` | done: `PS1EXACT(P4/P5 D17)`, single body (m7-ps1exact2, ZERODIFF-Q1 (a), `fffe3ed3e4`); held before by: FP7FIX-Q1 (a) as applied by m7-fp7fixa1fix1 (2026-12-04) | none | - |
| 20 | `Stg_path_mover_step` | st06, `path_movers_and_talkers.c` | 1232 | 304 | MATCH | a local written and never read (D6); its comment cites a historical match at `c0523594d` | group "D6" of FC-Q1 (no); [M37 R2] admits only a typed named aggregate | none | done: `PS1EXACT(D6/M37 R2)`, single body (`b501e55892`) |

Rows 18 to 20 are not survey zeros (the survey scores them 212, 324 and 304; each has a jump table): their own comments claim an
identical or once-identical build, so the brief's last clause ("any other FUNCTIONAL function whose own comment says it builds
byte-identical") brings them in, and `tools/diff.py --nonmatching` gives `MATCH` for all three now. Why the survey's masked score
differs from diff.py on them was not looked into; as the survey says, a zero (or a `MATCH` here) still needs the linked comparison
of the promotion gate (`make check`).

**Rollout (ZERODIFF-Q1 (a), user 2026-12-16 21:34).** The 16 rows take the PS1-exact tier [P21]. m7-ps1exact2 r1 did rows 1, 2, 4, 5,
18 and 19 (their "Holding rule" cells say `done:` with the commit; rows 1 and 4 share the commit `089b14d70e`, a staging slip: its
subject names row 4 only). The three bound rows are two arms: the PS1 arm is the original's unchecked index, the PC arm reads the same
address through the RAM image (`PS1_P(T, PS1_A(table) + offset)`), not a clamp. A comments-only lint repair of rows 1 and 18 followed in
`52507d1f41` (two `/* PS1-layout */` tags on row 1's PC arm, row 18's header comment reworded for the marker lint). The other rows of the ruling belong to the sibling tasks.

## Why nothing moves under the current rules

- **FAKEMATCH ([P1]-[P3])** needs a refused *style-only* device of a listed class, with nothing else in the body. Rows 6 and 12 to 14
  hold listed classes (`frame-pad`, `addr-across-call`, D7, `narrow-latch`) but also an access form [P5] excludes (the overlapping
  `MATRIX` view, the padding store). Rows 8, 10, 16 and 17 have a device with no class (D10 stores, D8, [M27], the RB3 raw offset).
- **`ps1-split` ([P4])** needs every excluded access behind a registered macro and no hand cast: rows 12 to 15 and 19 fail on the
  conversion of the record parameter or on views no macro covers.
- **Bound rows** (1, 4, 5): [P5] `bound-overrun` is never FAKEMATCH. Rows 4 and 5 are lint-clean under the `ps1-split` marker
  (`docs/hard/hard-m7-fabletest1.md`, trial T2) and wait only for the bound; the byte is weapon-slot data the support screen raises,
  and no write path was proved to keep it in 0..7.
- **RULES-Q1 (a)** `self-assign` is scoped to the `Stg_launch_from_third_point` family; no row here has that device.
- **PS1-exact ([P21])** is the tier made for exactly these rows (a byte-identical C form that a rule refuses). TAIL-Q1 (a) opened it
  as a pilot of 5 functions, "no rollout without the user"; four survey zeros (rows 3, 7, 9, 11) are among the five. The rest wait on that rollout.

## ZERODIFF-Q1 (for the user; the orchestrator asks)

The PS1-exact pilot (TAIL-Q1 (a), 2026-12-15; five functions, m7-ps1exact1, merged) is done. Sixteen more FUNCTIONAL rows above
(rows 1, 2, 4, 5, 6, 8, 10 and 12 to 20) already build the original's instructions from
their present C. Roll the tier out to them?

- **(a) Recommended, the default:** yes for the rows of this log: each gets its `PS1EXACT(<rule>)` marker, single-body where the PC
  build already compiles that text, two arms for the bound rows 1, 4 and 5 (the exact index is unsafe natively); functests kept;
  one task, one commit per function or family, the usual gates.
- **(b)** yes for every FUNCTIONAL row with a refused exact form (about 47 more, as m7-tailcensus1 classifies them), these 16 first.
- **(c)** no: the pilot stays at five and these rows stay FUNCTIONAL until a plain or FAKEMATCH form is found.

Narrower answers that would each unlock part of the list without the tier: the padding-store ruling for rows 12 to 14 (admit
`PS1_SET_MATRIX_PAD_WORD` and the `StgTurnGateMatrixRec` view with a typed parameter), and a proof or waiver of the 0..7 bound for
rows 4 and 5.
