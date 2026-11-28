# m7-solsw32 r1: bounded FUNCTIONAL-to-MATCHING retries

1 promoted, 6 fresh misses, 10 untried beyond scoring and history screening (17 pool functions).
Only Actor_seek_target changes production code; every other pool body stays at
`dd2602acd7127e8f5c5a43c43ede1c70d640f485`. No compiler setting, fixture, ABI or foreign source changed.
No permuter, farm test or local PC test ran.
The six priority functions were investigated first; the remaining pool was scored and screened against its earlier logs.

## Measurements

Initial figures below use `tools/diff.py FUNC --nonmatching` with each file's configured pipeline:
main -G32/-O2, overlays -G0/-O2. `make expected` was needed in this fresh worktree.
Scratch figures compile only the selected FUNCTIONAL definition as C, keeping other FUNCTIONAL bodies as assembly.
Both use the repository's configured compiler and diff implementation. Whole-unit NON_MATCHING and isolated
plain-C counts are separate measurements, not interchangeable improvements.

The sandboxed legacy compiler pipeline produced no assembly; the same authorized read-only compiles and
required rebuild succeeded outside the sandbox. No compiler flags or scripts were changed.
An early scratch helper incorrectly selected an `if` call site for func_80040818 rather than its definition;
its apparent zero was rejected by the normal rebuild. The selector was corrected, the tentative guard removal
was restored before any commit, and both corrected probes and the restored full rebuild were rerun.
The invalid zero is excluded from all figures and promotion claims below.

## Promotion: Actor_seek_target (788 B)

Conversion: `ed1d7652a8abfcec89ce0d58fc924d347df1b08a`; naming: `346502b72b03a5ef8b26b459a7abcc5e7504d722`.

Initial NM: 56 differing lines / score 330; isolated plain baseline: 44 / 260, 788/788 B.
A complete fourth-pool slot type, SeekPoolSlot50, has the actual 0x50-byte stride and the actual
flag, owner and two three-halfword position arrays. One typed cursor advances with slot++.
The first three pools keep their existing cursor; it is not advanced beside the fourth-pool cursor.
The selected result is a u32 PS1 address, converted only when a new nearest candidate is selected.
This is the address eventually written to SeekRec.target, not an address arithmetic round trip.

Both a pointer-result scratch variant and the selected PS1-address-result variant are MATCH,
788/788 B. The actual normal-build diff is MATCH and make check proves all 251 rebuilt files,
the disc and the -G32/-G64 tripwire identical. The old parallel byte cursor is not restored;
there is no parked live-mask local, dummy read, frame local or recomputed loop-invariant device.

Rulings: 11-01 typed array-walking cursor; 10-26 honest multi-field record pointer; C1 stored PS1
address. The existing independent assembly-derived Actor_seek_target fixture remains registered
in src/pc/functest/main.c and unchanged. Its literals/model cover the pool order, strict nearest
comparison, both fourth-pool positions and final distance limit. This task makes no new execution claim.
The family census has no reported copy for this function. About 5 active minutes through the naming pass.
Prior: hard-m7-lane6big16, hard-m7-mainninth2, hard-m7-mainrule1, hard-m7-retry11b, prior solsw15.
Those logs tried indexed records, flag widths, the named mask and the refused parallel stream;
this form instead gives the last pool its complete native stride and a separate, sequential typed cursor.

## Fresh priority misses

### Actor_stage_reset

Isolated baseline: 4 differing lines / score 46, 528/528 B; NM: 5 / 51.
Typed save-view initialization at declaration, actor-view assignment after the initial flag store,
and a named flag-load snapshot each remain 4 / 46. Declaring the save view before the actor view gives
8 / 641, 528/528 B. The prologue still saves/moves the actor and second parameter in the opposite order.
No dead parameter copy, scalar-for-array extern, unused local or ABI change was retained.
Prior: hard-m7-mainsecond1, hard-m7-mainrule1, hard-m7-retry11b, prior solsw5/15.
Rulings examined: 10-26 typed record pointers and 11-02 independent field-read order. About 2 active minutes.

### func_8003EEC0

