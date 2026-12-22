# m7-solsw69 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`; branch `solsw69`.
Outcome: **0 promoted / 3 fresh misses / 12 untried after measurement and history screening**.
All 15 assigned functions remain FUNCTIONAL, with source and fixtures unchanged.
Conversion work ended at 01:42 PST on 2026-11-04, before the 03:35 cutoff.
No permuter, farm test, local PC test, compiler-setting change or foreign-source edit.

## Measurement context

Every pool function was measured with
`.venv/bin/python tools/diff.py FUNC --unit UNIT --nonmatching`.
`config/compilers.yaml` resolves the queue unit, `title_menu_draw.c` and all overlays
to -G0/-O2; `island_map_debug.c` remains -G32/-O2. No setting was changed.
The brief's measure-first approvals for `func_80018534` and `func_8001246C` do not
apply to any pool member and were not exercised.

`make expected` generated the initially missing comparison objects. The first
sandboxed compiler runs emitted no assembly, so MASPSX tried to open `-G0` or
`-G32`; those are setup failures, not scores. The same configured compilations
outside that sandbox succeeded. All figures below come from successful runs.

Fresh probes were temporary complete translation units with only the selected
FUNCTIONAL guard enabled as plain C. Other FUNCTIONAL bodies remained assembly.
They used `gprobe.compile_c`, the file's configured pipeline, and
`diff.diff_function` with the current linked ELF and original-symbol resolver.
No by-name fallback was used. Separate isolated controls prevent section-offset
differences in the whole-unit NON_MATCHING build from being counted as gains.
Figures are differing lines / score / built:expected bytes.

## Fresh misses, closest first among candidates with a new permitted form

### st08 `func_80105F1C` (about 2 active minutes)

Prior: `hard-m7-stageasm25`, `hard-m7-stagesingle1`, `hard-m7-farmhits15`,
`hard-m7-solsw3`, `hard-m7-solsw20`, and prior `hard-m7-solsw31/51`.
Their typed-tail-only, independent-store permutations, complete bounce arms,
and separate sound/depth arms were not replayed. The early single-use address
and alias-local forms remain refused.

Fresh forms retain the real `StgSubHit.hits` access and its correctly typed pass
to `func_80105B9C`, but initialize the pointer at an actual phase boundary:
after the history copies, after the position updates, or after fixed-coordinate
updates. Two more variants use a `StgPos *` for all three position fields and
the sound argument, with both real sub-object pointers initialized after the
history copies, in either order. These examine the 10-26 typed-subrecord and
11-02 field-plus-typed-pass rulings; they add no barrier, pad or alias pointer.

| Form | Lines / score / bytes |
|---|---|
| Isolated unchanged control | 3 / 305 / 416:420 |
| Hit pointer after history copies | 7 / 330 / 416:420 |
| Hit pointer after position updates | 7 / 330 / 416:420 |
| Hit pointer after fixed-coordinate updates | 7 / 330 / 416:420 |
| Position and hit subobjects, position initialized first | 7 / 330 / 416:420 |
| Position and hit subobjects, hit initialized first | 7 / 330 / 416:420 |

Every trial still lacks four bytes and differs in argument setup. No source
change retained. Whole-unit baseline: 4 / 310 / 416:420.

### st19 `St19_fire_muzzle` (about 1 active minute)

Prior: `hard-m7-stageasm4/39/41/47/50`, `hard-m7-stagesingle3`,
`hard-m7-singlerule1`, and prior `hard-m7-solsw15`.
The rejected always-true array branch, mixed recomputed/local addresses,
selector switch, player-pointer lifetimes and typed shot-work probes were not
repeated. In particular, no duplicate arm on `actor->f180` was introduced.

Fresh form: use one neutral `s32 value` first for the remaining shot count,
then for the muzzle index after the count's final test. Its old value is fully
consumed before reassignment (11-02 disjoint-local-reuse ruling). Keep every
call, low-RAM fallback, table lookup, field access and store in its old order.

- Isolated unchanged control: **23 / 128 / 540:540**.
- Count reused as muzzle index: **26 / 143 / 540:540**.

The saved-register swap persists and the score is worse. No source change
retained. Whole-unit baseline: 25 / 148 / 540:540.

### st19 `func_80106238` (about 2 active minutes)

Prior: `hard-m7-stagesingle3` (including the explicit s16-selector refusal),
`hard-m7-stageasm48/50`, and prior `hard-m7-solsw15/38`.
Do not repeat their signed-halfword selector, quadrant/sentinel switches,
complete setup arms, table-address local or direction/collision local reuse.

Fresh form: one `u8` selector holds the first lookup and later fallback choices,
removing the separate `choice = first` copy. A separate set of probes uses a
wide `s32 choice` with explicitly byte-sized sentinel comparisons, expressed
as `(u8)` casts or `& 0xFF`; another widens `first` as well. These are ordinary
local reuse and byte-value expressions. No s16 selector, dummy use or extra
memory access was measured.

| Form | Lines / score / bytes |
|---|---|
| Isolated unchanged control | 2 / 400 / 616:616 |
| Reuse first byte selector for fallback choice | 5 / 415 / 616:616 |
| Wide choice with byte-cast sentinel comparisons | 40 / 798 / 608:616 |
| Wide choice with byte-mask sentinel comparisons | 40 / 798 / 608:616 |
| Wide first and choice with byte-cast comparisons | 40 / 798 / 608:616 |

