# m7-cgenfam2 r1: the 700, 424 and 720 B codegen families (lane6)

BASE `fafa0e47268bbd71bd9ed95d5c89c0c22684cc31`, no master merge. Comparison modes as in `docs/hard/hard-m7-cgenfam1.md`: **linked** =
`tools/diff.py FUNC --unit U --nonmatching` on a current linked ELF, **by name** = `--by-name --nonmatching` on the edited file. Figures are
differing lines / score / bytes (ours:target where the sizes differ). No form came within 10 lines outside the 700 family, so the permuter
was not run in this task.

**Provenance (m7-cgenfam2fix, review P2).** Every row below is labelled: **stock** = the committed C, linked, at the revision named;
**trial** = a temporary edit, linked, at the revision named (the edit was never committed unless the row says so); **by name, not
linked** = `--by-name` on an edited copy, kept only as a lead and not counted as a measured trial. Figures are lines / score / bytes.
Every pool row's linked stock figure at `0d8c48a56` is in the last table.

## 700 B family (st13 `func_80108090`, st0e `func_8010C968`, st14 `func_80104058`, now `Stg_row_spawn_walk`): FUNCTIONAL

MATCHING in m7-cgenfam2 (`82b63d7dd`), back to FUNCTIONAL in m7-cgenfam2fix (`0d8c48a56`): the match needs a narrow skip latch, and the
target asm shows no width for it (s2 is only set by `addu $zero`, `addiu 1` and the `sltu` result and copied to v0 by `addu`; it is
never stored, loaded or extended: `Stg_row_spawn_walk.s` lines 10, 22-29, 46-71 in each overlay, the same lines in all three). The
narrow-counter ruling needs width evidence, so the `s8` form is a **lead**: kept as the PC body (functest `st13_Stg_row_spawn_walk`, 24
checks PASS), PS1 `INCLUDE_ASM`. A ruling on a narrow latch without width evidence would make all three MATCHING with the committed body.

| Form | Unit | Linked | Provenance |
|---|---|---|---|
| stock FUNCTIONAL C | st13 | 18 / 95 / 700 | stock at BASE `fafa0e47` |
| stock FUNCTIONAL C (the old shared inline) | st0e, st14 | 100 / 4221 / 700 each | stock at BASE `fafa0e47` |
| field copy duplicated into the 0x20 arm (arm duplication, user 2026-11-02) | st13 | 4 / 38 / 700 | trial at `fafa0e47` |
| that, declarations `row`, `flags`, `skip` in this order (`s8` latch) | st13, st0e, st14 | MATCH / 0 / 700 each | trial, committed in `82b63d7dd`; stock MATCH at `0d8c48a56` (PC body) |
| that with an `s32` latch | st13, st0e, st14 | 15 / 1585 / 688:700 each | trial at `d80370f13` (latch type only) |
| that with a `u32` latch | st13, st0e, st14 | 15 / 1585 / 688:700 each | trial at `d80370f13` (latch type only) |
| that with an `int` latch | st13, st0e, st14 | 15 / 1585 / 688:700 each | trial at `d80370f13` (latch type only) |
| that with an `unsigned` latch | st13, st0e, st14 | 15 / 1585 / 688:700 each | trial at `d80370f13` (latch type only) |
| that with a `u8` latch | st13, st0e, st14 | 7 / 1400 / 700 each | trial at `d80370f13` (latch type only) |
| that with a `u16` latch | st13, st0e, st14 | 7 / 1400 / 700 each | trial at `d80370f13` (latch type only) |
| that with an `s16` latch | st13, st0e, st14 | MATCH / 0 / 700 each | trial at `d80370f13` (latch type only; narrow too, no evidence either) |

Commits `82b63d7dd` (MATCHING), `d290152d2` ([sym] rename to `Stg_row_spawn_walk`), `0d8c48a56` (back to FUNCTIONAL, latch comments).

## 424 B family (F129): stays FUNCTIONAL

The permuter's `output-360-1` (14 / 418) gets there with a scoped `{ s32 h = route->heading; facing = h; }` copy in one arm: a copy temp
with no meaning of its own (refused-forms checklist), so it was not taken. Honest forms tried on st03 `func_8011137C`:

| Form | st03 linked | Provenance |
|---|---|---|
| stock | 24 / 1208 / 428:424 | stock at `d80370f13` and `0d8c48a56` |
| `facing` reused for the reloaded heading (cgenfam1 seed) | 18 / 1365 / 428:424 | trial at `d80370f13`'s tree |
| `output-360-1` (copy temp, not honest, for reference) | 14 / 418 / 424 (frame 0x40 against 0x48) | trial at `d80370f13`'s tree |
| gap from the fields first, `facing` assigned after `abs` | 15 / 563 / 420:424 | trial at `d80370f13`'s tree |
| arms 1/2 reload into `s16 heading`, gap from `rec->f56`, then `facing = heading` | 18 / 300 / 432:424 (two extra `lhu`; frame right) | trial at `d80370f13`'s tree |
| **the same with `s32 heading` ("Ta")** | **18 / 176 / 424** (an a0/v1 swap in arms 1/2 and the frame: 0x38 against 0x48, two 8 B slots short) | trial at `d80370f13`'s tree |
| Ta with a scoped `s32 h` for the reload | 18 / 176 / 424 | trial at `d80370f13`'s tree |