Isolated baseline: 1 / 200, 712/712 B; NM: 6 / 225.
A named non-const aim-mode local initialized once and used for both mode-2 calls remains 1 / 200;
the const form had already been tried by solsw5 and was not repeated. A flags-load snapshot inside
the short-circuit target gate also remains 1 / 200. A complete typed aim-record view with the actual
phase, motion, yaw, turn, pitch and flag fields gives 43 / 667, 724/712 B. No view was retained.
The outstanding difference is the argument setup in func_8003F224's call delay slot.
Prior: hard-m7-swfix21/23/24/25, hard-m7-maintwentythird1, hard-m7-nearmiss1, prior solsw5/15.
Rulings examined: 11-01/02 named constant and 10-26 typed multi-field record. About 3 active minutes.

### func_80042094

Isolated baseline: 27 / 752, 184/192 B; NM: 29 / 762.
Reading the right mask before held, then reading the two independent left-mask fields in the original
order, remains 27 / 752. The saved held register and 0x28 frame remain absent. The historical one-line
form stores the wrong held value on the else path and is not an acceptable candidate.
Prior: hard-ptrorder (userpath30/31), hard-m7-mainninth1, hard-m7-swfix22/24, hard-m7-mainrule1.
Ruling examined: 11-02 independent field-read order. About 1 active minute.

### func_800414F0

Isolated and NM baseline: 39 / 1742, 596/604 B.
Using unsigned shifts for the input fixed-point values and reading the vector high halves through
its actual vx/vy/vz fields instead of a halfword pointer cast gives the same 39 / 1742. This does
not solve the loop-register/early-load gap. Existing X/Z/Y and declaration-order probes were not repeated.
No portability change was retained as a score-only conversion.
Prior: hard-m7-mainuntried2, hard-m7-mainmid1, hard-m7-mainrule1, hard-m7-retry11b, prior solsw15.
Rulings examined: defined C and honest field access; no new exception requested. About 1 active minute.

### func_80040818

Correct isolated and NM baseline: 125 / 4169, 760/724 B.
Grouping the independent second-probe update before the displacement-vector stores in both direction
arms gives 112 / 3400, 752/724 B. It is still not a match and was not retained. No uninitialized vector
field is newly read, no frame local is added, and the two floor calls keep their order.
The normal-build false-match investigation described above was restored completely; make check then
proved all 251 rebuilt files byte-identical at the original source.
Prior: hard-m7-mainmid1, hard-m7-mainretry4/5, hard-m7-lane6gap1, hard-m7-mainrule1.
Ruling examined: 11-01 independent stores to distinct fields. About 3 active minutes including verification.

### func_80062CF0

Isolated and NM baseline: 5 / 265, 872/872 B.
A cursor over the actual typed D_8008DBF8 row array, advanced once per print, gives 8 / 885, 872/872 B.
The original asm walks those rows by 0x10; no extra parallel address stream or carry-loaded row word was
introduced. The known exact form still needs a row-word load carried across the unrelated clear store,
which the 11-03 early-load-before-call ruling does not authorize.
Prior: hard-m7-lastasm1, hard-m7-retry10a, hard-m7-statefam1, prior solsw5/19.
Ruling examined: 11-01 typed array-walking cursor. About 1 active minute.

## Remaining pool: measured/history-screened, no new conversion form

- st1d func_8010E278: isolated MATCH, 268 B, but the +0x348 pointer still serves only f382.
- st09 Stg_start_hit_knockback: isolated MATCH, 220 B, but the +0xCC pointer still serves only +0xD4. Prior solsw16's
  extended view combining this region with the +0x100 bearing block is an unresolved layout question,
  not permission to promote it; that view was not repeated.
- st09 func_801161E0: isolated MATCH, 268 B, but only the +0xEC flags field is reached through +0xCC.
- st09 Stg_leaper_turn_back_step: isolated MATCH, 168 B, but two reads of +0xD6 count as one distinct field.
  Prior: hard-m7-stagefam2, hard-m7-stagerule1, hard-m7-retry2a; prior solsw4/16/20.
- st1d Stg_object_with_children_step: isolated 9 / 247, 260/268 B. The original has two write-only pointer spills at
  sp+0x10/+0x14, not merely a missing unused frame gap. No invented pointer array or union of sibling
  frames was tried. Prior: hard-m7-sweep91, hard-m7-stagesingle4, hard-m7-singlerule1, prior solsw16.
- st1d func_8010B77C: isolated 44 / 3026, 288/340 B. The early one-field +0x308 pointer and duplicated
  table indexing remain; prior solsw16's countdown and unsigned-coordinate probe was not repeated.
