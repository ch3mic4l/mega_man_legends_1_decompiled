# m7-solsw70 r1: bounded MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`; branch `solsw70`.
Result: **0 promoted / 2 fresh misses / 13 without a fresh source form**.
All 15 pool entries were freshly measured and screened against prior reports and
hard logs. All remain FUNCTIONAL. The st0c 388 B entry is also covered by the
brief's explicit exclusion of the func_8010B438 family; it was measured only.
No production source, declarations, compiler settings, fixtures or names changed.

## Measurement method

The survey used `tools/diff.py FUNC --nonmatching --unit UNIT`, with the
configured flags: main -G32 except game_80063058 at its existing -G0 cut;
all overlays -G0. `make expected` supplied missing expected objects.
Initial sandbox compiler executions produced no assembly; successful compiler
measurements ran outside that restriction with the same configured pipeline.
Those setup failures are not source scores.

Fresh trials compiled temporary translation units under /tmp. Only the selected
NON_MATCHING group became ordinary C; every other group kept its normal PS1
build state. `gprobe.compile_c` used the real source file's compiler configuration;
`diff.diff_function` compared against expected objects using the current linked
ELF and original symbols. Baselines below use the same isolated context as their
candidates. No by-name/resolved-mode change is credited as an improvement.
No permuter or generated candidate search ran.

## Fresh miss: main Dbg_menu_step_headgear

Prior: hard-m7-statefam1, hard-m7-retry3a, hard-m7-retry4a,
hard-m7-retry11a and prior solsw4/22/30/46 reports and hard logs.
The old counter assignment and named hold-only constants were not retried.
The new named row_count is used both to start the descending row-colour loop
and to compare the hold value. It is initialized once at declaration. A separate
trial walks the real 16-byte rows backwards: start at the two-row one-past
pointer, decrement before each access, and finish at the array base. No pointer
is decremented before the object, no negative index or empty block is added.

| Isolated form | Lines | Score | C / expected B |
| --- | ---: | ---: | ---: |
| Original baseline | 4 | 275 | 720 / 720 |
| const row_count shared by loop setup and hold comparison | 4 | 275 | 720 / 720 |
| Non-const row_count with those same two uses | 36 | 975 | 728 / 720 |
| Reverse typed row cursor, original literal hold comparison | 33 | 1685 | 724 / 720 |

Rules examined: 11-01 named loop constants and typed array cursors. None matches;
the hold-immediate placement is unresolved. Original FUNCTIONAL body and shared
Dbg_menu_step fixture remain unchanged. About 2 focused minutes including history
and original asm inspection; shared measurement/setup time excluded.

## Fresh miss: support func_801D9388

Prior: hard-m7-stageasm54, hard-m7-leftover1, hard-m7-solsw12,
hard-m7-solsw22, hard-m7-solsw36, and prior solsw12/22/36/53 reports/hard logs.
The current zero still uses a parked scale, an early selection carry across
unrelated stores, and direction access through another object's array. The
11-03 load-before-opaque-call ruling does not cover that final store sequence.

The new form removes the selection local and reuses the fully consumed loop
index for the player's weapon index, after both reset stores. Direction is
written through its existing real scalar declaration. Scale is initialized once
at declaration. Two further forms use that same scale for all three real scale
fields, with const and non-const spellings. The original asm holds 0x200 in s3
before the loop and uses it at offsets 0x18, 0x20 and 0x28. No callback-visible
initial icon store was removed and no early address was introduced.

| Isolated form | Lines | Score | C / expected B |
| --- | ---: | ---: | ---: |
| Original baseline, refused devices retained | 0 | 0 | 380 / 380 |
| Consumed index reused for late selection; const scale | 38 | 1490 | 388 / 380 |
| Same reuse; non-const scale shared by all three fields | 40 | 1758 | 388 / 380 |
| Same reuse; const scale shared by all three fields | 38 | 1490 | 388 / 380 |

Rules examined: 11-02 fully consumed local reuse and 11-01 once-set named loop
constant. None matches; the original FUNCTIONAL body and independent fixture
remain unchanged. About 2 focused minutes, excluding shared setup/history work.

## Complete configured survey and history screen

Untried means no fresh source-form trial after scoring and history screening.
Every unchanged body is the base revision above. No baseline zero is promoted.
The remaining rows took under one focused minute each; common scoring and history
work is shared and is not summed as per-function time.

