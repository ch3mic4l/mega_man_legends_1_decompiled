# m7-solsw135 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`, branch `solsw135`.
Measured on 2026-11-06, before the 17:30 PST conversion cutoff.
Outcome: **0 promoted / 5 fresh misses / 4 untried**. All nine production
bodies remain unchanged FUNCTIONAL. No compiler settings, shared layouts,
fixtures, names, claims or out-of-pool files changed.

## Baselines and prior attempts

Ran `make expected`, then `tools/diff.py FUNC --unit UNIT --nonmatching`
for every assigned function. All nine existing FUNCTIONAL bodies report
**MATCH**, with a current linked ELF resolving symbols by address. These
matches retain refused forms and are not promotion evidence.

| Unit | Function | Baseline lines / score | Built / target bytes | Disposition |
|---|---|---|---|---|
| st06/timed_motion_actors | `func_8010EF94` | 0 / 0 | 144 / 144 | Fresh miss |
| st17/spark_groups | `func_80102B28` | 0 / 0 | 532 / 532 | Fresh miss |
| st19/group_actors | `func_801141F4` | 0 / 0 | 1140 / 1140 | Untried: existing direct-field miss |
| st19/group_actors | `func_80114CC0` | 0 / 0 | 236 / 236 | Untried: D7, prior forms exhausted |
| st19/group_actors | `func_80114DAC` | 0 / 0 | 180 / 180 | Fresh miss; D7 also remains |
| st19/group_actors | `func_801158C4` | 0 / 0 | 1908 / 1908 | Untried: existing direct-field miss |
| st1b/npcs_and_scene_anims | `func_8010603C` | 0 / 0 | 112 / 112 | Fresh miss |
| st1b/npcs_and_scene_anims | `func_80106228` | 0 / 0 | 92 / 92 | Untried: identical sibling already probed |
| st1b/npcs_and_scene_anims | `func_801066F4` | 0 / 0 | 284 / 284 | Fresh miss |

Searched every assigned symbol in `docs/hard*.md` before choosing a form.
`hard-m7-cast15c.md` inventories the eight cast-store functions.
`hard-m7-retry13c.md` and the November 4 rulings refuse both the cast word
store and a word/halfword union over +0x15C. The existing comments for
`func_801141F4` and `func_801158C4` already identify the plain-field `sh`
versus `sw` miss; it was not repeated. `hard-m7-retry15d.md` already measured
the identical 92-byte sibling `func_80106A54`: 8 lines, 96 / 92 bytes with
two halfword stores. That form was not repeated on `func_80106228`.

For `func_80114CC0`, consulted `hard-m7-sweep90.md`,
`hard-m7-stageasm41.md`, `hard-m7-stagerule1.md`,
`hard-m7-retry13a.md` and the solsw5/28/43 family rows. A late +0x4E0
argument and a multi-use motion view were already tried. The original
forms +0x4E0 in the dispatcher call's delay slot, then passes it once to
`func_80115008` after animation calls. This is address arithmetic held
across calls, not the November 3 permitted early memory load. There is
no second distinct field use of that sub-record in this caller.

## New scratch probes

All baselines have score zero, so new probes were ordered by target size:
112, 144, 180, 284, then 532 bytes. Three forms per function:

- `halfwords`: replace the refused cast with the actual `f15C` and
  `f15E` field assignments. For a word followed by a colour halfword,
  retain the final field values before the next call.
- `reverse_halfwords`: reverse those independent z/colour stores,
  under the November 1 independent-store ruling. No read or call moves.
- `typed_scale`: use the existing documented `StgScale` view at +0x158
  for its four distinct fields x/y/z/colour. Form its pointer at the
  stores, after any preceding call, under the typed-sub-record ruling.
  No new record layout, overlapping union or cast word access is added.

Whole-file scratch copies were compiled through `gprobe.compile_c` using
`m2ctx.unit_compiler` for each original source and `NON_MATCHING`.
All five units use the configured overlay `-G0` pipeline. Comparisons use
`diff.diff_function`, the original expected object and a current linked
overlay ELF; none uses `--by-name`. The task-local driver, JSON results
and listings are under the ignored `.team/m7-solsw135-*` paths.
Original source bytes were checked unchanged after every function.

Each cell below is differing lines / score / built bytes; target size is
in its own column. The best form is chosen by score, not line count.

| Function | Target bytes | Halfwords | Reversed halfwords | Typed scale | Best score |
|---|---|---|---|---|---|
| `func_8010603C` | 112 | 10 / 1035 / 116 | 10 / 1035 / 116 | 9 / 1320 / 112 | 1035 |
| `func_8010EF94` | 144 | 1 / 200 / 144 | 4 / 215 / 144 | 7 / 825 / 140 | 200 |
| `func_80114DAC` | 180 | 16 / 1165 / 184 | 16 / 1165 / 184 | 15 / 1310 / 180 | 1165 |
| `func_801066F4` | 284 | 1 / 200 / 284 | 4 / 215 / 284 | 6 / 820 / 280 | 200 |
| `func_80102B28` | 532 | 2 / 400 / 532 | 8 / 430 / 532 | 22 / 1580 / 524 | 400 |

The best st06 and st1b 284-byte forms each differ only in `sh` versus
`sw` at +0x15C. The st17 form has that difference at both initialization
sites. Reversing independent stores cannot change a halfword's width.
The 112- and 180-byte functions require a single packed word where the
honest fields compile to separate halfword stores. In `func_80114DAC`,
the existing early +0x4E0 pointer also survives two calls for just one
typed argument pass; the typed-sub-record exception does not clear D7.
No measured form qualifies for promotion or a family port.

Function-specific inspection took under one minute per function; each
three-probe run took 2.5 to 4.2 seconds, excluding shared setup/checks.
Each function stayed well below its 45-minute limit. No permuter, farm
test or local PC function test was run. No new ruling question arose.

## Families and scope

Fresh `tools/families.py --json` output contains 1086 families. Every
listed member below is FUNCTIONAL. Only the first member in each row
belongs to this task; the other member was left untouched.

| Assigned member | Bytes | Out-of-pool copy |
|---|---|---|
| st06 `func_8010EF94` | 144 | st06 `func_801134B8`, talk_npc_13 |
| st19 `func_80114CC0` | 236 | st19 `func_80113048`, script_actors |
| st1b `func_8010603C` | 112 | st1b `func_80105108`, near_actor_modes |
| st1b `func_80106228` | 92 | st1b `func_80106A54`, facing_dialogue |

The other five pool functions have no family in this census. No source
or fixture changed, so no fixture retirement or naming pass is due.
The exact tested revision and all required checks are in
`.team/m7-solsw135-report.md`.
