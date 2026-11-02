# m7-leftover1 r1: FUNCTIONAL and ASM leftovers in shl_03..shl_0d, support, st1b, st1c, logo

Step 0 census at merge `3907fccf3` (master `cba317558`), before any code change. Pool: every FUNCTIONAL or plain ASM
function of the nine units that belongs to no family of two or more copies (`tools/families.py --json`, matched by unit and
name). Lines off and bytes from `tools/diff.py FUNC --unit UNIT --nonmatching` (built / expected B). "Earlier rounds" from
`git grep -n FUNC -- docs/`. Overlays and LOGO build at -G0 (no flag changes in this task).

Excluded as family members (not in the pool): shl_05 `func_800D935C` (9 copies), st1b `func_8010A380` (8), st1b
`func_80107DCC` (6), st1c `func_801010C0` (18). st1b and st1c have no other leftovers.

| overlay | function | bytes | lines off | earlier rounds | permuter run | in / excluded |
|---|---|---:|---:|---|:-:|---|
| support | `func_801D9388` | 380 / 380 | 0 (device C); r1 best device-free 30 (392 / 380) | devsweep2 (D10 early read + parked constant); stageasm54 (natural constants 37 lines / 388 B; walked records 40 / 396 B) | n | in: 2026-11-01 rulings "array-walking pointer cursor" and "independent store order" are new angles on the direction indexing |
| logo | `Logo_movie_upload` | 176 / 176 | 0 (device C); **MATCHING in r1** | devsweep1 (D4 parked constant `one`; plain form 2 lines off) | y | in, short look only: no ruling allows a parked constant; a different natural form of `1 - parity` is the only angle |
| support | `func_801D8490` | 148 / 148 | 8 | swfix13/15/18 (addPrims operands built in swapped a0/a1 order) | y (45 min, best 115) | in: 2026-11-01 empty-paren call / prototype angle on the `addPrims` call |
| shl_04 | `func_800D8894` | 356 / 356 | 12 | stageasm26 (removed isolated pad); D5 frame pad | n | in: only frame offsets differ; check whether the 10-25 shared-sibling-slot ruling applies (shl_04 `func_800D8AE4` has the same pad) |
| logo | `func_80011940` | 292 / 292 | 0: **MATCHING in r2** (own file `src/logo/main_80011940.c`, `-O2 -fno-expensive-optimizations`, D1 amendment 2026-11-02) | docs/hard.md (address re-formed before each of three calls) | y (two runs, best 750) | in: closed in r2 by the per-function setting |
| shl_0d | `func_800D8988` | 212 / 228 | 19 | review r1 (D7 `arg0 + 0xBC` pointer kept only for a saved register) | n | in: typed sub-record pointer ruling (2+ field uses) to re-check |
| shl_04 | `func_800D8AE4` | 352 / 352 | 37 | stageasm26 (typed views, removed pad); frame offset 0x60 vs 0x48 | n | in: same frame question as `func_800D8894` |
| shl_06 | `func_800D8A6C` | 464 / 448; r2 448 / 448 | 40; r1 18; r2 12 (one 6-pair table, frame pad only) | stageasm54 (frame and store scheduling remain) | n (r2: 12 lines, outside the 8-line census rule) | in: store-order ruling |
| shl_03 | `func_800D8A7C` | 504 / 496; r1 496 / 496 | 45; r1 8 | stageasm26/54 (frame, branch and store scheduling remain) | y (r2: score 0 at iteration 1, stack offsets ignored, so only the frame differs) | in: store-order ruling |
| shl_06 | `func_800D8854` | 544 / 536 | 50 | stageasm26/54 (frame offsets and scalar aim remain); shl_02 sibling now MATCHING | n | in: shl_02 sibling form + store-order ruling |
| shl_05 | `func_800D8928` | 564 / 616 | 51; r1 15 (608 / 616) | stageasm26/54 (D2 cancelling flag op; frame matches, store scheduling and table reloads differ) | y (best 180) | in: store-order ruling |
| shl_0d | `func_800D8D08` | 804 / 776 | 78; r1 45 (768 / 776) | stageasm26; sweep97 permuter (best 795) | y | in: ranked late |
| support | `func_801DA7DC` | 688 / 892 | 210; r1 196 (856 / 892) | swfix15 (best natural C 129 lines with an explicit primitive rewrite) | n | in: ranked late, not expected within the 3 h box |
| support | `func_801D9C74` | 2784 / 2920 | 634; r1 574 (2864 / 2920) | swfix (FUNCTIONAL-first, 2.9 KB) | n | in: ranked last, not expected within the 3 h box |
| logo | `func_80011DA8` | 480 (ASM) | n/a | docs/hard.md (matches only with a type pun on the state words 0x80059C50 / 0x80059C54) | n | excluded: overlapping-view device, no 2026-11-01 ruling allows it |

## Results

Figures are lines off and built / expected bytes from `tools/diff.py --nonmatching`. Each kept change has its own commit, and none makes a function worse.

- **logo `Logo_movie_upload`: MATCHING.** The parked constant `one` is gone. A block-scope `s32 last_frame = 1;` beside the parity read gives
  the original's register, and nothing else changes. The functest is kept, and the function has a naming pass (`[sym]`).