| Unit / function | Lines / score | C / expected B | Disposition and controlling history |
| --- | ---: | ---: | --- |
| support func_801D9388 | 0 / 0 | 380 / 380 | Fresh miss above; existing zero retains refused devices. |
| st0c Stg_hopper_chase_player | 3 / 15 | 388 / 388 | No fresh form; explicitly excluded family; one halfword read cannot justify two manufactured field uses (11-03 solsw34). Prior solsw11/45, stagefam3. |
| main Dbg_menu_step_headgear | 4 / 275 | 720 / 720 | Fresh miss above; hold value scheduling remains. |
| st0c func_80101E90 | 7 / 285 | 640 / 644 | No fresh form; dependent shadow copy/y update and argument setup. Typed pointer, arithmetic and memcpy already tried: prior solsw11/19/22/45, stagerule1. |
| st0a Stg_actor_shadow_step | 7 / 285 | 640 / 644 | Same 644 B family; prior solsw12/17/30/49 and retry2a. No dependent-store reversal or reload barrier. |
| support Support_draw_frame | 8 / 250 | 148 / 148 | No fresh form; OT base/index operand allocation. Inline, cursor, head/tail and argument-order forms already exhausted: swfix15/18, leftover1, stageasm54, prior solsw36/53. |
| st03 Stg_turn_relative_to_player | 39 / 2545 | 276 / 236 | No fresh form; solsw30 review explicitly refused manufacturing a second field through the overlapping tail view. Prior solsw27/30/47, retry7c. |
| st03 Stg_wander_pick | 42 / 739 | 540 / 552 | No fresh form; explicit retry7c ruling refuses the one-use wait-table address across calls, including duplicated arms. Prior solsw27/30/47. |
| main func_80037440 | 44 / 2560 | 240 / 244 | No fresh form; mixed gp byte/word addressing; earlier structural cut failed. Prior solsw10/17/30, mainretry2/3, mainrule1. |
| main func_8003606C | 78 / 3795 | 452 / 552 | No fresh form; original strength reduction, cursor/register/frame gaps. Typed array/two-cursor loops already tried: mainuntried1, mainretry4/5, prior solsw10/17/30/48. |
| main func_80034EB8 | 173 / 7411 | 1420 / 1444 | No fresh form; paired walkers, control flow and unsupported frame gap. Prior solsw10/18/27/52, mainbig5, retry10c. |
| support func_801DA7DC | 196 / 11631 | 856 / 892 | No fresh form; renderer allocation and aliases. Explicit quad, named constants, inline helpers and consumed extent reuse already tried: stageasm54, prior solsw12/36/53. |
| main func_80035C90 | 226 / 18654 | 584 / 988 | No fresh form; expanded form requires unsupported frame gaps. Prior solsw10/17/30/48, maintwelfth1, mainrule1. |
| main func_800346AC | 368 / 23259 | 2368 / 2060 | No fresh form; defined third argument and large control-flow/register gap. Prior unset-local form is refused: mainbig5, retry10c, prior solsw10/18/27/52. |
| support func_801D9C74 | 574 / 20384 | 2864 / 2920 | No fresh form; large alias-sensitive renderer. Typed record/accessor/allocation forms already tried: stageasm54, leftover1, prior solsw12/36/53. |

## Exact families and scope

The current `tools/families.py --json` inventory reports four pool families:

- 552 B: owned st03 Stg_wander_pick; others st04 Stg_wander_pick, st05 Stg_wander_pick,
  st06 Stg_wander_pick, st08 Stg_wander_pick, st0a Stg_wander_pick, st0b Stg_wander_pick,
  st0c Stg_wander_pick, st0d Stg_wander_pick, st0f Stg_wander_pick, st10 Stg_wander_pick,
  st11 Stg_wander_pick, st12 Stg_wander_pick, st13 Stg_wander_pick, st19 Stg_wander_pick,
  st1a Stg_wander_pick, st1b Stg_wander_pick, st1c Stg_wander_pick.
- 644 B: owned st0a Stg_actor_shadow_step and st0c func_80101E90; others st05 func_8010A9EC,
  st06 Stg_actor_shadow_step, st10 Stg_actor_shadow_step, st11 func_801007CC.
- 388 B: pool-listed st0c Stg_hopper_chase_player, protected by the explicit family exclusion;
  others st05 Stg_hopper_chase_player, st06 Stg_hopper_chase_player, st0a Stg_hopper_chase_player,
  st10 Stg_hopper_chase_player, st11 Stg_hopper_chase_player.
- 236 B: owned st03 Stg_turn_relative_to_player; other st05 Stg_turn_relative_to_player (explicitly excluded).

No new form matched, so none was ported. All foreign members remain untouched.
The task's func_80018534 and func_8001246C measure-first compiler approvals are
outside this pool; neither was exercised. No compiler configuration changed.
No farm test, local PC test, claim, queue, merge, push, fixture retirement or new
FUNCTIONAL implementation was made. No unresolved ruling question is raised.