- st10 Stg_actor_shadow_step: isolated 7 / 285, 640/644 B. Typed tail, real effect array, shadow-y snapshots,
  copy forms and the refused duplicate-arm/empty-wrapper candidates are already logged. Prior:
  hard-m7-stagerule1 F193, hard-m7-solsw2, prior solsw20/22.
- st10 func_80101F5C: isolated 55 / 4814, 408/388 B. Existing typed/byte-copy forms do not remove the
  one-field sub-record/register gap. Prior: hard-m7-stagefam3, prior solsw20/22.
- st04 Stg_wander_pick: isolated 38 / 704, 540/552 B. The wait-table address still survives opaque calls
  to one use; duplicated table assignments do not remove D7/F354. Prior: hard-m7-retry7c, prior solsw17/22.
- st05 func_8012B788: isolated 60 / 1810, 368/372 B. Shared hit gate and counter/control-flow forms
  are exhausted. Prior: hard-m7-stagesingle1, hard-m7-retry4a, prior solsw22.

## Initial complete NON_MATCHING census

| Function | Lines | Score | Bytes (C/expected) |
|---|---:|---:|---:|
| `Actor_stage_reset` | 5 | 51 | 528/528 |
| `func_8003EEC0` | 6 | 225 | 712/712 |
| `func_80040818` | 125 | 4169 | 760/724 |
| `func_800414F0` | 39 | 1742 | 596/604 |
| `func_80042094` | 29 | 762 | 184/192 |
| `func_80062CF0` | 5 | 265 | 872/872 |
| `Actor_seek_target` | 56 | 330 | 788/788 |
| `func_8010B77C` | 44 | 3026 | 288/340 |
| `func_8010CF78` | 9 | 247 | 260/268 |
| `func_8010E278` | 5 | 25 | 268/268 |
| `func_80116104` | 0 | 0 | 220/220 |
| `func_801161E0` | 0 | 0 | 268/268 |
| `func_8011661C` | 0 | 0 | 168/168 |
| `Stg_actor_shadow_step` | 7 | 285 | 640/644 |
| `func_80101F5C` | 55 | 4819 | 408/388 |
| `func_80103498` | 38 | 704 | 540/552 |
| `func_8012B788` | 60 | 1810 | 368/372 |

## Exact families outside the pool

Fresh tools/families.py census. No member was ported, because no admissible match was found.
These are all the pool's reported exact families; no main priority function has a reported copy.

| Bytes | Pool member | Other members, untouched |
|---:|---|---|
| 552 | `st04:Stg_wander_pick` | `st03:Stg_wander_pick`, `st05:Stg_wander_pick`, `st06:Stg_wander_pick`, `st08:Stg_wander_pick`, `st0a:Stg_wander_pick`, `st0b:Stg_wander_pick`, `st0c:Stg_wander_pick`, `st0d:Stg_wander_pick`, `st0f:Stg_wander_pick`, `st10:Stg_wander_pick`, `st11:Stg_wander_pick`, `st12:Stg_wander_pick`, `st13:Stg_wander_pick`, `st19:Stg_wander_pick`, `st1a:Stg_wander_pick`, `st1b:Stg_wander_pick`, `st1c:Stg_wander_pick` |
| 644 | `st10:Stg_actor_shadow_step` | `st05:func_8010A9EC`, `st06:Stg_actor_shadow_step`, `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st11:func_801007CC` |
| 388 | `st10:func_80101F5C` | `st05:func_8010B438`, `st06:func_80108F6C`, `st0a:func_801029CC`, `st0c:Stg_hopper_chase_player`, `st11:func_80101218` |
| 268 | `st1d:func_8010E278` | `st09:func_8010BED8`, `st0e:func_80103710`, `st14:func_8010A02C`, `st1d:Stg_chase_player_timed_b` |
| 268 | `st09:func_801161E0` | `st0e:func_8010645C`, `st13:func_80103C20` |
| 220 | `st09:Stg_start_hit_knockback` | `st0e:Stg_start_hit_knockback`, `st13:func_80103B44` |
| 168 | `st09:Stg_leaper_turn_back_step` | `st0e:Stg_leaper_turn_back_step`, `st13:Stg_leaper_turn_back_step` |

## Disposition

Actor_seek_target drops its FUNCTIONAL guard and INCLUDE_ASM alternative; the other 16 retain them.
The separate naming pass retains the established Actor_seek_target name, supplies readable locals and
a short human comment, updates its existing naming-table row, and appends the required naming-log section.
No new ruling question. The task report records final range/check evidence and commit SHAs separately.
