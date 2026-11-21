# m7-solsw54 r1: bounded matching retries

Base: `6b31b3403`, branch `solsw54`, 2026-11-04.
Result: **0 promoted, 2 fresh misses, 14 untried after measurement/history review**.
All sixteen pool entries remain FUNCTIONAL. Every source trial was restored exactly;
no source, fixture, declaration, symbol, compiler setting or claim row changed.
No permuter, farm test or local pc-test was run.

## Measurement conditions and selection

All pool functions were measured with `tools/diff.py FUNC --nonmatching` against
the current linked ELF, after generating the initially absent expected objects.
The main `actor_anim.c` file uses configured -G32; all pool overlays use -G0.
The sandboxed legacy compiler failed before producing assembly (MASPSX received
no input); successful measurements used approved execution outside the sandbox.
Those setup failures are not source-form results.

Selection was by the smallest differing-line counts after screening the earlier
reports and hard logs. The two zeroes still contain refused devices. The one-line
st19 callback has exhausted callback-local, typed-record, split-flow and goto
forms, and its closer search results use UB or devices. The next entry, st11's
effect initializer, has already had named-byte, memset, zero-image, word-copy,
position-view and fixed-point-view probes. Those forms were not repeated.

Scratch trials used `--nonmatching --by-name` because editing source makes the
normal linked ELF stale. Controls were measured with the same flag, so their
figures are comparable. No scratch figure is claimed as a linked MATCH.

## Fresh misses

### st03: func_8011137C (about 4 active minutes)

Prior: `hard-m7-stagefam5.md`, `hard-m7-stagerule1.md` F129,
`hard-m7-families10.md`, `hard-m7-farmhits14.md`, and prior solsw3/18 reports.
Earlier wider-local, alternate-comparison and unrelated-value-reuse probes were
not repeated. No frame pad was added.

Fresh linked baseline: **25 lines, score 1213, 428/424 B**.
Same-mode by-name control: **23 lines, score 1203, 428/424 B**.

- Read `route->heading` directly at the final snap instead of carrying the narrow
  heading local there: **33 lines, score 1402, 416/424 B**.
- Keep the initial halfword heading, but use a separate full-width refreshed
  target for the four turn arms and their shared snap: **39 lines, score 1467,
  404/424 B**. Every path reaching the snap assigns that target.
- Read the independent route heading before each facing store in all four arms:
  **43 lines, score 2024, 392/424 B**. This is the 11-02 independent-field-read
  ordering case. The existing heading local still serves the gap, comparison
  and final snap; no one-use carry local was added.

All three forms miss and shrink the original 0x48 frame. The first two also
change heading-load/register selection. The actual route-transition siblings
`func_8011121C` and `func_80111524` both have original 0x28 frames; neither covers
the full gap a smaller-frame candidate would need. They were inspected because
they operate on this same route state, not selected by frame size. No union of
siblings or unrelated frame example is used. The original FUNCTIONAL body is
restored byte for byte.

### st11: func_80106E04 (about 1 active minute)

Prior: `hard-m7-famport3.md`, `hard-m7-famport4.md`, `hard-m7-stagefam3.md`,
`hard-m7-retry7b.md`, and `hard-m7-solsw12.md`'s st0a pitch-family retry.
Earlier packing, typed control-pointer, local-vector and width probes were not
repeated.

Fresh linked baseline and by-name control: **101 lines, score 4669, 492/456 B**.
Load the independent `actor->f328` angle before the player-position copy, following
the original read order (11-02 independent-field-read ordering): **101 lines,
score 4669, 492/456 B**. It ties the control. No new pointer, temporary, frame
slot or helper was introduced. Original restored; no unsuccessful family port.

## Full measured pool and prior-attempt boundaries

Sizes are generated/original bytes. A scored-only row is not a fresh source trial.
A zero-line FUNCTIONAL result does not authorize promotion.

