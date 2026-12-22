# m7-solsw17 r1: bounded FUNCTIONAL to MATCHING retries

Base: `89ed4096a`. Compiler settings unchanged: main pool files use -G32;
overlays use -G0. No permuter, farm suite, or local pc-test was run.
All production bodies and existing equivalence fixtures remain unchanged.

## st05 func_8011CC64: typed tail, unresolved residue

Earlier records read before selecting the new form: `hard-m7-devsweep2.md`,
`hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`,
`hard-m7-stagesingle1.md`, `hard-m7-retry7a.md`, `hard-m7-retry7b.md`.
Those records tried direct flags and separate cosine/address locals; they did
not log the following two-field tail view.

The fresh NON_MATCHING baseline is 1 differing line / score 5, 440/440 B.
The one line is a same-unit call relocation. The retained FUNCTIONAL body
contains an early one-field flags pointer and reuses its cosine local for an
address after the cosine's final use.

New normal-build scratch form: a file-local PS1-layout tail at record +0x440,
with a u16 flags field at +0 and a u32 range threshold at +0xE0, size 0xE4.
It reads the actual threshold at record +0x520 and updates the actual flags;
there are two distinct semantic fields. Replacing the one-field flags pointer
with this view is covered by the 2026-10-26 typed-subrecord ruling. The local
reuse is covered by the 2026-11-02 dead-value reuse ruling. No new read, store,
call, or unused local is introduced.

| Scratch form | Differing lines | Score | Built/target B |
| --- | ---: | ---: | ---: |
| Typed tail; first flag clear still through rec | 0 | 0 | 440/440 |
| Typed tail; every flag clear through tail | 0 | 0 | 440/440 |
| Typed tail; explicit position.w = 0 | 2 | 105 | 444/440 |
| Every flag clear through tail; explicit position.w = 0 | 2 | 105 | 444/440 |

No promotion: the exact scratch form retains `PS1_RESIDUE(position.w)`, which
writes zero on PC and emits nothing on PS1. The original copies an unwritten
stack halfword into the effect vector. The existing fixture deliberately
excludes those two bytes and only covers successful allocation; allocation
failure reaches the recorded low-address PC abort. These limitations are not
resolved by the new tail pointer. Explicitly initializing the halfword loses
the match. The scratch form is not committed as MATCHING under an inferred
exception to the uninitialized-local rule.

Question: does the existing PS1_RESIDUE policy explicitly permit promotion of
this otherwise matching two-field-tail form despite that unwritten halfword?
Until answered, the original FUNCTIONAL source and fixture remain unchanged.
`tools/families.py` identifies no exact family copy of this function.
Time spent on this candidate: approximately 4 minutes.

## st05 func_8011B0B4: independent state initialization

Prior: `hard.md` (m7-card-t9zl), `hard-m7-farmperm4.md`,
`hard-m7-farmhits7.md`, `hard-m7-stageasm33.md`,
`hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md`,
`hard-m7-retry7a.md`, `hard-m7-retry7b.md`.
The logged typed-cycle, direct-flag, alternate decompiler-goto and state-5
field-order forms were not replayed.

Fresh NON_MATCHING baseline: 20 lines / score 440, 788/792 B. All new trials
first remove the parked state-5 `counter = 1; state = counter` pair, replacing
it with `state = 1`. They then test three new complete state-4 forms. The
11-01 independent-store and 11-02 independent-field-read reorder rulings
cover the moved coordinate/state assignments: no call, volatile access or
intervening dependency is crossed.

| New normal-build scratch form | Lines | Score | Built/target B |
| --- | ---: | ---: | ---: |
| State 4 writes f20 itself instead of jumping to state 6's height tail | 36 | 795 | 800/792 |
| State 4 writes f1C before f09/fAD/f56, keeping the shared height tail | 32 | 725 | 788/792 |
| State 4 writes f1C and f24 before f09/fAD/f56, keeping that tail | 32 | 725 | 788/792 |

No match or improvement. The original FUNCTIONAL body remains unchanged;
its existing fixture is retained. No exact family copy is identified by
`tools/families.py`. Approximately 2 minutes on the fresh candidate forms.

## Pool census

Result: **0 promoted, 2 fresh misses/questions, 33 without a fresh form**.
All 35 entries were scored at their configured settings, with an explicit
objdiff unit to disambiguate reused names. Scratch trials compile only the
selected body as ordinary C; the rest of the unit keeps its original guards.
Thus a whole-unit NON_MATCHING relocation is not mistaken for a new match.