The unchanged isolated control differs at two byte-copy instructions; the
whole-unit baseline is 12 / 450 / 616:616. None of the fresh forms matches or
improves that same-context control. No source change retained.

## Complete pool disposition

Baseline figures below are whole-unit NON_MATCHING measurements, including
relocation display differences and historical devices. A zero is not a legal
promotion. Untried means measured and history-screened, without a new C-form
probe. Shared setup and history-screening time is excluded from active minutes.

| Unit / function | Baseline lines / score / bytes | Result and retained boundary | Prior evidence |
|---|---|---|---|
| st1d/gunner_and_patrol `Stg_actor_reaction_begin` | 0 / 0 / 180:180 | Untried; one-use reaction pointer across call; rejected rerouting of base accesses does not create a second honest use. | `hard-m7-solsw16`, review fixes |
| st1d/gunner_and_patrol `func_8010E278` | 5 / 25 / 268:268 | Untried; only f382 is accessed through the saved +0x348 pointer. | `hard-m7-stagerule1` F298; prior `hard-m7-solsw32` |
| st1d/gunner_and_patrol `func_8010D27C` | 9 / 45 / 424:424 | Untried; saved tail still has only the final +8 word store; the previous multi-field rerouting was rejected. | `hard-m7-solsw16`, review fixes; `hard-m7-singlerule1` |
| st09/kind_actors `func_801088B0` | 6 / 130 / 476:476 | Untried; scalar-for-array D_80098844 and the table load carried across clears remain refused. | `hard-m7-stagerule1`; `hard-m7-solsw20/21` |
| st19/near_actors_and_gun_foes `St19_fire_muzzle` | 25 / 148 / 540:540 | Fresh miss; consumed count/index reuse above. | `hard-m7-singlerule1`; prior `hard-m7-solsw15` |
| main/island_map_debug `func_80062CF0` | 5 / 265 / 872:872 | Untried; exact form carries a row word across an unrelated clear; the early-load-before-call ruling does not cover it. | `hard-m7-lastasm1`; prior `hard-m7-solsw32` |
| st08/near_actors `func_80105F1C` | 4 / 310 / 416:420 | Fresh miss; honest subobject lifetimes above. | `hard-m7-stagesingle1`; prior `hard-m7-solsw31/51` |
| main/shadow `Shadow_draw_queued_quad` | 7 / 433 / 984:968 | Untried; four initialized SVECTOR pads are required for defined GTE word reads. | `hard-m7-retry4a`; `hard-m7-mainninth2` |
| st19/near_actors_and_gun_foes `func_80106238` | 12 / 450 / 616:616 | Fresh miss; selector reuse and byte-expression forms above. | `hard-m7-stagesingle3`; `hard-m7-solsw38` |
| st08/near_actors `func_80103ED0` | 38 / 704 / 540:552 | Untried; known exact family form holds a one-use wait-table address across opaque calls, explicitly refused. | `hard-m7-retry7c`; `hard-m7-solsw20` |
| main/title_menu_draw `Title_menu_tabs_draw` | 25 / 1115 / 1360:1364 | Untried; CLUT branch/default layout and packet scheduling; complete-link arms already tried. | `hard-m7-maintwelfth1`; prior `hard-m7-solsw51` |
| st19/near_actors_and_gun_foes `func_8010720C` | 31 / 1158 / 412:440 | Untried; early one-use +0x2E8 address, repeated scaling and saved-register gap; typed tail/single-sibling gap already tried. | `hard-m7-stageasm22`; prior `hard-m7-solsw3` |
| main/shadow `func_8002C8CC` | 47 / 1858 / 320:324 | Untried; queue/index/offset and alias scheduling; typed queue/cursor forms already tried. | `hard-m7-mainretry3`; `hard-m7-solsw20` |
| main/shadow `func_8002C794` | 64 / 2170 / 304:312 | Untried; packed fields/count alias scheduling; typed queue forms already tried. | `hard-m7-mainretry3`; `hard-m7-solsw20` |
| st19/near_actors_and_gun_foes `func_80104124` | 140 / 4466 / 888:912 | Untried; child address must be reloaded after potentially aliasing stores/calls; lifetime/complete-arm forms already tried. | `hard-m7-stageasm48`; `hard-m7-solsw38` |

## Exact families

`tools/families.py --json` found the following pool families. No fresh form
matched, so none was ported. Every listed other copy was left untouched,
including copies in a pool-owned source file but outside the function pool.

- st1d `Stg_actor_reaction_begin` (180 B): st09/st0e/st13/st14
  `Stg_actor_reaction_begin`, st1d `Stg_actor_reaction_begin_alt`.
- st1d `func_8010E278` (268 B): st09 `func_8010BED8`, st0e `func_80103710`,
  st14 `func_8010A02C`, st1d `func_8010965C`.
- st09 `func_801088B0` (476 B): st00 `func_80104A08`.
- st08 `func_80103ED0` (552 B): st03 `func_80108EC0`, st04 `func_80103498`,
  st05 `func_8010E73C`, st06 `func_8010A684`, st0a `func_80105D54`,
  st0b `func_801085DC`, st0c `func_80103FF4`, st0d `func_80106708`,
  st0f `func_801022B0`, st10 `func_80103674`, st11 `func_80102930`,
  st12 `func_80102E44`, st13 `func_8010A250`, st19 `func_801021B0`,
  st1a `func_8010A87C`, st1b `func_80103820`, st1c `func_80101724`.

No other pool member had a reported exact family. No ruling question remains:
all fresh candidates missed and all existing refusals remain in effect.
