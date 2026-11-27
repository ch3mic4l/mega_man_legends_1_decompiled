# m7-frc4: frame-sibling study rows, honest frame forms (swfix)

Lane 5, task m7-frc4 r1, base `0189e977c` (no master merge). Rows from m7-frstudy1 (`.team/orch/frstudy1-report.md`): A2 st02
`func_80101CC0`, st05 `func_8012B788`, main `StgFx_refill_spray_entries`; B5 main `func_8002786C`, `func_80035C90`, `func_8003606C`, shl_04
`func_800D8AE4`, st00 `func_80112F70`. Figures are `tools/diff.py FUNC --nonmatching --by-name` differing lines (score), bytes
built / expected. Sibling frames were read from the expected objects (`objdump` of `expected/us/.../FILE.c.o`, every tier), so a
MATCHING sibling counts too. Rulings: `docs/lane-rules.md` through "User 2026-11-10".

Result: 0 MATCHING. One body is byte-identical with an honest frame and is held by another refusal (st00 `func_80112F70`); three
improved and stay FUNCTIONAL (main `func_80035C90` 226 -> 111 (r2), `func_8003606C` 78 -> 58, st05 `func_8012B788` 60 -> 49);
four unchanged. One farm permuter run (st05 `func_8012B788`, job `bpmcks1q`): no zero. The other seven rows got no run (reasons in
the table): five keep a frame or ABI difference no permuter result can close honestly, main `StgFx_refill_spray_entries` already had a
25-minute run with no zero, and st00 `func_80112F70` already builds byte for byte.

## The narrow-slot finding against these rows

None of the B5 rows has a narrow value that is tested and then stored back narrow, so the study's slot rule gives them nothing:
- main `func_8002786C` tests two signed bytes (`lb` +0x171, +0x170) and stores nothing narrow. `s8` locals for both: frame unchanged
  (0x58 against 0x68), 42 lines (was 38). Rejected.
- main `func_80035C90`, `func_8003606C`, shl_04 `func_800D8AE4`: no narrow store at all.
- st05 `func_8012B788` (A2) already has the two 8-byte slots (leaf, frame 0x10, nothing stored to the stack), as the rule predicts.

## Per function

| Unit | Function | Before | After | Frame form | Permuter | Result |
| --- | --- | --- | --- | --- | --- | --- |
| st00 | `func_80112F70` | 13 (596) | MATCH under NON_MATCHING | `VECTOR sc; SVECTOR ang, res; MATRIX rot, mul;` at sp+0x10/0x20/0x28/0x30/0x50: the same offsets as the live locals of same-file sibling `func_80112D14` (frame 0x88, local area 0x10..0x6F in both; 11-07 rule) | none needed (body already identical) | FUNCTIONAL: `mat[10]` writes m[2][2] and the MATRIX padding as one word (refused 11-10; the m7-recon-lane3 merge demoted the 11-03 MATCHING form for these stores) |
| main | `func_80035C90` | 226 (18654), 584 / 988 B | 111 (4352), 980 / 988 B (r2; r1 110 (4347)) | none honest: the locals take the original's order (origin, forward, side, direction, position, picked, delta) but the original's frame is 0xA8 against 0x78: 0x28 B below origin and 8 B between forward and side that no local explains; no same-file sibling (`game_800358F0.c`) has those bytes | none: nearly every remaining line is a stack offset | FUNCTIONAL, body rewritten as the asm runs it (two pool loops, heading re-read per call, winner's position copied with pad 1); functest 101892 checks pass (r2) |
| main | `func_8003606C` | 78 (3795), 452 / 552 B | 58 (3055), 520 / 552 B | none: frame 8 against 0x10 (a leaf; 8 B no local explains, no sibling) | none: the frame cannot close | FUNCTIONAL, record cursor `r = next++` and the `flags \| 1` test as the asm; functest 10836 checks pass |
| main | `func_8002786C` | 38 (476) | unchanged | none: the 16 B at sp+0x10..0x1F match only with an unused `s32 pad[4]`; no function of `game_800203A8.c` has them untouched at those offsets (its sibling under the 11-02 ruling, `Contact_carry_position`, is in `game_800485E4.c`: refused 11-07) | none: the body is already exact apart from the frame | FUNCTIONAL, unchanged |
| shl_04 | `func_800D8AE4` | 37 (793) | unchanged | none: 24 B at sp+0x20..0x37; the two other shl_04 functions (`func_800D8894` 0x68, `func_800D89F8` 0x60) do not have them (800D8894 uses sp+0x30..0x35) | none: the body is already exact apart from the frame | FUNCTIONAL, unchanged |
| st05 | `func_8012B788` | 60 (1810), 372 / 372 B | 49 (1345), 372 / 372 B | frame already right (0x10, two narrow slots) | `bpmcks1q`, aramis-farm, 8 cores, 25 min (1500 s) after 169 s in the queue, 68,917 iterations; best permuter score 625 (base 1750), but only by reusing the loop counter `i` as the midpoint (wrong code) plus a permuter `inline_fn`. Its one honest change, `b` typed narrow, was taken alone | FUNCTIONAL: no `u16 x` copy (the asm has no `andi`), `s16 b` (the asm truncates it with sll/sra 16 before the product); the rest is register allocation; functest 821 checks pass |
| st02 | `func_80101CC0` | 42 (890) | unchanged | frame already right | none: the remaining lines are the call to `Cd_enqueue_2` that passes a leftover a2 (hard-m7-stageasm54); no permuter result can be honest there | FUNCTIONAL, unchanged |
| main | `StgFx_refill_spray_entries` | 131 (12525) | unchanged | frame already right | none: lowest priority; the original writes both loops out (528 B against 208); a 25-minute permuter run (about 10,000 iterations) found no zero and the 23-line hand forms carry devices (its comment) | FUNCTIONAL, unchanged |

## Rejected and logged forms

- main `func_8003606C`, other loop forms (figures as above): pointer in the `for` increment (`r++`) 91 (6475); `&pool[i]` per pass
  69 (2880); a `while` loop with `i++` first 85 (5590). `i++` moved to the top of the body after `r = next++` gives 46 (2375): it
  puts the increment in the delay slot as the original does, but it is a statement order nothing in the logic needs, so it was not
  kept. Left after that: the 8 B of frame, Player_work read through the symbol per access (`lui at` / `addu`) rather than a
  base register, and the first pool's base hoisted out of the player loop.
- main `func_80035C90`, the winner as `&pool[i].pos` and `&pool[i]` written separately: 114 (5107); the kept form reads both
  through one typed `won` record pointer: 110 (4347).
- st05 `func_8012B788`: `u16 x` copy dropped, or typed `s16`/`s32`/`u32`: 66 lines each (score 1780, against 60 / 1810); the
  permuter started from the form without the copy (lower score). After the run: `u16 b` or `s16 b` 49 (1345), `u16 a` 46 (1510),
  `u16 a, b` 56 (1695), `s16 a, b` 59 (1530). Kept: `s16 b`, lowest score.

## r2 (review P2)
- main `func_80035C90`: both `side` arguments add `turn` to the heading sum through `u32` and convert the wrapped result to `s32`
  (`addu` at 0x80035D20 / 0x80035D44; the r1 `s32` sum overflowed for large `turn`), each call still reading the two heading
  halfwords: 110 (4347) -> 111 (4352), 980 / 988 B. The fixture adds nonzero headings (1+0, -1+0, 0x7FFF+0x7FFF,
  -0x8000+-0x8000) with the eight turns including `INT_MIN` / `INT_MAX`: 101892 checks pass (was 101636).