The remaining entries were screened against their hard-document histories.
The baseline below is fresh; the disposition is a reason not to repeat a
logged form, not a claim that another fresh trial was performed. Original
FUNCTIONAL source is preserved even for the four baseline zeroes.

| Unit | Function | Fresh baseline: lines / score / built:target B when unequal | Disposition |
| --- | --- | --- | --- |
| st05/stage_objects | `func_80122764` | func_80122764 (st05/stage_objects) (nonmatching): MATCH | D2 position self-stores; stagefam4/retry7b. |
| main/actor_anim | `Actor_bone_pose_build` | Actor_bone_pose_build (main/actor_anim) (nonmatching): MATCH | Unused 8-byte frame pad, no single covering sibling; mainsecond2/mainrule1. |
| st06/path_movers_and_talkers | `func_80112C9C` | func_80112C9C (st06/path_movers_and_talkers) (nonmatching): MATCH | Dependent overlapping stores; devsweep2/retry2a/solsw2. |
| st06/path_movers_and_talkers | `func_80112F34` | func_80112F34 (st06/path_movers_and_talkers) (nonmatching): MATCH | Dependent overlapping stores; stagefam6/retry2a/solsw2. |
| st05/stage_objects | `func_8011CC64` | func_8011CC64 (st05/stage_objects) (nonmatching): 1 differing line (score 5) | Fresh typed-tail trial above; unresolved copied residue. |
| st1a/actor_chaser | `func_80116C10` | func_80116C10 (st1a/actor_chaser) (nonmatching): 1 differing line (score 5) | One distinct field in saved sub-pointer; stagefam1/stagerule1. |
| st1a/actor_chaser | `func_80117B0C` | func_80117B0C (st1a/actor_chaser) (nonmatching): 2 differing lines (score 10) | ABI/load-base register mismatch; stageasm24/stagesingle4; prior searches exhausted. |
| st0a/woods_scenes_and_hopper | `func_801029CC` | func_801029CC (st0a/woods_scenes_and_hopper) (nonmatching): 3 differing lines (score 15) | Single-field saved sub-pointer; stagefam3/retry2a. |
| st05/stage_objects | `func_8011CE1C` | func_8011CE1C (st05/stage_objects) (nonmatching): 5 differing lines (score 25) | Raw stores followed by shifted readbacks; devsweep3/stagesingle1. |
| st03/forest_dialog_lead | `func_8010D3E4` | func_8010D3E4 (st03/forest_dialog_lead) (nonmatching): 1 differing line, size 32 vs 28 bytes (score 100) | Overlapping next entry owns final delay slot; ptrorder/retry7c. |
| st05/stage_objects | `func_80121770` | func_80121770 (st05/stage_objects) (nonmatching): 3 differing lines, size 312 vs 308 bytes (score 110) | Fourth probe halfword is read by callee; stageasm53/retry7b. |
| st0a/woods_scenes_and_hopper | `Stg_actor_shadow_step` | Stg_actor_shadow_step (st0a/woods_scenes_and_hopper) (nonmatching): 7 differing lines, size 640 vs 644 bytes (score 285) | Dependent shadow copy and y adjustment; stagefam3/retry2a/solsw2. |
| st05/stage_objects | `func_8011B534` | func_8011B534 (st05/stage_objects) (nonmatching): 27 differing lines (score 330) | Flag store versus heading load; typed-cycle and natural expressions already logged; stageasm49/stagesingle1. |
| st05/stage_objects | `func_8012A16C` | func_8012A16C (st05/stage_objects) (nonmatching): 25 differing lines (score 355) | Cell/direction register lifetime; stagefam2/stagerule1; earlier searches not repeated. |
| st05/stage_objects | `func_8011B0B4` | func_8011B0B4 (st05/stage_objects) (nonmatching): 20 differing lines, size 788 vs 792 bytes (score 440) | Fresh independent state-initialization trials above. |
| st03/forest_dialog_lead | `func_8010D400` | func_8010D400 (st03/forest_dialog_lead) (nonmatching): 16 differing lines, size 176 vs 192 bytes (score 494) | Overlapping entry and +4 handler contract; ptrorder/retry7c. |
| st1e/ending_scene | `func_80100D84` | func_80100D84 (st1e/ending_scene) (nonmatching): 23 differing lines, size 204 vs 220 bytes (score 512) | Write-only vector/frame stores; stageasm21/stagesingle3/retry10b. |
| st04/area_spawns_and_near_actors | `func_80103498` | func_80103498 (st04/area_spawns_and_near_actors) (nonmatching): 38 differing lines, size 540 vs 552 bytes (score 704) | One-use pause-table address across calls remains refused; stagerule1/retry7c ruling. |
| shl_04/follow_effect | `func_800D8AE4` | func_800D8AE4 (shl_04/follow_effect) (nonmatching): 37 differing lines (score 793) | Frame gap sp+0x20..0x37 has no single covering sibling; stageasm54/leftover1. |
| st06/intro_cue_steps | `func_80103438` | func_80103438 (st06/intro_cue_steps) (nonmatching): 47 differing lines, size 708 vs 728 bytes (score 950) | Mixed player views needed by closer form; stagesingle1/retry2a. |
| st12/walker_route_actor | `func_80105DA0` | func_80105DA0 (st12/walker_route_actor) (nonmatching): 50 differing lines, size 440 vs 472 bytes (score 1073) | Always-zero turn local; stagefam5/retry7b/retry10b. |
| st13/walker | `func_80110E1C` | func_80110E1C (st13/walker) (nonmatching): 50 differing lines, size 440 vs 472 bytes (score 1073) | Same always-zero turn-local family; stagefam5/retry10b. |
| st1a/actor_chaser | `func_80116874` | func_80116874 (st1a/actor_chaser) (nonmatching): 21 differing lines, size 304 vs 316 bytes (score 1234) | Early +0x4E0 pointer; typed pass would need a callee change outside the source pool; stagefam2/walkstops1. |
| st05/stage_objects | `func_80125880` | func_80125880 (st05/stage_objects) (nonmatching): 72 differing lines, size 960 vs 980 bytes (score 1266) | Prior large-handler/register search; stagesingle1/retry7b; no new ruling form identified. |
| main/load_stream | `func_8001DD88` | func_8001DD88 (main/load_stream) (nonmatching): 15 differing lines (score 1275) | D1 absolute stream-word accesses versus -G32; mainrule1/retry4a. |
| st12/walker_route_actor | `func_80106F28` | func_80106F28 (st12/walker_route_actor) (nonmatching): 44 differing lines, size 436 vs 424 bytes (score 1952) | Frame/copy-call scheduling; stagefam5/retry7b. |
| st05/stage_objects | `func_80123878` | func_80123878 (st05/stage_objects) (nonmatching): 45 differing lines, size 436 vs 424 bytes (score 1957) | Same route-step family; stagefam5/retry7b; no new complete sibling frame evidence. |
| st05/stage_objects | `func_801214A0` | func_801214A0 (st05/stage_objects) (nonmatching): 59 differing lines, size 716 vs 720 bytes (score 2175) | Direction and fixed-coordinate scheduling; stagefam2/retry7b. |
| st05/stage_objects | `func_8011D1E0` | func_8011D1E0 (st05/stage_objects) (nonmatching): 73 differing lines, size 920 vs 928 bytes (score 2210) | Angle-arm merge/register lifetime; stageasm53/stagesingle1/retry7b. |
| main/fog_chase | `func_80037440` | func_80037440 (main/fog_chase) (nonmatching): 44 differing lines, size 240 vs 244 bytes (score 2560) | D1 small-data ownership/structural cut; mainretry2/mainrule1. |
| main/actor_anim | `func_80033F04` | func_80033F04 (main/actor_anim) (nonmatching): 98 differing lines, size 780 vs 696 bytes (score 3498) | Scalar extern view and D1 addressing; mainsecond4/mainrule1. |
| main/fog_chase | `func_8003606C` | func_8003606C (main/fog_chase) (nonmatching): 78 differing lines, size 452 vs 552 bytes (score 3795) | Unreduced address versus strength reduction; mainuntried1/mainrule1. |
| st05/stage_objects | `func_8012478C` | func_8012478C (st05/stage_objects) (nonmatching): 76 differing lines, size 728 vs 772 bytes (score 4181) | Frame-shaping local remains; stagefam5/stagebig1/retry7b. |
| main/fog_chase | `func_80035C90` | func_80035C90 (main/fog_chase) (nonmatching): 226 differing lines, size 584 vs 988 bytes (score 18654) | Unsupported unused frame region; maintwelfth1/mainrule1. |
| main/actor_anim | `func_800329D4` | func_800329D4 (main/actor_anim) (nonmatching): 474 differing lines, size 2008 vs 1996 bytes (score 45212) | 1996-byte unpack/dispatch handler; mainbig6/mainrule1; no new permitted form. |
