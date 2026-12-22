# m7-solsw34 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`. All 17 pool functions were scored with
`tools/diff.py FUNC --unit UNIT --nonmatching`, after `make expected`. Compiler settings were unchanged:
main `game_states.c` is -G0, main `request_screen_fx.c` is -G32, overlays are -G0.
The sandbox kills the original 32-bit cc1 with SIGSYS; authorized compiler measurements ran outside it.

Outcome: **0 promoted / 2 fresh attempts left unchanged / 15 untried new forms**. The first attempt was
st05 `func_8010B438`, as required. Four baseline byte matches retain refused forms. All trial source
edits were restored. No permuter, farm run or local PC test was used. No new conversion form remained
clearly covered by the rulings after the fresh attempts and prior-log audit; work ended before the cutoff.

## Fresh attempts

### st05 `func_8010B438` (388 B), about 8 minutes including the later follow-up

Prior: `hard-m7-devsweep2.md`, `hard-m7-stagefam3.md`, `hard-m7-retry4a.md`, and the
solsw5/19 reports. The old exact form holds `&rec->sub` across calls for one halfword read.
The previously logged direct halfword replacement was not repeated.

Fresh trial measurements used `--by-name` because editing the source makes its linked ELF stale.
The baseline was MATCH at 388 B. Hand-written alternatives:

| Form | Differing lines / score | Built / expected B |
|---|---|---|
| Replace the early sub pointer with a typed `StgMove *motion` used for the saved/current position and fixed vectors; address the final halfword at its use | 19 / 295 | 388 / 388 |
| Same motion view with a state switch and fallthrough setup | 19 / 295 | 388 / 388 |
| Keep the early `StgSub *`, but test `sub->f2 == 0 && (sub->cnt & 1) == 0` | MATCH, withheld pending ruling | 388 / 388 |
| Read the same two bytes directly through `rec->sub`, with no early pointer | 12 / 942 | 376 / 388 |
| Initialize the typed byte-test pointer immediately before the final condition | 10 / 352 | 376 / 388 |

The fewest-line clearly device-free trial is the late-pointer form (10 lines); the motion view has the
lowest trial score (295). Neither matches and neither was retained. The zero-distance trial is a **question, not a MATCHING promotion**: see below.

### st14 `func_8010CDB0` (1076 B), about 2 minutes

Prior: `hard-m7-singlerule1.md`, `hard-m7-stagesingle4.md`, and `.team/prior/hard-m7-solsw20.md`.
Earlier product/read orders, operand permutations, consumed-local reuse, and endpoint-factored
interpolations were not repeated. Normal baseline: 4 differing lines / score 20, 1076 B.

A fresh equivalent form in both interpolation cases subtracts the negated second weight, using unsigned
summation to preserve the low word before signed division:

```c
rec->f56 = (s32)((u32)((s16)group->f8 * group->f38)
    - (u32)(((s16)group->f8 - group->fA) * group->f3A)) / group->fA;
```

This gives 6 differing lines / score 430, 1076 B (`--nonmatching --by-name`). The target retains a
different product register; the original body was restored. No compiler-setting change was attempted.

## Question: two byte fields of one random halfword

For st05 `func_8010B438`, replacing only

```c
if ((*(u16 *)((u8 *)s2 + 2) & 0x1FF) == 0)
```

with

```c
if (s2->f2 == 0 && (s2->cnt & 1) == 0)
```

is an exact scratch MATCH. `StgSub` already declares these two adjacent bytes; no view or layout was
added. However, the actual per-frame dispatcher `func_8010A9EC` seeds the halfword covering both with one `rand()`
result before the mode-table call (table entry `D_80130AC8` names `func_8010B438`). The old test
therefore has one semantic random-word input, and spelling its low nine bits as two byte-field tests
might merely disguise the refused single-use pointer. Does this qualify under the 10-26/11-02 two
**distinct field** uses ruling, or does the original single halfword remain one use? This task does not
assume an extension of the ruling. The baseline FUNCTIONAL implementation remains unchanged.
The in-pool st11 steering copy was not promoted or rewritten on an unresolved premise.

## Complete pool audit

Untried means scored and screened against prior records, with no fresh conversion form selected.
Times below are approximate focused investigation time, excluding shared setup and final checks.
All unchanged functions remain at base `dd2602acd7127e8f5c5a43c43ede1c70d640f485`.