- **support `func_801D9388`: stays FUNCTIONAL (device C).** The best device-free form is 30 lines (392 / 380 B), with the
  direction table walked by a pointer cursor (2026-11-01 ruling) and the store order free. The original loads the constants
  0x80/0x40 once into saved registers and indexes the table from a re-formed base; my C rebuilds the base each iteration. No commit.
- **support `func_801D8490`: 8 lines, unchanged.** The empty-paren and prototype angles on `addPrims` still build the two operands in swapped
  a0/a1 order. It was searched before (swfix18, 45 min, best 115), so it was not eligible for this round's permuter run.
- **shl_04 `func_800D8894`: 12 lines, unchanged.** Only the frame differs (0x68 vs 0x48). The 10-25 shared-sibling-slot ruling does not
  apply, because the function's only sibling in the unit is `func_800D8AE4` and the two share no slot. Only a pad local (D5) closes it.
- **logo `func_80011940`: ASM, unchanged.** Record C gives 23 lines (288 / 292 B). The original re-forms `D_80059BC8`'s address before each of
  its three calls. Only volatile (a device) or a per-call address form that the compiler folds gives that. **D1 question:** would a
  per-function setting be allowed (e.g. `-fno-cse-follow-jumps` / no `-fgcse`, untested)?
  - **r2: MATCHING.** Measured per `-fno-*` flag (figures in `docs/compiler.md`, twentieth amendment); only `-fno-expensive-optimizations`
    gets close (15 lines as a whole-file setting), and the function alone in its own file with it MATCHES. The re-formed address is
    `D_80059C40` (the command buffer), not `D_80059BC8`. It matches with or without `volatile` on `D_80059BC8`; the extern keeps
    `volatile` because the CD callbacks write it and the other two LOGO files declare it so.
- **shl_0d `func_800D8988`: 19 lines, unchanged.** A typed sub-record pointer (`LvlRec *`) at `arg0 + 0xBC` reaches 4 lines, but it has only one
  distinct field use. Review r1 refused that as D7, and the 10-26 ruling asks for 2+ field uses. **D7 question:** does the ruling
  allow a sub-record pointer that is used for one field but read twice?
- **shl_04 `func_800D8AE4`: 37 lines, unchanged.** Frame offsets 0x60 vs 0x48, the same D5 pad as `func_800D8894`.
- **shl_06 `func_800D8A6C`: 40 -> 18 lines, committed (`45e3cf1e2`).** f8C is stored before the position reads. What remains is the frame pad (D5) and the
  split symbols `D_800D909C` / `D_800D90A0`, which the original addresses as one 8-byte object (one `lui` base). **r2: merged, 18 -> 12
  lines.** The split was 4 + 0x2C bytes with no gap and no label inside, and only `func_800D8A6C` and `func_800D8E44` use it, so it is
  one 48-byte table `Shl06ShotSize D_800D909C[6]` (`PS1_LAYOUT 0x08`). The size now agrees (448 B). Only the 32 B frame pad (D5) and its
  offsets remain, which the permuter cannot change.
- **shl_03 `func_800D8A7C`: 45 -> 8 lines, committed (`9f12117d3`).** The free path is in the else arm, and f8C is stored before the
  x/y/z reads. Only the 32 B frame pad (D5) remains. A permuter run would not change the frame, so none was run.
  **r2:** the census run (farm job `zhdqy2z3`, 30 min asked, `--where nfs`) scored 0 at iteration 1 and ended at once. The permuter ignores
  stack offsets without `--stack-diffs`, which `tools/permute_farm.py` cannot pass, so this confirms the frame is the whole remainder. No device kept.
- **shl_06 `func_800D8854`: 50 lines, unchanged.** The shl_02 sibling's MATCHING form does not carry over, because this copy's
  frame is larger. The aggregate forms reach 44 lines, but they are D5 devices, so they are not kept.
- **shl_05 `func_800D8928`: 51 -> 15 lines, committed (`0a501c1af`).** The scale entry is read per axis. What remains is the cancelling flag-byte op (D2:
  `x | 1` then `& ~1` around the table read), and it closes only with that device.
- **shl_0d `func_800D8D08`: 78 -> 45 lines, committed (`6cae9b188`).** The beam sub-record is typed (eight field uses), the position view is fixed
  and the segments are walked by record. What remains is the register rotation over the three segment
  pointers, two load-delay nops and the base register of the last loop.
- **support `func_801DA7DC`: 210 -> 196 lines, committed (`0d068bba7`).** The two-pass quad loop is now the two quads it draws, and the scale sign test is
  flipped. The original treats the primitive stores as possible aliases of the `SupScreen` globals: it reloads x through t2 after
  each store, keeps the stores in source order, holds the three colour/clut constants in s0..s2 and uses a 0x10 frame. cc1 2.x CSEs the
  x/y loads in every C form I tried (inline accessors, comma macros, typed views). The earlier best of 129 lines (swfix15)
  drops the PC ordering barriers, which the overlap functest rows need.
- **support `func_801D9C74`: 634 -> 574 lines, committed** (same commit). It uses comma-form accessor macros over an empty inline barrier, so
  a barrier still comes before every access on the PC. `func_801DA7DC` keeps the inline-function accessors, which are closer for it (213 lines
  with the macros).
- **logo `func_80011DA8`:** excluded (overlapping-view device), not looked at.

Permuter: no run this round. No candidate was within 8 lines and unsearched: `func_800D8A7C` reached 8 lines, but only its frame pad differs,
and a permuter cannot change that.