**By name, not linked** (leads only, not counted as measured trials; the edited copies were not kept, so they cannot be re-measured
linked one by one): 62 statement-order and type variants of arms 1/2 (reload target, gap operand, compare operand, where `facing = heading` sits,
`s16`/`s32` heading): best 18 / 176, the rest 290 to 1125. Six `next` local variants (`s16`/`s32`, the new angle stored through a local):
best 18 / 176 (`s16 next`), others 290 to 1490. Reloading the heading before the `f56` store: 24 / 506 to 45 / 1564. A scoped `s16 h`
reload or a `(s16)` cast in arms 1/2: 18 / 176 (frame unchanged, 0x38). Declaration-order sweeps of Ta: no change.

Frame finding: each sign-extension of an `s16` local loaded from memory leaves a dead SImode pseudo in a `(use ...)` after combine
folds the shift pair into `lh`; reload gives it an 8 B slot. The target's two extra slots point at two more `s16` loads than Ta has,
but every form that adds them also adds the `lhu` loads.

Ta on the siblings (**by name, not linked**, leads only; each overlay's route type, table and callees): st0c, st12, st1b 18 / 176; st08, st19 22 / 196; st05
24 / 206; st06 not measured (its C reads the route through a raw `u8 *`, no route type). All over 10 lines: no permuter, no carry.

## 720 B family (st08 `func_8010A148`, st05 `func_801214A0`, st06 `func_8011CBE4`): stays FUNCTIONAL

Stock linked: all three 59 / 2175 / 716:720. `output-985-1` differs from its seed in one statement: `dx` is computed into
`route_mode` first and copied (`route_mode = ...; dx = route_mode;`), a reuse of an unrelated variable as a temp (not honest).

| Form (st08) | Linked | Provenance |
|---|---|---|
| stock | 59 / 2175 / 716:720 | stock at `d80370f13` and `0d8c48a56` |
| permuter seed (`base.c`) | 100 / 1675 / 712:720 | trial at `d80370f13`'s tree |
| `output-985-1` (variable reuse, reference only) | 95 / 1025 / 712:720 | trial at `d80370f13`'s tree |
| seed with an `s16 dist = distance_sum;` copy for the two compares | 103 / 1545 / 716:720 | trial at `d80370f13`'s tree |
| `output-985-1` with that copy | 104 / 930 / 716:720 | trial at `d80370f13`'s tree |

The `dist` copy gives the target's `move t3,v1` in the delay slot but moves the `pos.z` load and the `+0xCC` address out of the
prologue. Nothing within 10 lines; st05 and st06 keep their stock C (the same 59 / 2175).

## Pool dispositions: linked stock at `0d8c48a56` (m7-cgenfam2fix)

Each pool row's disposition cites this linked figure (`tools/diff.py FUNC --unit U --nonmatching`, the committed C, no edit).

| Function | Unit | Bytes | Tier | Linked stock |
|---|---|---|---|---|
| `Stg_row_spawn_walk` (was `func_80108090`) | st13/objects_and_actors | 700 | FUNCTIONAL | MATCH / 0 / 700 |
| `Stg_row_spawn_walk` (was `func_8010C968`) | st0e/switches_and_objects | 700 | FUNCTIONAL | MATCH / 0 / 700 |
| `Stg_row_spawn_walk` (was `func_80104058`) | st14/stage_objects | 700 | FUNCTIONAL | MATCH / 0 / 700 |
| `func_8011137C` | st03/text_8010EC54 | 424 | FUNCTIONAL | 24 / 1208 / 428:424 |
| `func_80123878` | st05/stage_objects | 424 | FUNCTIONAL | 45 / 1957 / 436:424 |
| `func_8011FC94` | st06/flyers_and_routes | 424 | FUNCTIONAL | 30 / 1493 / 420:424 |
| `func_8010B0A0` | st08/walkers_and_painter | 424 | FUNCTIONAL | 41 / 1937 / 436:424 |
| `func_80109974` | st0c/turning_and_leashed_actors | 424 | FUNCTIONAL | 24 / 1208 / 428:424 |
| `func_80106F28` | st12/walker_route_actor | 424 | FUNCTIONAL | 24 / 1208 / 428:424 |
| `func_8010B64C` | st19/proximity_actor_shots | 424 | FUNCTIONAL | 25 / 1213 / 428:424 |
| `func_8010A380` | st1b/route_actor | 424 | FUNCTIONAL | 24 / 1208 / 428:424 |
| `func_8010A148` | st08/walkers_and_painter | 720 | FUNCTIONAL | 59 / 2175 / 716:720 |
| `func_801214A0` | st05/stage_objects | 720 | FUNCTIONAL | 59 / 2175 / 716:720 |
| `func_8011CBE4` | st06/flyers_and_routes | 720 | FUNCTIONAL | 59 / 2175 / 716:720 |

Correction to the m7-cgenfam2 r1 report's summary ("nothing was carried to the siblings"; review P2): the 700 B form was carried from
st13 to st0e and st14 (linked MATCH, rows above), and Ta was tried on six 424 B siblings by name only (leads, not linked). Nothing was
carried to the 720 B siblings; no permuter ran in either task.
