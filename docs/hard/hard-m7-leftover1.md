# m7-leftover1 r1: FUNCTIONAL and ASM leftovers in shl_03..shl_0d, support, st1b, st1c, logo

Step 0 census at merge `3907fccf3` (master `cba317558`), before any code change. Pool: every FUNCTIONAL or plain ASM
function of the nine units that belongs to no family of two or more copies (`tools/families.py --json`, matched by unit and
name). Lines off and bytes from `tools/diff.py FUNC --unit UNIT --nonmatching` (built / expected B). "Earlier rounds" from
`git grep -n FUNC -- docs/`. Overlays and LOGO build at -G0 (no flag changes in this task).

Excluded as family members (not in the pool): shl_05 `func_800D935C` (9 copies), st1b `func_8010A380` (8), st1b
`Stg_intro_step` (6), st1c `func_801010C0` (18). st1b and st1c have no other leftovers.

| overlay | function | bytes | lines off | earlier rounds | permuter run | in / excluded |
|---|---|---:|---:|---|:-:|---|
| support | `func_801D9388` | 380 / 380 (device C); leftover2 r1 plain 388 / 380 | 0 (device C); earlier device-free best 30; leftover2 r1 best 38 | devsweep2; stageasm54; leftover1 r1 | n | leftover2 r1: FUNCTIONAL; remove parked scale and early selection read: 38; record/table cursors 57-58, independent scale stores 39-40; no improvement on earlier device-free 30 |
| logo | `Logo_movie_upload` | 176 / 176 | 0 (device C); **MATCHING in r1** | devsweep1 (D4 parked constant `one`; plain form 2 lines off) | y | in, short look only: no ruling allows a parked constant; a different natural form of `1 - parity` is the only angle |
| support | `func_801D8490` | 148 / 148 | leftover2 r1: 8, unchanged | swfix13/15/18; leftover1 r1 | y (earlier 45 min, best 115) | leftover2 r1: FUNCTIONAL; inline addPrims operand/register order; local head/tail, offset and OT expressions did not improve it; missing-parameter ruling does not license extra arguments |
| logo | `func_80011940` | 292 / 292 | 0: **MATCHING in r2** (own file `src/logo/main_80011940.c`, `-O2 -fno-expensive-optimizations`, D1 amendment 2026-11-02) | docs/hard.md (address re-formed before each of three calls) | y (two runs, best 750) | in: closed in r2 by the per-function setting |
| shl_0d | `func_800D8988` | 212 / 228 | leftover2 r1: 19, unchanged | leftover1 review r1 | n | leftover2 r1: FUNCTIONAL; explicit level if/else and early return stay 19; +0xBC pointer still has only one distinct field and is refused |
| shl_04 | `func_800D8AE4` | 352 / 352 | leftover2 r1: 37, unchanged | stageasm26; leftover1 r1 | n | leftover2 r1: FUNCTIONAL; original frame 0x90 vs C 0x78; gap sp+0x20..0x37 has no identified sibling at those exact offsets |
| shl_06 | `func_800D8854` | 544 / 536 | leftover2 r1: 50, unchanged | stageasm26/54; leftover1 r1 | n | leftover2 r1: FUNCTIONAL; sequenced split RNG stays 50, word aim stays 50 (540 / 536 B); no frame-shaping aggregate added |
| shl_05 | `func_800D8928` | 608 / 616 | leftover2 r1: 15, unchanged | stageasm26/54; leftover1 r1 | y (earlier best 180) | leftover2 r1: FUNCTIONAL; independent flag-store placements stay 15, state-reset order 18; no cancelling flag operation kept |
| shl_0d | `func_800D8D08` | 768 / 776 | leftover2 r1: 45, unchanged | stageasm26; sweep97; leftover1 r1 | y (earlier best 795) | leftover2 r1: FUNCTIONAL; word counter/range locals and point declaration order stay 45; saved-register rotation, two hazard nops and final-clear base remain |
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
- **logo `func_80011940`: ASM, unchanged.** Record C gives 23 lines (288 / 292 B). The original re-forms `D_80059BC8`'s address before each of
  its three calls. Only volatile (a device) or a per-call address form that the compiler folds gives that. **D1 question:** would a
  per-function setting be allowed (e.g. `-fno-cse-follow-jumps` / no `-fgcse`, untested)?
  - **r2: MATCHING.** Measured per `-fno-*` flag (figures in `docs/compiler.md`, twentieth amendment); only `-fno-expensive-optimizations`
    gets close (15 lines as a whole-file setting), and the function alone in its own file with it MATCHES. The re-formed address is
    `D_80059C40` (the command buffer), not `D_80059BC8`. It matches with or without `volatile` on `D_80059BC8`; the extern keeps
    `volatile` because the CD callbacks write it and the other two LOGO files declare it so.
- **shl_0d `func_800D8988`: 19 lines, unchanged.** The 11-02 clarification refuses the `+0xBC` typed pointer: two reads of one field are one distinct field. leftover2 r1 explicit saturation branches and early return also stay 19 (212 / 228 B).
- **shl_04 `func_800D8AE4`: leftover2 r1, 37 lines, unchanged (352 / 352 B).** Original frame 0x90 versus C 0x78; its gap sp+0x20..0x37 is distinct from the now-allowed update slot sp+0x10..0x2F. No same-offset sibling was identified; no pad added.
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

leftover2 r1: shl_03 `func_800D8A7C` is MATCHING (8 -> 0 lines, 496 / 496 B), with the original
shared sp+0x10..0x2F slot of the shot-update siblings in shl_04 and shl_06. Existing functest retained.

leftover2 r1: shl_04 `func_800D8894` is MATCHING (12 -> 0 lines, 356 / 356 B), with the original
shared sp+0x10..0x2F slot of shl_06 `func_800D8A6C`. Existing functest retained.

leftover2 r1: shl_06 `func_800D8A6C` is MATCHING (12 -> 0 lines, 448 / 448 B), with the original
shared sp+0x10..0x2F slot of shl_03 `Shl03_update_shot`. Existing functest retained.

## leftover2 r1 retry notes (lane4)

All ten assigned functions were remeasured; only shl_03 `Shl03_update_shot`, shl_04 `Shl04_update_follow`
and shl_06 `Shl06_update_shot` became MATCHING. Their original frames share an unused sp+0x10..0x2F
slot, allowed by the 11-01/11-02 sibling ruling even when the total frames differ. In the originals the
saved-register starts are +0x30 (shl_03/shl_06); shl_04 uses its rotation vector at +0x30 and saves from
+0x58. The comments name these siblings. Existing independent functests remain, with their renamed keys.

Support `func_801D8490`: local head/tail or combined chain 29 lines (144 / 148 B), inlined display-buffer
expression 26 (156 / 148 B), scratch offset/tail arithmetic, OT local and explicit link macros 8 (148 / 148 B).
`addPrims` expands inline; no function-call prototype change can fix this ordering.

Support `func_801D9388`: removing both devices gives 38 (388 / 380 B). Walking only the copy table
57 (364 / 380 B); walking icon rows or a combined byte-table cursor 58; independent scale/colour store
orders 39-40. None improves the earlier honest 30-line result, so its existing FUNCTIONAL body remains.

No new permuter job: the remaining eight-line body was already searched, the three new matches need no
search, and all other remaining bodies exceed eight lines. No new ruling is requested. Ranked rest:
support 8490 (8, searched), shl_05 8928 (15), shl_0d 8988 (19, refused D7), support 9388
(earlier device-free 30), shl_04 8AE4 (37, isolated frame gap), shl_0d 8D08 (45), shl_06 8854 (50).