| Unit / function | Lines / score | Bytes | Result and remaining boundary |
|---|---:|---:|---|
| main `Actor_bone_pose_build` | 0 / 0 | 512/512 | Untried: unused eight-byte frame pad without one qualifying covering sibling. `hard-m7-mainsecond2.md`, `hard-m7-retry3a.md`, prior solsw10/17. |
| st17 `func_8010787C` | 0 / 0 | 116/116 | Untried: +0x4E0 address survives calls for one pass; D7 remains refused. `hard-m7-families18.md`, `hard-m7-functd7.md`, solsw13. |
| st19 `func_80110630` | 1 / 200 | 148/148 | Untried: jalr argument delay slot. Typed handler/record, callback local, nested/split flow and goto already tried; closer searches need UB/devices. `hard-m7-stagesingle3.md`, `hard-m7-stageasm22.md`, `hard-m7-stageasm41.md`, `hard-m7-retry2a.md`. |
| st11 `func_80106D00` | 16 / 1045 | 276/260 | Untried: byte reset loop and call/base setup. Named-byte, memset, zero-image, word-copy and multi-field position views already tried. `hard-m7-famport4.md`, `hard-m7-stagefam3.md`, prior solsw18. |
| st03 `func_8011137C` | 25 / 1213 | 428/424 | Fresh miss; three forms above, original restored. |
| st11 `func_80106558` | 27 / 2745 | 352/316 | Untried: flag copy/clears and descriptor-load scheduling. Broad/named clears and word copies already logged. `hard-m7-famport4.md`, `hard-m7-stagefam3.md`, `hard-m7-retry7b.md`. |
| st04 `func_80103498` | 38 / 704 | 540/552 | Untried: the matching path still holds the wait-table address across opaque calls for one use; 11-03 D7 ruling. `hard-m7-solsw32.md`, `hard-m7-stagerule1.md` F18. |
| st0a `func_8010AC9C` | 38 / 3595 | 368/316 | Untried: prior real control-array/scale-pair forms reach two substantive lines; the early table-load carry is still refused. `hard-m7-solsw12.md`, `hard-m7-smallasm2.md`. |
| st03 `Stg_intro_step` | 50 / 1073 | 440/472 | Untried: original keeps an always-zero turn register and performs zero arithmetic; this is not the reused-mask exception. `hard-m7-stagefam5.md`, `hard-m7-retry7b.md`, solsw13. |
| st19 `func_8010FCD4` | 72 / 4021 | 384/436 | Untried: older closer form needs parked constants and an unwritten output halfword. No new defined-C route selected. `hard-m7-retry2a.md`, prior solsw4. |
| main `func_80033F04` | 98 / 3498 | 780/696 | Untried: absolute-extern addressing and earlier single-member scalar wrapper device. No D1 approval for this function. `hard-m7-mainsecond4.md`, prior solsw10/17. |
| st11 `func_80106E04` | 101 / 4669 | 492/456 | Fresh miss; independent read order ties baseline, original restored. |
| st0a `func_8010B548` | 101 / 4669 | 492/456 | Untried: pitch family's array copies/call setup and register allocation. Prior real control-view and argument-copy forms logged in `hard-m7-stagefam3.md`, `hard-m7-solsw12.md`. |
| st0a `func_8010B0A8` | 141 / 9750 | 832/716 | Untried: defined vector/callee-array setup. Earlier real control record and direct actual probe/result members remain off. `hard-m7-families5.md`, `hard-m7-famport4.md`, `hard-m7-solsw12.md`. |
| st11 `func_80106964` | 142 / 9750 | 832/716 | Untried: same shooter family; semantic scopes and inline vector bridges already logged. `hard-m7-famport4.md`, `hard-m7-stagefam3.md`, `hard-m7-retry7b.md`. |
| main `func_800329D4` | 474 / 45212 | 2008/1996 | Untried: large unpack/dispatch and register gap, no newly applicable ruling. `hard-m7-mainbig6.md`, `hard-m7-mainrule1.md`, prior solsw10/17. |

## Family boundary

`tools/families.py --json` reported these exact-copy groups. Only the pool members
were eligible for edits. No successful form exists to port; all other members
were left alone.

| Original bytes | Pool members | Other reported members, outside pool |
|---:|---|---|
| 116 | st17 `func_8010787C` | st06 `func_80115F34` |
| 260 | st11 `func_80106D00` | st0a `func_8010B444`, st0c `func_801083C4`, st10 `func_801080E8` |
| 316 | st0a `func_8010AC9C`, st11 `func_80106558` | st0c `func_80107C1C`, st10 `func_80107940` |
| 424 | st03 `func_8011137C` | st05 `func_80123878`, st06 `func_8011FC94`, st08 `func_8010B0A0`, st0c `func_80109974`, st12 `func_80106F28`, st19 `func_8010B64C`, st1b `func_8010A380` |
| 456 | st0a `func_8010B548`, st11 `func_80106E04` | st0c `func_801084C8`, st10 `func_801081EC` |
| 472 | st03 `Stg_intro_step` | st08 `func_80108D18`, st10 `Stg_intro_step`, st12 `func_80105DA0`, st13 `func_80110E1C`, st1b `Stg_intro_step` |
| 552 | st04 `func_80103498` | st03 `func_80108EC0`, st05 `func_8010E73C`, st06 `func_8010A684`, st08 `func_80103ED0`, st12 `func_80102E44` |
| 716 | st0a `func_8010B0A8`, st11 `func_80106964` | st0c `func_80108028`, st10 `func_80107D4C` |

This census groups symbol shapes as well as masked opcodes; older logs name
additional related copies in the 116/552 B behavior families. They also remain
outside scope. No exact-copy group for the other pool functions was reported.

## Disposition

No questions requiring a new ruling. No promotion, fixture retirement or naming
pass is claimed. Existing FUNCTIONAL code and its evidence remain intact.
The report records final checks and the exact reviewed/tested revision.
