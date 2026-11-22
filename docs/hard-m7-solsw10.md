# m7-solsw10 r1: FUNCTIONAL to MATCHING retries

Base: `b056cb15b667d0ba5f2f517f49cdfecf55a4fe3e`, branch `solsw10`, 2026-11-03.
Result: **0 promoted, 5 fresh misses, 13 untried after measurement/history review**.
Every trial was restored; no production source, compiler setting, fixture or symbol changed.
The new forms below were measured by hand; no permuter or farm job ran.

## Initial pool census

All 18 entries were measured with `tools/diff.py FUNC --nonmatching`, with a current
matching-build ELF and the configured per-file settings. The three files
`game_800155A4.c`, `game_8001DDE4.c` and `game_8003545C.c` use `-G0`; the other
three pool files use `-G32`. Lines/score include the tool's relocation normalization.
An exact diff of a FUNCTIONAL body does not establish that its form is allowed.

| Function | Initial lines / score | C / original bytes | Disposition |
|---|---:|---:|---|
| `Actor_bone_pose_build` | 0 / 0 | 512 / 512 | Untried: unused frame local; no qualifying single sibling in the earlier audit. |
| `func_80035508` | 0 / 0 | 232 / 232 | Untried: unused `sxy[1]`; the vector spelling is the same refused pad. |
| `func_8001E4C4` | 6 / 38 | 140 / 140 | Fresh miss: named skip value and independent loop steps. |
| `func_8001E968` | 26 / 143 | 384 / 384 | Fresh miss: typed spawn-extra record. |
| `func_80015DB4` | 18 / 300 | 308 / 308 | Untried: earlier 2-D OT forms already cover the argument/register-order lead. |
| `func_800175FC` | 4 / 400 | 8 / 24 | Untried: architectural stack restore; native body is a no-op. |
| `func_800175D8` | 6 / 600 | 8 / 32 | Untried: architectural stack save/switch; native body is a no-op. |
| `func_80035724` | 17 / 1000 | 432 / 452 | Fresh miss: typed coordinate sub-records. |
| `Camera_build_eye` | 63 / 2503 | 364 / 368 | Untried: original reads an unset stack word; no defined replacement lead. |
| `func_80037440` | 44 / 2560 | 240 / 244 | Untried: mixed byte/word small-data addressing; previous structural cut failed. |
| `func_8003450C` | 51 / 2893 | 416 / 416 | Untried: two-argument form omits a third argument the callee reads. |
| `func_80033F04` | 98 / 3498 | 780 / 696 | Untried: earlier near form requires single-member scalar wrappers and unresolved extern addressing. |
| `func_8003606C` | 78 / 3795 | 452 / 552 | Fresh miss: typed pool cursors and held distance constants. |
| `func_80016E90` | 74 / 3919 | 328 / 324 | Fresh miss: integer packet cursor and held geometry constants. |
| `func_80034EB8` | 173 / 7411 | 1420 / 1444 | Untried: frame pad, separate walkers and loop/register allocation; no new covered lead. |
| `func_80035C90` | 226 / 18654 | 584 / 988 | Untried: earlier expanded form needs unsupported 0x30-byte frame gaps. |
| `func_800346AC` | 368 / 23259 | 2368 / 2060 | Untried: large register/control-flow difference and earlier unset-local form. |
| `func_800329D4` | 474 / 45212 | 2008 / 1996 | Untried: large unpack/dispatch difference; no new ruling-based lead identified. |

History gates came from the corresponding entries of `hard-m7-mainrule1.md`,
`hard-m7-mainretry3.md` and `hard-m7-retry3a.md`. Specific earlier forms were read
in the swfix18/19/21/23/24/25/26/27, mainsmall1, maineighteenth1, mainsecond1/4,
mainleast1, mainold1, mainretry2/4/5, mainuntried1, mainbig4, maintwelfth1,
maintwentysecond1, lane4k and `hard-ptrorder.md` entries relevant to these functions.

## Fresh forms and figures

