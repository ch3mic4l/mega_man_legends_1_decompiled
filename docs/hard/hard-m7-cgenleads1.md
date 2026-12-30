# M7 overlay codegen leads

Base `778b008706220ce5237a7bf43237431e4124bff8`. All eight rows remain FUNCTIONAL. Each measured trial was compiled into its overlay ELF, then compared with `tools/diff.py FUNC --unit UNIT --nonmatching`. The trials were reverted. The baseline figures describe the retained C, including any existing layout assumptions.

## Pool results

| Function | Original bytes | Linked baseline | Sweep at hand-pass close | Remaining gap |
| --- | ---: | --- | --- | --- |
| `shl_0d:func_800D8D08` | 776 | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 4 differing lines, size 768 vs 776 bytes (score 210)` | Both sweep seeds pending. | The current 4-line form is still closest. The remaining changes are two HI/LO hazard nops and the register chosen for the step OR. The earlier hoisted read across a call and constant branches were refused (D7 and the dead-code ruling). See [codegen3](hard-m7-codegen3.md#rows). |
| `st0a:func_8010B444` | 260 | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 6 differing lines (score 30)` | Sweep jobs `p33d5otw` and `p37v1yii` both finished with score `none`. Neither work directory held an improved output. | The target uses s0 as the record base for six tail accesses, while the current C uses a0. The vector copies and named resets added differences. See [codegen3](hard-m7-codegen3.md#rows). |
| `st1a:func_8011C080` | 480 | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 36 differing lines (score 445)` | Sweep jobs `p781nc1m` and `p78kh520` running. | Selecting a default bank and clearing the state with a named byte pair improved this tree from 36 to 29 lines. Codegen3 had a 23-line bank-selection form. The 17-line form parked a constant, which the 2026-11-01 ruling refused. See [codegen3](hard-m7-codegen3.md#rows). |
| `st1a:func_80121968` | 684 | `diff: func_80121968 (st1a/boss_and_shots) (nonmatching): 45 differing lines, size 680 vs 684 bytes (score 2325)` | Both sweep seeds pending. | Grouping signed halfword products in the alternate-kind arm improved this tree from 45 to 39 lines while preserving the logical right shift. Solsw28 previously measured 34 lines. The 2026-10-26 early-address ruling and D7 leave the fabricated +0x88 matrix prefix out. See [solsw28](hard-m7-solsw28.md#fresh-retry-measurements) and [codegen3](hard-m7-codegen3.md#rows). |
| `st00:func_80112568` | 372 | `diff: func_80112568 (st00/ruin_objects) (nonmatching): 26 differing lines, size 376 vs 372 bytes (score 1092)` | No row in the sweep. | Bounds checks, guest address fallback and vector representations cost more instructions. The 2026-10-22 and 2026-10-28 declaration rulings refuse the scalar view of the count array. The earlier close form also left stack residue unresolved. See [stagerule1](hard-m7-stagerule1.md#census) and [codegen6](hard-m7-codegen6.md#linked-comparisons). |
| `st02:func_8010348C` | 360 | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 46 differing lines, size 356 vs 360 bytes (score 3693)` | Sweep jobs `p4erubpn` and `p4jtcjhi` running. | Computing the next entry via the guest cursor preserved the linked result. The target keeps an early counter address under D7. Treating the separate cursor and counter globals as one object was also refused. See [cgen1d](hard-m7-cgen1d.md#retried-and-missed). |
| `st06:func_80103438` | 728 | `diff: func_80103438 (st06/intro_cue_steps) (nonmatching): 47 differing lines, size 708 vs 728 bytes (score 950)` | Both sweep seeds pending. | The target uses two absolute player field addresses alongside a record pointer. The typed player view in `plwork.h` and the 2026-11-04 fixed-address ruling rule out separate symbols or a memmap spelling for those fields. Named timer reset and a byte copy for the timer update left the player scheduling gap. See [codegen3](hard-m7-codegen3.md#rows). |
| `st05:func_80125880` | 980 | `diff: func_80125880 (st05/stage_objects) (nonmatching): 75 differing lines, size 960 vs 980 bytes (score 1281)` | Both sweep seeds pending. | The bounded dispatch and word-read forms stayed off target. Localizing the phase variable yielded 52 lines with a larger linked score than the current form. The 59-line codegen6 form used a named phase-byte address. The frame-only extra locals in prior work had no justified live slot. See [codegen6](hard-m7-codegen6.md#linked-comparisons) and [remb7](hard-m7-remb7.md#id74-func_80125880). |

Sweep evidence comes from `/home/chris/MML1-swfix/.team/permsweep1-results.tsv`. No separate permuter jobs were submitted.

## Linked trials

### shl_0d `func_800D8D08`

| Change | Linked result |
| --- | --- |
| copy clears | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 37 differing lines, size 836 vs 776 bytes (score 2520)` |
| tail index at use | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 38 differing lines, size 836 vs 776 bytes (score 2525)` |
| bitwise offsets | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 39 differing lines, size 836 vs 776 bytes (score 2540)` |
| countbybits | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 46 differing lines, size 848 vs 776 bytes (score 3835)` |
| narrow tail offset | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 37 differing lines, size 836 vs 776 bytes (score 2520)` |
| local tail start | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 37 differing lines, size 836 vs 776 bytes (score 2520)` |
| store clears together | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 34 differing lines, size 824 vs 776 bytes (score 2500)` |
| declared width and color | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 53 differing lines, size 824 vs 776 bytes (score 3280)` |
| bounded beam byte view | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 54 differing lines, size 844 vs 776 bytes (score 3505)` |

### st0a `func_8010B444`

| Change | Linked result |
| --- | --- |
| named reset and vector copy | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 23 differing lines, size 228 vs 260 bytes (score 2435)` |
| nonzero kind arm first | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 28 differing lines, size 224 vs 260 bytes (score 2990)` |
| guard return | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 28 differing lines, size 224 vs 260 bytes (score 2990)` |
| copy vector components | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 52 differing lines, size 268 vs 260 bytes (score 4835)` |
| scope effect record | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 52 differing lines, size 268 vs 260 bytes (score 4835)` |
| shift copied coordinates | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 23 differing lines, size 228 vs 260 bytes (score 2450)` |

### st1a `func_8011C080`

| Change | Linked result |
| --- | --- |
| default bank | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 29 differing lines (score 390)` |
| invert bank predicate | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 36 differing lines (score 780)` |
| loop local prefix | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 29 differing lines (score 390)` |
| life bank conditional | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 29 differing lines (score 390)` |
| remainder before prefix | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 45 differing lines (score 845)` |

### st1a `func_80121968`

| Change | Linked result |
| --- | --- |
| group alternate velocity | `diff: func_80121968 (st1a/boss_and_shots) (nonmatching): 39 differing lines, size 680 vs 684 bytes (score 2035)` |
| position before write | `diff: func_80121968 (st1a/boss_and_shots) (nonmatching): 71 differing lines, size 680 vs 684 bytes (score 2995)` |

### st00 `func_80112568`

| Change | Linked result |
| --- | --- |
| extent and packed vector | `diff: func_80112568 (st00/ruin_objects) (nonmatching): 49 differing lines, size 360 vs 372 bytes (score 3462)` |
| extent and signed fields | `diff: func_80112568 (st00/ruin_objects) (nonmatching): 49 differing lines, size 388 vs 372 bytes (score 2665)` |
| extent and count paths | `diff: func_80112568 (st00/ruin_objects) (nonmatching): 49 differing lines, size 360 vs 372 bytes (score 3462)` |

### st02 `func_8010348C`

| Change | Linked result |
| --- | --- |
| next entry by cursor | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 46 differing lines, size 356 vs 360 bytes (score 3693)` |
| exact zero duration | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 56 differing lines, size 372 vs 360 bytes (score 3508)` |
| trigger id local | Compiler rejected a declaration after statements. The C89 version below puts the declaration first and assigns it at the original read. |
| trigger id local c89 | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 46 differing lines, size 356 vs 360 bytes (score 3693)` |

### st06 `func_80103438`

| Change | Linked result |
| --- | --- |
| record timer byte copy | `diff: func_80103438 (st06/intro_cue_steps) (nonmatching): 57 differing lines, size 712 vs 728 bytes (score 1119)` |
| case local player | `diff: func_80103438 (st06/intro_cue_steps) (nonmatching): 79 differing lines, size 752 vs 728 bytes (score 2996)` |

### st05 `func_80125880`

| Change | Linked result |
| --- | --- |
| bounded dispatch and byte copy | `diff: func_80125880 (st05/stage_objects) (nonmatching): 69 differing lines (score 1946)` |
| rotation phase scope | `diff: func_80125880 (st05/stage_objects) (nonmatching): 52 differing lines, size 976 vs 980 bytes (score 1886)` |
| extent predicate inverted | `diff: func_80125880 (st05/stage_objects) (nonmatching): 69 differing lines (score 1946)` |
| bounded dispatch and half pair | `diff: func_80125880 (st05/stage_objects) (nonmatching): 81 differing lines, size 960 vs 980 bytes (score 1706)` |
| cooldown second read (discarded because no intervening operation can change the byte) | `diff: func_80125880 (st05/stage_objects) (nonmatching): 81 differing lines, size 960 vs 980 bytes (score 1706)` |

## Resumed sweep and linked trials

Both completed st02 seeds scored 1940 in the sweep. Job `p4erubpn` wraps the first track's elapsed store through the second track's elapsed calculation in `do { ... } while (0)`. Job `p4jtcjhi` shifts the boundary to start after the first elapsed store and end after the second elapsed store. Neither block has a control-flow purpose. The 2026-11-03 reload-boundary ruling rules out both for this defined-form retry. The sweep scores are permuter scores. The hand comparisons below are linked overlay scores.

| Function | Change | Linked result |
| --- | --- | --- |
| `st0a:func_8010B444` | Copy position pairs with the named split read and pair store | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 48 differing lines, size 228 vs 260 bytes (score 3835)` |
| `st0a:func_8010B444` | Same pair copies, then use the copied destination coordinates | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 45 differing lines, size 228 vs 260 bytes (score 3815)` |
| `st02:func_8010348C` | Compare elapsed and duration as unsigned halfwords, reading the next ID by guest address | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 52 differing lines, size 348 vs 360 bytes (score 4313)` |
| `st02:func_8010348C` | Give each track its own elapsed, cursor, duration and entry declarations | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 52 differing lines, size 348 vs 360 bytes (score 4313)` |
| `st02:func_8010348C` | Resolve each duration read from a guest cursor snapshot | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 53 differing lines, size 352 vs 360 bytes (score 4755)` |
| `st06:func_80103438` | Read the timer through the named split byte read and store its four named lanes | `diff: func_80103438 (st06/intro_cue_steps) (nonmatching): 56 differing lines, size 732 vs 728 bytes (score 1770)` |
| `st06:func_80103438` | Same timer form, with one common state advance for the two successful case-4 paths | `diff: func_80103438 (st06/intro_cue_steps) (nonmatching): 73 differing lines, size 732 vs 728 bytes (score 2540)` |
| `st1a:func_8011C080` | Guard a zero filtered sum or exhausted selection before reading the result table | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 71 differing lines, size 512 vs 480 bytes (score 2280)` |
| `st1a:func_8011C080` | Same guards, with separate indices for filtering and selection | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 69 differing lines, size 512 vs 480 bytes (score 2115)` |
| `shl_0d:func_800D8D08` | Add the in-segment offsets to the aligned segment base, using the declared width and color fields | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 53 differing lines, size 824 vs 776 bytes (score 3280)` |
| `shl_0d:func_800D8D08` | Use signed step products before folding into the unsigned position word | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 53 differing lines, size 824 vs 776 bytes (score 3280)` |
| `st1a:func_80121968` | Name the +0xBC and +0xC8 clear lanes and the +0xAC halfword store in the grouped alternate-velocity form | `diff: func_80121968 (st1a/boss_and_shots) (nonmatching): 39 differing lines, size 680 vs 684 bytes (score 2035)` |
| `st1a:func_80121968` | Join both motion copies after the kind-specific setup | `diff: func_80121968 (st1a/boss_and_shots) (nonmatching): 119 differing lines, size 636 vs 684 bytes (score 12392)` |
| `st00:func_80112568` | Read the tile with the named split halfword-pair read in the bounded queue form | `diff: func_80112568 (st00/ruin_objects) (nonmatching): 48 differing lines, size 360 vs 372 bytes (score 3434)` |
| `st00:func_80112568` | Same tile read, with the queue locals in the enqueue arm | `diff: func_80112568 (st00/ruin_objects) (nonmatching): 48 differing lines, size 360 vs 372 bytes (score 3434)` |
| `st05:func_80125880` | Scope a phase value to each kind arm in the bounded dispatch and named hit-word form | `diff: func_80125880 (st05/stage_objects) (nonmatching): 65 differing lines, size 956 vs 980 bytes (score 1651)` |

The two bank guards define a fallback outside the valid rolls exercised by the fixture. The original behavior on those inputs has no ruling. The guarded trials stayed in scratch. The named st1a motion stores tied the earlier 39-line result, including the same four-byte size gap. None of the resumed trials matched.

## Weight-bank sweep follow-up

Both st1a `func_8011C080` sweep seeds finished with permuter score 120. Job `p781nc1m` assigns an extra choice pointer in the condition and takes the address of `D_80132EC4` before the comparison. The target forms that bank address only on the selected path. Job `p78kh520` also holds that address early and adds a record alias used once and a zero staged in a local before the filtering loop. The 2026-11-02 and 2026-11-03 scheduling rulings rule out copying those devices. Both candidates keep the handwritten state-pair cast store.

| Function | Change | Linked result |
| --- | --- | --- |
| `st1a:func_8011C080` | Use the declared flag field and bounded byte lanes for choice state, with pair stores and a zero-sum guard | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 71 differing lines, size 504 vs 480 bytes (score 2095)` |
| `st1a:func_8011C080` | Share the flag toggle after bank selection | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 76 differing lines, size 508 vs 480 bytes (score 3050)` |
| `st1a:func_8011C080` | Select the bank in three arms and share the flag toggle | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 76 differing lines, size 508 vs 480 bytes (score 3245)` |

The zero-sum fallback remains a scratch trial as above. The best hand score is still 29 lines at 390. The motion sweep jobs `pclbp6l1` and `pclqlxbx` were running when this batch was recorded. The shl_0d, st06 and st05 sweep seeds were pending.

## Final hand forms

Six sweep seeds failed before submitting to the farm. The two seeds each for `shl_0d:func_800D8D08`, `st06:func_80103438` and `st05:func_80125880` reported exit 2 because expected assembly in the sweep worktree was older than `symbols.us.main.txt`. No candidates came from those seeds.

| Function | Change | Linked result |
| --- | --- | --- |
| `st0a:func_8010B444` | Initialize a typed position from each source vector and copy it to the destination | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 84 differing lines, size 412 vs 260 bytes (score 4264)` |
| `st0a:func_8010B444` | Use that typed position to derive the fixed-point coordinates | `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 79 differing lines, size 416 vs 260 bytes (score 5284)` |
| `st1a:func_80121968` | Signed velocity products in the original C order with named lane stores | `diff: func_80121968 (st1a/boss_and_shots) (nonmatching): 45 differing lines, size 680 vs 684 bytes (score 2325)` |
| `st1a:func_80121968` | Also place the independent fixed-point z store before y | `diff: func_80121968 (st1a/boss_and_shots) (nonmatching): 50 differing lines, size 680 vs 684 bytes (score 2485)` |
| `shl_0d:func_800D8D08` | Read the declared width and color fields and clear both words with one byte copy | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 50 differing lines, size 812 vs 776 bytes (score 3540)` |
| `shl_0d:func_800D8D08` | Scope the start and end step declarations to each segment arm | `diff: func_800D8D08 (shl_0d/segmented_beam) (nonmatching): 50 differing lines, size 812 vs 776 bytes (score 3540)` |
| `st02:func_8010348C` | Keep the guest cursor local across each track's backstep and advance | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 47 differing lines, size 320 vs 360 bytes (score 3315)` |
| `st02:func_8010348C` | Express the backstep as an unsigned distance subtracted from the cursor | `diff: func_8010348C (st02/opening_flight_scene) (nonmatching): 47 differing lines, size 320 vs 360 bytes (score 3315)` |
| `st06:func_80103438` | Read and write the timer through named byte lanes | `diff: func_80103438 (st06/intro_cue_steps) (nonmatching): 56 differing lines, size 732 vs 728 bytes (score 1770)` |
| `st06:func_80103438` | Also scope the typed player pointer to the cases using it | `diff: func_80103438 (st06/intro_cue_steps) (nonmatching): 85 differing lines, size 772 vs 728 bytes (score 3702)` |
| `st00:func_80112568` | Compute the queue word's guest address for every index | `diff: func_80112568 (st00/ruin_objects) (nonmatching): 52 differing lines, size 356 vs 372 bytes (score 3002)` |
| `st05:func_80125880` | Fetch the dispatch handler by guest address and use named hit-status lanes | `diff: func_80125880 (st05/stage_objects) (nonmatching): 78 differing lines, size 960 vs 980 bytes (score 1301)` |
| `st05:func_80125880` | Also keep the phase and sound local to each kind arm, with playback in each arm | `diff: func_80125880 (st05/stage_objects) (nonmatching): 61 differing lines, size 972 vs 980 bytes (score 1586)` |
| `st1a:func_8011C080` | Read the random halfword through its two named array lanes and reuse the selected weight | `diff: func_8011C080 (st1a/foe_combat) (nonmatching): 41 differing lines, size 488 vs 480 bytes (score 1735)` |

The st02 cursor form lowered score from 3693 to 3315 while adding one differing line and widening the size gap from 4 to 40 bytes. The st05 split sound form improved on the companion guest-dispatch trial, but remained behind the earlier phase-scope trial by differing lines and behind the baseline by score. The weight-bank form kept the trial-only zero-sum fallback, whose original behavior is unresolved. No production changes resulted.
