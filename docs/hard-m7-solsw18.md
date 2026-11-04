# m7-solsw18 r1: FUNCTIONAL matching retries

Base: `89ed4096a`. All 35 pool entries were measured with their explicit objdiff units and
`tools/diff.py FUNC --unit UNIT --nonmatching`. Compiler settings were unchanged: overlays
and main `game_8003B5B4.c` use -G0; main `game_8003450C.c` uses -G32.
Two promotions, two fresh misses, 31 entries without a fresh source-form retry.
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
value is introduced. These distinct-field stores are covered by the 2026-11-01 independent
store ruling. The asm reads the final countdown before changing the step.

- Baseline: 14 differing lines, score 520, 240/236 B.
- Direct countdown store before step increment: scratch MATCH, then linked MATCH and full
  PS1 byte identity. Named counter-field alternative: 1 line, score 200, not retained.
- Conversion: `0bc6bb3f99a30d379c6552cec4b40df03fc63db2`.
- Naming: `201982f1ada931302053bf56f3a5c83d72f9f900`.
- Existing independent `st13_func_8011465C` fixture and registry entry retained unchanged.
- Family siblings outside the pool: st03 `func_80113DB8` (FUNCTIONAL) and st1b
  `func_8010BEBC` (MATCHING). Neither was edited.

### st1a: func_80122A24 (420 B)

Prior: `hard-m7-sw29.md`, `hard-m7-sweep94.md`, `hard-m7-stageasm1.md`,
`hard-m7-stageasm24.md`, `hard-m7-stageasm42.md`, `hard-m7-swfixst1a.md`.
The new frame evidence is ONE original sibling: `func_80122448`, also in handler table
`D_80133134`, has a VECTOR at sp+0x10..0x1F and an SVECTOR at sp+0x20..0x27.
It alone covers this function's entire unused sp+0x10..0x27 area. The 16-byte explicit
unused local plus the compiler's existing 8-byte area reproduce that original frame.
This uses the 2026-11-02 original-sibling ruling and satisfies the later single-sibling
clarification; it does not combine siblings. Original evidence was checked in the local
expected disassembly, including the vector argument and the eight-byte stack copy.

- Baseline: 31 lines, score 374, 420/420 B, frame 0x38 against original 0x48.
- Supported sibling slot: 15 lines, score 140; unsigned progressive accumulator: same.
- Replicated-byte multiplication: 18 lines, score 995, 424/420 B; rejected.
- Signed channel locals: 10 lines, score 100. Signed accumulator: 17 lines, score 310.
- Combining lower/middle bits before constructing upper bits: 8 lines, score 40, entirely
  relocation/context differences in scratch. Normal linked diff MATCH and full PS1 byte
  identity establish the promotion. Each local represents actual packed color bits;
  no mode constant is parked in a local. Progressive accumulation also follows the
  2026-11-02 consumed-value reuse ruling.
- Conversion: `6b9e305101c9a5b3137a1fc0ded1d2477cff9115`;
  naming: `3d055b47032d99aaaf4a5a8a2cdc89c820e00b22`.
- Existing independent `st1a_func_80122A24` fixture and registry entry retained unchanged.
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
its larger 40-byte gap, which remains refused. Its gap is different from the fully covered
24-byte area of `func_80122A24`. Other ranked entries had no new form selected in this
bounded pass. The report gives all 35 baseline measurements and individual dispositions.
