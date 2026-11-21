# m7-solsw57 r1: bounded MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`, branch `solsw57`.
Result: **0 promoted / 3 fresh misses / 13 untried beyond measurement and
history screening**. All sixteen pool entries remain FUNCTIONAL, with their
original guards, bodies, declarations, fixtures, comments and names. No source
trial was installed. No compiler setting, claims row or other lane was changed.
No permuter, farm test or local pc-test ran.

## Measurement method

All sixteen entries were measured with `tools/diff.py FUNC --nonmatching`;
the ambiguous `func_80103A74` uses `--unit st0f/text`. Main's
`game_80037534.c` uses configured `-G32 -O2`; all three overlay files use
configured `-G0 -O2`. Neither optional D1 probe belongs to this pool, so neither
was exercised. Missing expected objects were generated with `make expected`.
The legacy compiler produced no assembly in the sandbox; approved execution
outside it produced the measurements. Setup errors are not source-form scores.

Fresh probes compile a temporary copy of the translation unit with only the
selected FUNCTIONAL group enabled, leaving the other groups as assembly. They
use the configured pipeline, current linked ELF and original symbol definitions.
This avoids attributing whole-file NON_MATCHING section/relocation display changes
to a candidate. Census and isolated figures are reported separately. Scratch
copies for `func_8003A264` repeat its existing canonical extern declarations,
which otherwise live inside a disabled neighboring group. Failed scratch
declaration preparations and an initially signed scene-byte snapshot are excluded;
the accepted scene-byte measurements preserve the original unsigned load.

## Fresh misses

### Camera_move_start_scene_hold (about 1 active minute)

Read first: `hard-m7-devsweep1.md`, `hard-m7-retry10a.md`,
`hard-m7-lastasm2.md`, and prior solsw15/24/37/41 records. The previous named
mark/zero-index and two-byte typed-view forms were not repeated. The isolated
original scores zero but retains the expressly refused zero-index/parked-constant
form; it is only a control, never a promotion.

Two new forms remove both device locals. One reads both original scene bytes
before writing either hold byte, then writes the saved words. The other writes
each saved word directly before setting the two hold bytes. Both explicitly
zero-extend the signed-declared phase byte to preserve the asm's unsigned load.
These are independent field-read/store reorderings (11-01/11-02), with no moved
read crossing a write to its own field and no intervening call.

| Isolated form | Lines / score | Bytes, generated/original |
| --- | ---: | ---: |
| Original control, contains refused devices | 0 / 0 | 80/80 |
| Both unsigned snapshots before hold stores | 8 / 240 | 80/80 |
| Save words directly before hold stores | 8 / 240 | 80/80 |

Both miss. The separate scene-mode address formation and the phase-store
constant/register choice remain different. Original source remains unchanged.

### func_80039E50 (about 1 active minute)

Read first: `hard-m7-card-t9zy.md`, `hard-m7-mainrule1.md`,
`hard-m7-mainnear1.md`, and prior solsw24/41. Earlier CameraWork retyping and
initialization-grouping probes were not repeated.

The first fresh form reuses the current-value scalar for the follow-distance
load/store before assigning its later yaw value. Its first value is fully
consumed before reassignment (11-02 consumed-local reuse); no value is explicitly
carried over an unrelated store. The second groups the three independent target
coordinate stores before the yaw/pitch initialization (11-01/11-02 independent
stores and field reads). All fields are distinct and there is no call.

| Isolated form | Lines / score | Bytes, generated/original |
| --- | ---: | ---: |
| Original control | 8 / 140 | 348/348 |
| Consumed follow-distance/yaw local reuse | 33 / 1470 | 348/348 |
| Target x/y/z before yaw/pitch initialization | 44 / 2145 | 348/348 |

Neither improves the control. The original follow-distance load is still
scheduled ahead of the two 0x200 stores. No carry temporary, barrier, constant
local or alternative global declaration was installed.

### func_8003A264 (about 1 active minute)

Read first: `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`, and prior
solsw24/41. The previously logged explicit shorter-arc arithmetic is a control,
not a fresh result. New forms build on that control: reuse the fully consumed
follow-distance scalar for current yaw, or put the goal assignment in both
complete shorter-arc arms instead of sharing it before the branch. These use
11-02 consumed-local reuse and complete-arm duplication respectively.

| Isolated form | Lines / score | Bytes, generated/original |
| --- | ---: | ---: |
| Original control | 9 / 495 | 336/336 |
| Known explicit shorter-arc control | 5 / 75 | 336/336 |
| Consumed follow-distance/yaw local reuse | 28 / 1065 | 336/336 |
| Goal assignment in both complete arms | 16 / 420 | 344/336 |

Both fresh forms lose to the earlier control. The source-distance load/0x200
store scheduling remains unresolved. Original source remains unchanged.

## Measured pool and history screen

