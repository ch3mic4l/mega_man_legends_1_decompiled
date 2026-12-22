# m7-solsw46 r1: bounded MATCHING retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`, branch `solsw46`.
**0 promoted / 2 fresh misses / 15 untried with a new form**, all 17 scored and history-screened.
All production source, declarations, compiler settings, fixtures and tiers remain at the base.
The logo entry stays ASM; the other 16 entries stay FUNCTIONAL. No permuter or PC test suite ran.

## Measurement context

Initial measurements used `tools/diff.py FUNC --unit UNIT --nonmatching`, with each explicit
pool unit and its configured pipeline. LOGO and overlays are -G0; the assigned main menu
file has its existing -G0 cut. No compiler-setting experiment was authorized for a pool member.
The brief's two measure-first main exceptions are outside this pool and were not touched.

`make expected` supplied missing expected objects. Sandboxed legacy-compiler execution
produced no assembly; the successful scratch compilations and byte-identity check ran outside
that sandbox. No environment, compiler or pipeline setting was changed.

The fresh probes use the same `gprobe.compile_c` / `diff.diff_function` implementations as
`tools/diff.py`, with one target's existing NON_MATCHING group active and every other group
left in its normal PS1 build state. They compile temporary source/object files under `/tmp`,
with the actual source file's configured flags and the fresh linked ELF for address resolution.
Whole-unit NON_MATCHING scores and isolated normal-context scores are reported separately.
The production sources were never edited, so there is no restored-source ambiguity.

## Priority ASM entry: logo func_80011DA8

Investigated first; **unchanged ASM**, no new source-form trial. Its NON_MATCHING MATCH is the
existing INCLUDE_ASM, not a C result. Read `docs/hard.md`, the fade-in setup section, and
`docs/hard/hard-m7-leftover1.md`, plus the current declarations and original assembly. The setup
writes whole state words while the other handlers use separately declared byte objects.
A word store through the current byte objects overruns them. The earlier honest union,
struct and byte-array layouts break address sharing in those handlers; those logged forms
were not rerun. Neither the early-load ruling nor the typed-subrecord ruling resolves this
object-representation problem. No overlapping extern, type pun or invented alias was added.
About 2 focused minutes, excluding shared setup.

## Fresh miss: st0b func_801048FC

Prior: `docs/hard.md` (m7-swfix4), `docs/hard/hard-m7-stagesingle2.md`,
`docs/hard/hard-m7-stageasm55.md`, `.team/prior/hard-m7-solsw5.md` and
`.team/prior/hard-m7-solsw19.md`.

Whole-unit baseline: 6 differing lines / score 40, 2076/2076 B.
Isolated baseline: 4 / 30, 2076/2076 B. Fresh disjoint-lifetime reuse probes:

| Reused value for the f09 test | Original fill | With documented non-const part_colour before fill |
| --- | --- | --- |
| consumed u32 phase value | 7 lines / 240 | not measured |
| consumed signed handler-loop index | 4 / 30 | 2 / 10 |
| consumed u32 handler-bit value | 9 / 60 | 7 / 40 |

Every fresh candidate above is 2076 B. The closest new combination still has two toggle
register differences (target v1, actual s0). The 11-02 consumed-local reuse and 11-01 named
loop-constant rulings cover the investigated forms; they do not turn a nonzero diff into MATCHING.
No form or scheduling device was retained. About 4 focused minutes.

Process deviation: ternary and reversed-if controls were also inadvertently remeasured
before the exact m7-swfix4 paragraph was read. They are logged repeats, not fresh attempts:
19 / 835, 2064/2076 B; and 6 / 235, 2076/2076 B respectively. They were not pursued.
An initial scratch-only rename also touched the phase member declaration and failed to
compile; it was corrected to target only the local before the reported reuse measurements.

## Fresh miss: main Dbg_menu_step_headgear

Prior: `docs/hard/hard-m7-statefam1.md`, `docs/hard/hard-m7-retry11a.md`,
`docs/hard/hard-m7-solsw4.md`, `docs/hard/hard-m7-solsw30.md` and prior solsw22.
Whole-unit and isolated baselines: 4 lines / 275, 720/720 B.
New countdown spellings for the two row-colour stores preserve the 1,0 visitation order:

| Form | Lines / score | C / expected bytes |
| --- | --- | --- |
| post-decrement for condition, starting at 2 | 32 / 960 | 728 / 720 |
| do/while post-decrement, starting at 1 | 32 / 960 | 728 / 720 |
| goto back edge after pre-decrement | 33 / 675 | 724 / 720 |

No form matches. The real hold comparison remains literal 2; the refused dead counter
assignment was not added. These are ordinary equivalent loop forms (11-01 goto-loop rule),
with no ABI, fixture, frame or extern change. About 1 focused minute.

## Complete pool census and remaining blockers