| Unit / function | Baseline lines / score; built:expected B | Result and remaining blocker / prior record | Minutes |
|---|---|---|---|
| st05/hoppers_and_offset_actors `func_8010B438` | MATCH; 388:388 | Fresh attempt, unchanged; withheld exact byte-test question above. D7 and distinct-field ruling. | 8 |
| st14/boss_and_lake_group `func_8010CDB0` | 4 / 20; 1076:1076 | Fresh miss; ordinary defined weighted arithmetic. `hard-m7-singlerule1.md`, solsw20. | 2 |
| st14/boss_and_lake_group `func_8010E03C` | MATCH; 116:116 | Untried: +0x500 address passed once after opaque calls. D7 remains refused; 11-03 early-load rule covers loads only. `hard-m7-retry7b.md`, solsw20. | <1 |
| st14/boss_and_lake_group `func_8010E0B0` | MATCH; 252:252 | Untried: early +0x500 sub pointer has one pass and no distinct field use. `hard-m7-stagefam7.md`, solsw20. | <1 |
| st14/boss_and_lake_group `func_801107AC` | MATCH; 244:244 | Untried: position self-stores remain D2 devices. Independent-store ruling does not permit self-stores. `hard-m7-retry7b.md`, solsw20. | <1 |
| st14/boss_and_lake_group `func_801115E0` | 75 / 4176; 728:772 | Untried: dead-vector/frame-gap path has no one named original sibling covering the gap. `hard-m7-stagefam5.md`, solsw20. | <1 |
| main/game_states `func_80015DB4` | 18 / 300; 308:308 | Untried: ordering-table argument/base scheduling; typed 4096-word row form already missed. `hard-m7-mainretry3.md`, solsw21. | <1 |
| main/game_states `func_80016E90` | 74 / 3919; 328:324 | Untried: primitive/cursor/constants/store forms already logged; compiler/declaration experiments not repeated. `hard-m7-mainleast1.md`, solsw10/21. | <1 |
| main/game_states `func_800175D8` | 6 / 600; 8:32 | Untried: architecture-specific stack save/switch cannot be a plain-C native no-op. `hard-m7-mainretry3.md`, solsw10/21. | <1 |
| main/game_states `func_800175FC` | 4 / 400; 8:24 | Untried: partner stack restore has the same machine-state blocker. `hard-m7-mainretry3.md`, solsw10/21. | <1 |
| st11/area_spawns_and_near_actors `func_8010011C` | 6 / 460; 360:360 | Untried: F354 early table-address form is explicitly refused 11-03. `hard-m7-stagerule1.md`, solsw2/22. | <1 |
| st11/area_spawns_and_near_actors `func_801007CC` | 7 / 285; 640:644 | Untried: typed shadow pointers, signed/unsigned y temporaries, compound/cast subtraction and memcpy forms already missed. Shadow subtraction cannot precede the overlapping copy. `hard-m7-stagerule1.md`, solsw2/22. | 1 |
| st11/area_spawns_and_near_actors `func_80101218` | 3 / 15; 388:388 | Untried: same one-random-halfword D7 blocker as st05. No port of an unresolved form. `hard-m7-stagefam3.md`, solsw2/22. | <1 |
| main/request_screen_fx `func_80063BC8` | 5 / 125; 100:104 | Untried: only earlier exact store indexed before D_800987B1; UB remains refused. Defined request views/orders already tried. `hard-m7-mainseventh1.md`, solsw4/21. | <1 |
| main/request_screen_fx `func_80063C30` | 31 / 823; 704:704 | Untried: same negative-subscript active-byte load; defined record views/base-sharing already tried. `hard-m7-mainseventh1.md`, solsw4/21. | <1 |
| st13/walker `func_80110E1C` | 50 / 1073; 440:472 | Untried: always-zero turn arithmetic and case-20 carry temp remain refused; named-constant ruling does not cover cancelling zero arithmetic. `hard-m7-stagefam5.md`, `hard-m7-retry10b.md`, solsw17. | <1 |
| st1b/route_actor `func_8010A380` | 44 / 1952; 436:424 | Untried: typed route, narrow heading, shared-tail and store/register forms already tried. `hard-m7-stagefam5.md`, `hard-m7-retry10b.md`, solsw2/22. | <1 |

## Families and scope

`tools/families.py --json` was inspected by unit and function (the bare name `func_80101218` also occurs
in an unrelated 24 B family). No out-of-pool source was edited. No promotion means no family port or
naming pass. Existing fixtures and their registrations remain unchanged.

| Bytes | Pool members | Other members, untouched |
|---|---|---|
| 388 | st05:func_8010B438; st11:func_80101218 | st06:func_80108F6C; st0a:func_801029CC; st0c:Stg_hopper_chase_player; st10:func_80101F5C |
| 252 | st14:func_8010E0B0 | st0e:func_80100BAC |
| 244 | st14:func_801107AC | st00:func_80110070; st05:func_80122764; st06:func_8011DEA8; st09:func_80113878; st0a:func_80112638; st0b:func_80111558; st13:func_80102C7C; shl_05:func_800D935C |
| 772 | st14:Stg_hoverer_chase_player | st03:func_801125F8; st05:func_8012478C; st0e:Stg_hoverer_chase_player; st1a:func_80120950 |
| 360 | st11:func_8010011C | st0a:Stg_entry_setup |
| 644 | st11:func_801007CC | st05:func_8010A9EC; st06:Stg_actor_shadow_step; st0a:Stg_actor_shadow_step; st0c:func_80101E90; st10:Stg_actor_shadow_step |
| 472 | st13:func_80110E1C | st03:Stg_intro_step; st08:func_80108D18; st10:Stg_intro_step; st12:func_80105DA0; st1b:Stg_intro_step |
| 424 | st1b:func_8010A380 | st03:func_8011137C; st05:func_80123878; st06:func_8011FC94; st08:func_8010B0A0; st0c:func_80109974; st12:func_80106F28; st19:func_8010B64C |

No family was reported for the other pool functions. The family census is structural tool output, not
permission to edit further copies or proof of an acceptable C form.