Entry figures use whole-file NON_MATCHING. A zero still needs an allowed form.
The thirteen untried entries received measurement and history/source inspection,
not a fresh conversion form. Their active attention was less than one minute
each, apart from shared setup. The three fresh misses are detailed above.

| Unit / function | Entry lines / score | Bytes | Disposition and earlier boundary |
| --- | ---: | ---: | --- |
| main `func_80037CD8` | 0 / 0 | 648/648 | Untried: refused per-iteration invariant recomputation remains. `hard-m7-mainrule1.md` r2; prior solsw15/24/41. |
| st02 `func_80105AB8` | 0 / 0 | 368/368 | Untried: private unused frame pads without a single covering original sibling. `hard-m7-retry10b.md`; prior solsw20/52. |
| main `func_80038370` | 2 / 10 | 308/308 | Untried: private sp+0x10..0x6F gap. `hard-m7-mainsecond1.md`; prior solsw15/24/41. The related camera builder `func_80037FB4` has only a 0x40 frame, so cannot cover it. |
| main `func_80039B80` | 4 / 20 | 36/36 | Untried: zero needs the parked-1 device; plain return/switch/unsigned-test/consumed-local forms already tried. `hard-m7-retry10a.md`; prior solsw24. |
| main `Camera_move_start_scene_hold` | 6 / 30 | 80/80 | Fresh miss above; isolated device-free best 8 / 240. |
| st12 `func_801019EC` | 23 / 313 | 284/284 | Untried: private sp+0x10..0x1F gap; no single covering original sibling. `hard-m7-stagesingle2.md` r4/r5; prior solsw22/52. |
| main `func_80039E50` | 25 / 505 | 348/348 | Fresh miss above; original isolated 8 / 140 remains best. |
| main `func_8003A264` | 28 / 590 | 336/336 | Fresh miss above; previously logged isolated 5 / 75 remains best. |
| st12 `func_80102E44` | 38 / 704 | 540/552 | Untried: wait-table address survives opaque calls for one use; the 11-03 loads-only ruling excludes addresses. `hard-m7-stagerule1.md`, `hard-m7-solsw32.md`; prior solsw22/25/52. |
| st0f `func_80103A74` | 40 / 1623 | 452/436 | Untried: older matching form needs a one-field tail pointer across calls; no second honest field use. `hard-m7-stagesingle2.md`, `hard-m7-retry5a.md`; prior solsw22/33/52. |
| main `Camera_reverse_transition` | 67 / 5665 | 316/316 | Untried: vector copies and initial load/store scheduling; typed camera/vector and snapshot forms already logged. `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`; prior solsw24/41. |
| main `Camera_run_queued_command` | 68 / 5615 | 256/288 | Untried: switch/copy-loop shape and original jump-table alignment. `hard-m7-mainsecond1.md`, `hard-m7-mainrule1.md`; prior solsw24/41. No D1 or padding workaround. |
| main `func_80038648` | 86 / 3778 | 628/588 | Untried: closer forms use refused scalar-array aliases; negative table base is not a promotion form. Prior solsw24/41; `hard-m7-farmhits26.md`. |
| main `func_80037FB4` | 106 / 6176 | 908/880 | Untried: defined vector/matrix copies, trig and shift allocation; complete-copy/per-use shift forms already measured. `hard-m7-mainuntried3.md`, `hard-m7-mainretry4.md`; prior solsw24/41. |
| main `func_8003A918` | 122 / 8694 | 808/780 | Untried: normal/scaling allocation; maximum-component and loop forms already tried. `hard-m7-mainuntried2.md`, `hard-m7-mainretry4.md`; prior solsw24/41. |
| main `func_80038894` | 209 / 2185 | 2628/2616 | Untried: original blend passes an unwritten fourth vector word; defined C supplies zero. Callee/codegen and allocation remain. Prior solsw24/41. |

## Family boundary and disposition

Live `tools/families.py --json` reported 1,102 families. Only the 552-byte idle
chooser contains a pool member: st12 `func_80102E44`. Its other members are
st03 `func_80108EC0`, st04 `func_80103498`, st05 `func_8010E73C`,
st06 `func_8010A684`, st08 `func_80103ED0`, st0a `func_80105D54`,
st0b `func_801085DC`, st0c `func_80103FF4`, st0d `func_80106708`,
st0f `func_801022B0`, st10 `func_80103674`, st11 `func_80102930`,
st13 `func_8010A250`, st19 `func_801021B0`, st1a `func_8010A87C`,
st1b `func_80103820`, and st1c `func_80101724`. All are outside the pool;
no successful form exists to port and none was edited.

No new ruling question, promotion, fixture retirement or naming pass is claimed.
The fresh bounded forms miss, and the remaining close entries have exhausted or
expressly refused forms. Conversion work ended before the 03:35 PST cutoff.
