# m7-solsw18 r1: FUNCTIONAL matching retries

Base: `89ed4096a`. All 35 pool entries were measured with their explicit objdiff units and
`tools/diff.py FUNC --unit UNIT --nonmatching`. Compiler settings were unchanged: overlays
and main `stage_choice_setup.c` use -G0; main `nearobj_collide.c` uses -G32.
One retained promotion, one review-demoted retry, two fresh misses, 31 entries without a fresh source-form retry.
No permuter, farm suite or local pc-test was run.

Scratch probes compiled the full FUNCTIONAL translation unit with its configured pipeline,
then used `tools/diff.py`'s comparison against the expected object and current linked ELF.
Those figures can contain relocation/context differences from surrounding FUNCTIONAL code.
A promotion required the normal linked function diff and full-disc `make check` byte proof.
The initially absent expected objects were generated locally. Sandboxed compiler attempts
failed in MASPSX without compiler output; successful measurements used the authorized
outside-sandbox execution path. Neither failure is counted as a source-form result.

## Promoted

### st13: func_8011465C (236 B)

Prior: `hard-m7-stagerule1.md` F499/review dispositions, `hard-m7-retry6a.md`,
`hard-m7-stageasm45.md`, `hard-m7-stageasm51.md`, `hard-m7-devsweep2.md`.
The refused form held a table load across an unrelated step increment in a local.
The new form directly assigns the final countdown, then increments the step; no carried
value is introduced. The moved statements read fields, so the 2026-11-02 field-order
ruling applies: neither reads a field the other writes. The asm reads the final countdown
before changing the step.

- Baseline: 14 differing lines, score 520, 240/236 B.
- Direct countdown store before step increment: scratch MATCH, then linked MATCH and full
  PS1 byte identity. Named counter-field alternative: 1 line, score 200, not retained.
- Conversion: `0bc6bb3f99a30d379c6552cec4b40df03fc63db2`.
- Naming: `201982f1ada931302053bf56f3a5c83d72f9f900`.
- Existing independent `st13_func_8011465C` fixture and registry entry retained unchanged.
- Family siblings outside the pool: st03 `func_80113DB8` (FUNCTIONAL) and st1b
  `func_8010BEBC` (MATCHING). Neither was edited.

## Review-demoted retry: FUNCTIONAL restored

### st1a: St1a_spawn_heading_effects_and_fade (420 B)

Prior: `hard-m7-sw29.md`, `hard-m7-sweep94.md`, `hard-m7-stageasm1.md`,
`hard-m7-stageasm24.md`, `hard-m7-stageasm42.md`, `hard-m7-swfixst1a.md`.
Review round 1 rejected the unused frame local: sp+0x10..0x27 remains unexplained.
`func_80122448` has live VECTOR/SVECTOR locals there, so its frame is not evidence
of the same empty slot and does not cover this gap. The 16-byte `shared_slot`
plus compiler padding was a frame-size device. It has been removed.

- Historical baseline: 31 lines, score 374, 420/420 B, frame 0x38 against original 0x48.
- Rejected slot experiment: 15 lines, score 140; unsigned progressive accumulator: same.
- Replicated-byte multiplication: 18 lines, score 995, 424/420 B; rejected.
- Signed channel locals: 10 lines, score 100. Signed accumulator: 17 lines, score 310.
- Combining lower/middle bits before constructing upper bits: 8 scratch lines,
  score 40; the linked MATCH was rejected by review for its frame-size device.
  The scheduling-only color split is also removed; the original one-line packing
  expression is restored. No new matching form was attempted in this fix round.
- Original conversion `6b9e305101c9a5b3137a1fc0ded1d2477cff9115` is superseded:
  the `89ed4096a` FUNCTIONAL body and `#ifdef NON_MATCHING` / `INCLUDE_ASM`
  wrapper are restored, retaining the readable effect names and behaviour comment
  from naming commit `3d055b47032d99aaaf4a5a8a2cdc89c820e00b22`.
- Existing independent `st1a_St1a_spawn_heading_effects_and_fade` fixture and registry entry retained unchanged.
- No exact-copy family in `tools/families.py`.

## Fresh misses: original FUNCTIONAL source retained

### st0a: func_8010B444

Prior: `hard-m7-stagefam3.md`, `hard-m7-famport3.md`, `hard-m7-famport4.md`,
`hard-m7-stageasm12.md`, `hard-m7-stageasm15.md`, `hard-m7-stageasm44.md`,
`hard-m7-stageasm56.md`, and their linked family histories. Earlier store permutations,
local vector copies and early returns were not replayed.

New forms: a real `StgMove` view for the reset branch's position/fixed-point fields;
and an SVECTOR endpoint pointer formed after the binder call for its three coordinate
reads. Both are legitimate multi-field views without an early single-use address.
Both remain 7 differing lines, score 35, 260/260 B, equal to baseline. The last loads
and stores still use a0 where the original uses s0. No source change retained.
Outside-pool exact copies: st0c `func_801083C4`, st10 `func_801080E8`, st11 `func_80106D00`.

### st0b: func_80117B14

Prior: `hard-m7-stageasm44.md`, `hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`,
`hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md`, `hard-m7-retry7b.md`.
Earlier signed-difference/lazy-gate forms and protected searches were not replayed.
New comparison-value locals explicitly name the boundary/player values independently
for x and z, under the 2026-11-02 independent read-order ruling.

- Baseline: 7 differing lines, score 255, 316/316 B.
- Named comparison values: 5 lines, score 60, 316/316 B (best fresh result).
- Only the above-z player value cached: 13 lines, score 285.
- Switch for the x-kind selection: 7 lines, score 255.
- Player-before-boundary value assignments: 10 lines, score 165, 320/316 B.
- Separate per-axis value locals: 22 lines, score 250, 320/316 B.

No MATCH and no source change retained. No exact-copy family was found.

## Screened entries without a fresh retry

All other 31 entries retain their baseline source. A zero-line FUNCTIONAL score is not
permission to promote a device: st06 `func_80114988` / `func_80105D20` still have unsupported
private frame gaps, and st05 `func_80101420` still has the interior pointer/residue issues.
The one-line st19 entries retain single-use early addresses or the previously searched
callback delay-slot mismatch. st1a `func_80122268` still needs a union of siblings to cover
its larger 40-byte gap, which remains refused. The 24-byte gap of `func_80122A24` is also unexplained; its attempted sibling
justification was rejected in review round 1. Other ranked entries had no new form selected in this
bounded pass. The report gives all 35 baseline measurements and individual dispositions.