All unchanged code is at the base SHA above. Figures are initial whole-unit NON_MATCHING
lines / score; size differences are C / target bytes. An untried row means no fresh source
form after measurement and history screening, not an unmeasured function. Each such row
took under one focused minute, apart from the separately documented logo investigation.

| Unit | Function | Initial comparison | Result / remaining blocker and prior evidence |
| --- | --- | --- | --- |
| logo/main_80011A64 | func_80011DA8 | ASM MATCH, 480 B | untried; whole-word state stores versus byte objects; hard.md, leftover1 |
| st0b/scene_and_near_actors | func_8010179C | MATCH, 200 B | untried; raw link-load spelling pins alias scheduling; typed load and child-store orders already tried; stagesingle2 r5 |
| st0b/scene_and_near_actors | func_8010295C | MATCH, 332 B | untried; array-decay address survives animation for one pass; D7; stagesingle2 r5 |
| st0b/scene_and_near_actors | func_80103858 | MATCH, 104 B | untried; +0x4E0 pointer survives call for one pass; D7; stagesingle2 r5 |
| st0b/scene_and_near_actors | func_80104364 | MATCH, 160 B | untried; +0x4E0 pointer survives calls for one pass; D7; stagesingle2 r5 |
| st0b/scene_and_near_actors | func_801048FC | 6 / 40 | fresh miss above; toggle allocation remains |
| st0b/scene_and_near_actors | func_80105DF4 | 23 / 810; 752 / 748 B | untried; typed turret already tried, heading/cooldown/call allocation remains; stagesingle2 r2, stageasm55 |
| st0b/scene_and_near_actors | func_801071D0 | 11 / 271; 196 / 200 B | untried; extra outgoing stack store does not follow real three-argument callee; marker/cursor forms already tried; stageasm50, sweep86 |
| st06/near_actors | func_80108F6C | 3 / 15 | untried; saved subrecord pointer serves only one masked halfword; 11-03 solsw34 refusal; prior solsw19, stagerule1 |
| st06/near_actors | func_8010A684 | 38 / 714; 540 / 552 B | untried; pause-table address survives opaque calls for one lookup; D7/F354; stagerule1, retry7c |
| st06/near_actors | func_8010C0F4 | 2 / 10 | untried; overlapping word/halfword initialization order; independent-store rule does not cover overlap; stagefam6 |
| st00/scene_actors | func_8010C6B8 | 40 / 3943; 356 / 360 B | untried; early counter address and volatile cursor remain refused; stagefam6, prior solsw22 |
| st00/scene_actors | func_80110070 | MATCH, 244 B | untried; three position self-stores are D2, not independent useful stores; stagefam4, prior solsw4 |
| st10/area_spawns_and_near_actors | Stg_actor_shadow_step | 7 / 285; 640 / 644 B | untried; dependent shadow copy/y update and call setup; typed shadow/snapshot/copy forms already tried; solsw2, solsw32 |
| st10/area_spawns_and_near_actors | func_80101F5C | 55 / 4819; 408 / 388 B | untried; direct/copy body still misses; one masked halfword cannot justify early subrecord pointer; solsw32, solsw34 ruling |
| main/debug_menu_items | Dbg_menu_step_headgear | 4 / 275 | fresh miss above; hold constant placement remains |
| st06/cutscene_stage_step | func_80105D20 | MATCH, 2296 B | untried; unsupported frame gap plus global mode address across call; unrelated frame donor explicitly rejected; solsw4 review, solsw30 |

## Current exact family census

`tools/families.py --json` reported the following families. Only pool identities in the
second column are owned; all other members below remain untouched. No form was available
to port. These are the current tool's exact memberships, not a broader historical family claim.

| Bytes | Pool members | Other reported members |
| ---: | --- | --- |
| 244 | st00:func_80110070 | st05:func_80122764, st06:func_8011DEA8, st09:func_80113878, st0a:func_80112638, st0b:func_80111558, st13:func_80102C7C, st14:func_801107AC, shl_05:func_800D935C |
| 644 | st10:Stg_actor_shadow_step | st05:func_8010A9EC, st06:Stg_actor_shadow_step, st0a:Stg_actor_shadow_step, st0c:func_80101E90, st11:func_801007CC |
| 552 | st06:Stg_wander_pick | st03:Stg_wander_pick, st04:Stg_wander_pick, st05:Stg_wander_pick, st08:Stg_wander_pick, st12:Stg_wander_pick |
| 388 | st06:func_80108F6C, st10:func_80101F5C | st05:func_8010B438, st0a:func_801029CC, st0c:Stg_hopper_chase_player, st11:func_80101218 |
| 280 | st06:func_8010C0F4 | st06:func_8010DD70, st06:func_8010E234, st06:func_80112F34 |
| 360 | st00:func_8010C6B8 | st02:func_80102ADC |

No new ruling question. No source edit, promotion, naming row or fixture retirement.
