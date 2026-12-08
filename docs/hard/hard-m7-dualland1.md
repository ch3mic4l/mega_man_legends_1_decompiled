# m7-dualland1 r1: [M42] dual entries DE1 (st03) and DE3 (st14) landed

Task m7-dualland1 r1 (2026-12-08, lane4, BASE `77e11b3ef4`). Rule [M42] (`docs/lane-rules-promotion.md`), sites in
`config/dualentry.us.yaml`, survey `docs/dualentry-survey.md`. Every build and diff below ran as an MJS job at the named revision.

## DE1: st03 `St03_step_idle` (F140) + `Stg_face_near_obj_step` (F141)

No codegen gap (survey). Landed as the survey's form (ii):
- `St03_step_idle` plain C (the earlier FUNCTIONAL body): 32 B, its `jr` delay-slot `nop` is the entry's first word.
- The D404 body as plain C in the spelling of its MATCHING sibling `St03_step_face_player_and_wait_cue` (`s32 st`, the
  `/* PS1-layout */` sub pointer at +0x348, a two-case `switch (st & 0xFF)` with fall-through): no new typedef. Scratch name
  `St03_face_body` in the code commit, named `St03_step_face_near_object` in the naming pass.
- `PS1_ENTRY_ALIAS(Stg_face_near_obj_step, St03_step_idle, 28, 192, FORWARD(St03_step_face_near_object))`.

Evidence: `make check` at `df20d8a419` (MJS 261208-075654-9202a7 and 261208-081026-61220a): all 251 files byte-identical,
`dualentry: 3 site(s) (2 live, 1 pending)`; at `a7a372fa7a` (MJS 261208-081038-43d76d) the same; `tools/diff.py St03_step_idle`
and `tools/diff.py Stg_face_near_obj_step`: MATCH (MJS 261208-081308-6e5ccb). `tools/diff.py St03_step_face_near_object` answers
"no unit has a function named" (the split has no symbol at D404; diff.py compares it as part of the alias, which MATCHes).

## DE3: st14 `St14_spawn_crossing_fx` (F211) + `St14_stop_at_crossing_fx_tail` (F212)

The gap was the `$s2` copy (12 B: save, copy in the `beqz` delay slot, restore). Each variant: the host as plain C plus the alias
line, `tools/diff.py -G 0 --by-name St14_spawn_crossing_fx` (the alias extends the host's compared extent to 172 B).

Sweep at `a7a372fa7a`, MJS 261208-081308-6e5ccb (sound choice spelt `(k & 1) ? 0x195 : 0x192`):

| Variant | Result |
| --- | --- |
| baseline (no local, the FUNCTIONAL body) | 23 lines (score 1094) |
| `s32 kind; kind = arg;` after the call | 23 lines (1094): cse propagates the copy |
| `u8` / `s8` / `u16` / `s16 kind; kind = arg;` after the call | 16 lines (776) each |
| `u8 kind; kind = arg;`, `&2` also on `kind` | 16 lines (776) |
| `u8 kind = arg;` (initializer) | **3 lines** (210): only the branch sense of the sound choice (`beqz` vs `bnez`) |
| `u8 arg` parameter, no local (and `s8 arg`) | 3 lines (210), the same branch sense (needs the callers' prototype changed: not taken) |
| `u8 arg` parameter + `s32` / `u8` local | 24 / 25 lines |

Sweep 2 at `a7a372fa7a`, MJS 261208-081721-5ece25, all with `u8 kind = arg;`:

| Sound choice | Result |
| --- | --- |
| `!(kind & 1) ? 0x192 : 0x195` | **MATCH** (taken) |
| `((kind & 1) == 0) ? 0x192 : 0x195` | MATCH |
| `if (!(kind & 1)) id = 0x192; else id = 0x195;` | MATCH |
| `id = 0x195; if (!(kind & 1)) id = 0x192;` | MATCH |
| `if (kind & 1) id = 0x195; else id = 0x192;` | 3 lines |
| `((kind & 1) != 0) ? 0x195 : 0x192` | 3 lines |

The prep note expected the copy to be a statement after the call and an initializer to place it before the `jal`; measured, the
initializer form is the one that keeps the copy after the call (in the `beqz` delay slot), and the statement form does not.

Landed: `St14_spawn_crossing_fx` plain C, `PS1_ENTRY_ALIAS(St14_stop_at_crossing_fx_tail, St14_spawn_crossing_fx, 116, 56, STOP)`
replacing the FUNCTIONAL stub and its `INCLUDE_ASM`. F212 has no tier of its own: it counts with its owner F211 ([M42]).

PC side: the STOP arm reports `st14:St14_stop_at_crossing_fx_tail` through `pc_hook_stale_tail_entry`; the earlier stub reported
`st14:func_8010D9F8` with the address 0x8010D9F8. `pc_missing_stop` reads the address only from a `func_` name, so st14's report
now shows `0x00000000`. The functest `st13_st14_func_8010D9F8.c` checks the new name and that address field; giving
`pc_hook_stale_tail_entry` the address (a lookup from the symbol tables) is a possible follow-up outside this task's claim.

## Tooling found on the way: `tools/diff.py` and a FORWARD target

`tools/formlint.py --range` failed its baseline on `St03_step_face_near_object` (47 differing lines, MJS 261208-095309-80be24):
`alias_extents` gave the target its expected extent, but asm-differ dumps a function from its own label, and the split never
named D404, so the expected dump was empty; `tools/diff.py St03_step_face_near_object` also answered "no unit has a function".
Fixed in `tools/diff.py` (d092e2e935, af604bfce1): the expected side of a target is dumped from the split symbol holding its start
and trimmed to it (`trim_dump(..., from_label=True)`), and the unit lookup (`has_function`) accepts a name the built object's
alias places on the expected side. Tests in `tests/test_diff.py`. At af604bfce1 (MJS 261208-104345-4bf2bc): the five diffs MATCH,
formlint clean over the range.
