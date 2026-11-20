# m7-cgenfam2 r1: the 700, 424 and 720 B codegen families (lane6)

BASE `fafa0e47268bbd71bd9ed95d5c89c0c22684cc31`, no master merge. Comparison modes as in `docs/hard-m7-cgenfam1.md`: **linked** =
`tools/diff.py FUNC --unit U --nonmatching` on a current linked ELF, **by name** = `--by-name --nonmatching` on the edited file. Figures are
differing lines / score / bytes (ours:target where the sizes differ). No form came within 10 lines outside the 700 family, so the permuter
was not run in this task.

## 700 B family (st13 `func_80108090`, st0e `func_8010C968`, st14 `func_80104058`): MATCHING

| Form | st13 linked | Note |
|---|---|---|
| stock FUNCTIONAL C (BASE) | 18 / 95 / 700 | s1/s2 swap: the `s8` skip latch outranks the row pointer (greg dump: latch 13 refs, row 12) |
| field copy duplicated into the 0x20 arm (arm duplication, user 2026-11-02; cross-jumping merges the copies after reload) | 4 / 38 / 700 | row now 14 refs |
| that, declarations `row`, `flags`, `skip` in this order | MATCH | st0e and st14 linked MATCH with the same body (`s32 table`) |
| that with an `s32` latch | 15 / - / 688:700 | the `s8` is needed (formlint NEEDED, commented in the source) |

Commits `82b63d7dd` (MATCHING in all three overlays, functest kept as `st13_Stg_row_spawn_walk`, 24 checks PASS) and `d290152d2`
([sym] rename to `Stg_row_spawn_walk`).

## 424 B family (F129): stays FUNCTIONAL

The permuter's `output-360-1` (14 / 418) gets there with a scoped `{ s32 h = route->heading; facing = h; }` copy in one arm: a copy temp
with no meaning of its own (refused-forms checklist), so it was not taken. Honest forms tried on st03 `func_8011137C`:

| Form | st03 linked |
|---|---|
| stock | 24 / 1208 / 428:424 |
| `facing` reused for the reloaded heading (cgenfam1 seed) | 18 / 1365 / 428:424 |
| `output-360-1` (copy temp, not honest, for reference) | 14 / 418 / 424 (frame 0x40 against 0x48) |
| gap from the fields first, `facing` assigned after `abs` | 15 / 563 / 420:424 |
| arms 1/2 reload into `s16 heading`, gap from `rec->f56`, then `facing = heading` | 18 / 300 / 432:424 (two extra `lhu`; frame right) |
| **the same with `s32 heading` ("Ta")** | **18 / 176 / 424** (an a0/v1 swap in arms 1/2 and the frame: 0x38 against 0x48, two 8 B slots short) |
| Ta with a scoped `s32 h` for the reload | 18 / 176 / 424 |

By name, 62 statement-order and type variants of arms 1/2 (reload target, gap operand, compare operand, where `facing = heading` sits,
`s16`/`s32` heading): best 18 / 176, the rest 290 to 1125. Six `next` local variants (`s16`/`s32`, the new angle stored through a local):
best 18 / 176 (`s16 next`), others 290 to 1490. Reloading the heading before the `f56` store: 24 / 506 to 45 / 1564. A scoped `s16 h`
reload or a `(s16)` cast in arms 1/2: 18 / 176 (frame unchanged, 0x38). Declaration-order sweeps of Ta: no change.

Frame finding: each sign-extension of an `s16` local loaded from memory leaves a dead SImode pseudo in a `(use ...)` after combine
folds the shift pair into `lh`; reload gives it an 8 B slot. The target's two extra slots point at two more `s16` loads than Ta has,
but every form that adds them also adds the `lhu` loads.

Ta on the siblings (by name, each overlay's route type, table and callees): st0c, st12, st1b 18 / 176; st08, st19 22 / 196; st05
24 / 206; st06 not measured (its C reads the route through a raw `u8 *`, no route type). All over 10 lines: no permuter, no carry.

## 720 B family (st08 `func_8010A148`, st05 `func_801214A0`, st06 `func_8011CBE4`): stays FUNCTIONAL

Stock linked: all three 59 / 2175 / 716:720. `output-985-1` differs from its seed in one statement: `dx` is computed into
`route_mode` first and copied (`route_mode = ...; dx = route_mode;`), a reuse of an unrelated variable as a temp (not honest).

| Form (st08) | Linked |
|---|---|
| stock | 59 / 2175 / 716:720 |
| permuter seed (`base.c`) | 100 / 1675 / 712:720 |
| `output-985-1` (variable reuse, reference only) | 95 / 1025 / 712:720 |
| seed with an `s16 dist = distance_sum;` copy for the two compares | 103 / 1545 / 716:720 |
| `output-985-1` with that copy | 104 / 930 / 716:720 |

The `dist` copy gives the target's `move t3,v1` in the delay slot but moves the `pos.z` load and the `+0xCC` address out of the
prologue. Nothing within 10 lines; st05 and st06 keep their stock C (the same 59 / 2175).