Scratch trials used `--nonmatching --by-name` while their source edit made the
normal ELF stale. For a fair comparison, the unchanged bodies were also measured
under that same by-name condition. These figures are separate from the initial
current-ELF census above. Approximate active time is rounded to minutes.

### `func_8001E4C4` (about 3 minutes)

By-name baseline: **6 lines, score 38, 140 / 140 B**.

- Named `const s32 skip_entry = 0xFF`, the value held across the loop: 6 / 38.
- The named skip value with a full-width flags byte: 10 / 638.
- A full-width entry and a scoped flags value loaded in the non-skip arm: 10 / 638.
- Counter before both cursor increments, or between the reversed cursor steps: 8 / 58 each.

The named-constant ruling (11-01, extended to non-loop cases on 11-02) covers the
skip value. Independent counter/cursor increments are ordinary loop operations.
The `s1`/`s2` counter/second-cursor allocation remains. No self-assignment or
one-shot loop wrapper was used. Original retained.

### `func_8001E968` (about 2 minutes)

By-name baseline: **25 lines, score 133, 384 / 384 B**.

- A real eight-byte spawn-extra union with word and coordinate fields, size-checked
  with `PS1_LAYOUT`, and a typed pointer used for several distinct fields: 25 / 133.
- The same typed input with the common-path result assignment after the table store: 25 / 133.

The typed-pointer ruling covers this input record; the result/source saved-register
swap remains. The input reads and zero-store alias order were preserved. Original retained.

### `func_8003606C` (about 3 minutes)

By-name baseline: **78 lines, score 3765, 452 / 552 B**.

- Typed array cursors for all three complete pool-record types, with named const
  `distance_limit` and `no_distance`: 99 lines / 6910, 452 / 552 B.
- The same cursors with the original ordinary-C `flags | 1` guard in every pool:
  91 / 6475, 524 / 552 B.

These use the 11-01 typed-array cursor and named-constant rulings. The guard restores
the otherwise redundant flag branch but does not close the player-address,
loop-cursor, distance-address or frame differences. No volatile or frame pad was added.
Original retained.

### `func_80016E90` (about 3 minutes)

By-name baseline: **74 lines, score 3499, 328 / 324 B**.

- Advance the integer packet address by 0x28 before each `AddPrim`, translating only
  the address of a packet that will be accessed: 69 / 2996, 332 / 324 B.
- Add named const packet-length, quad-command and screen-width values held across
  the calls: **56 / 2934, 328 / 324 B**.
- Non-const spellings of those same set-once values: 56 / 2934.
- A compatible one-element array declaration for the one-word display-buffer
  address slot, with either const or non-const geometry locals: 56 / 2934 each.

The named-constant ruling covers the values held in the original's registers.
Integer advancement preserves KSEG aliases and the end-of-RAM cursor case; no
post-RAM host pointer is formed. The display-slot address lifetime, saved registers
and packet scheduling still differ. The trial array extent was also restored.
Original retained; the existing proposed name stays a proposal.

### `func_80035724` (about 2 minutes)

By-name baseline: **15 lines, score 990, 432 / 452 B**.

- Real six-byte coordinate sub-records with `PS1_LAYOUT`, source and destination
  pointers each used for three distinct fields in each side arm: 15 / 990.

The typed-sub-record ruling covers these pointers. It does not prevent the compiler
from sharing the two arms' tail. No new padding or scheduling device was introduced.
Original retained.

## Families, naming and closure

`tools/families.py --json` reported 1102 families; none contains any of the 18 pool
symbols. There are no in-pool ports and no outside-pool family members to list.

No function was promoted, so no NON_MATCHING body or fixture was removed and no
function naming pass was due. The required `m7-solsw10 r1` section is at the end of
`docs/naming-log.md`; `docs/naming.md` has no new rows. No new form question was
identified: every measured candidate missed even before a promotion decision.

Conversion work ended before 22:20 after the fresh leads above were exhausted;
the remaining entries retain their logged frame, UB, structural or large-codegen
barriers. Required final checks and the tested SHA are recorded in the task report.
