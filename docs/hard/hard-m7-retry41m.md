# m7-retry41m r1

Baseline `2d530adea3d942eb37aa2cee845f9e9f3fe2065a` (decomp). The 20 main `codegen` rows of the functriage3 census last measured before
2026-11-12. In-place figures: `tools/functriage.py --only ... --inplace` on the baseline (the body linked with its wrapper removed,
`tools/diff.py`, address-resolved). Forms measured by hand with the body in place (linked) or with `tools/diff.py --nonmatching`
(marked `nm`). Farm permuter runs: `tools/permute_farm.py --where nfs --cores 8`, one at a time, at most 1800 s.

The edited-body FAKEMATCH tool support (lane1's m7-rulings1) is not on this branch (no commit names it): a row that would need it is
recorded as "FAKEMATCH candidate, tool pending".

Open-branch check (orchestrator test, 2026-11-19: `git diff master <b> -- FILE` non-empty and `git log --no-merges master..<b> -- FILE`
lists a commit): none of the pool's files (`game.c`, `game_80017618.c`, `game_800203A8.c`, `game_8002D004.c`, `game_80031618.c`,
`game_8003545C.c`, `game_80037534.c`, `game_8003BE40.c`, `game_80043F34.c`, `game_800485E4.c`) is changed by farmhits, lane3, lane4,
lane6 or swfix. (A triple-dot `--name-only` listing had shown lane3 on three of them; that was the merge-base artifact.)

| Row | B | In place on the baseline | Forms measured (this task) | Permuter | Result |
|---|---:|---|---|---|---|
| `func_800316BC` | 120 | 26 lines (124 / 120 B) | The pool word read once into `used` before the loop, the slot indexed `Pool_classC0_records + i * 0x24` in the found arm: **3 lines in place, 120 / 120 B** (nm 2 / 60). Left: the +0x10 clear is scheduled before the in-use word's reload (the asm puts it after the `srlv`). The clear moved last or after the bit set: 3 lines, scores 120 / 215; `used` assigned apart from its declaration ties. | `naep11np` (8 cores, 1500 s, 79,785 iterations): best 60 = the start | FUNCTIONAL, body kept closer (4f5b3de8b). Same form and leftover as retry36b's "indexed slot" (3 / 65). |
| `func_80031734` | 120 | 26 lines (124 / 120 B) | The same form as `func_800316BC`: **3 lines in place, 120 / 120 B**, the same leftover. | (shares `naep11np`'s answer: same code shape) | FUNCTIONAL, body kept closer (4f5b3de8b). |
| `func_80012BC4` | 188 | 26 lines (192 / 188 B) | Not retried: retry36b (2026-11-17) measured three forms (24..40 lines) and found register and initialization scheduling. | none | FUNCTIONAL, unchanged. |
| `func_8005DE28` | 276 | n/a | Excluded: no longer FUNCTIONAL on the baseline (MATCHING as `Map_stage_marker_draw`, retry36b). | none | excluded |
| `func_80046A0C` | 296 | **MATCH** (as `Stage_effect_pickup_test`) | The FUNCTIONAL body already built byte-identical; its device was the cast-read of byte arrays as halfwords (not a FAKEMATCH class). Retyped the tables honestly: `Pickup_reach` `u16 [][4]` and `Pickup_amounts` rows `PickupAmounts { u16 zenny[4]; u16 other[4]; }` (splat's `Pickup_life_amounts` is the `other` half): **MATCH** linked, no cast. devicelint 0, formlint clean. | none needed | **MATCHING** (f891ff535), naming pass 64c2e2d69 |
| `func_80031AA4` | 328 | 42 lines | Not retried: only the scalar extern for an array object matches (refused UB, user 2026-10-28, named for this function). | none | FUNCTIONAL, unchanged. |
| `Cd_supervise` | 336 | 17 lines (340 / 336 B) | Not retried: matches only in a one-function file with `-fno-expensive-optimizations` and a scalar `Cd_result` (refused UB; `docs/hard.md`, 2026-10-28). The original rematerializes `Cd_result`'s address before each call; the C keeps it in s0. | none | FUNCTIONAL, unchanged. |
| `func_8003A264` | 336 | 5 lines | Only the `D_80098688` load: the target loads it after the two 0x200 stores, cc1 hoists it above them (and 0x200 moves to v0). The permuter's best (height stored before f24): 5 lines in place, the same. | `nbbsp1mv` (1500 s, 30,030 iterations): best 160 against 170 unlinked, no linked gain | FUNCTIONAL, unchanged. |
| `func_80039E50` | 348 | 8 lines | The twin of `func_8003A264` (`D_800A3964` hoisted above the 0x200 stores). | (shares `nbbsp1mv`'s answer) | FUNCTIONAL, unchanged. |
| `func_80019DE0` | 436 | 25 lines | The stores are in the asm's order in the C; cc1 schedules the six 0x7F halfword stores before the two zero stores (`D_80098788`, `D_80098958`), and the target loads 0x7F into v1 first. | not run (one job at a time; time box) | FUNCTIONAL, unchanged. |
| `func_8004EF90` | 448 | 87 lines (428 / 448 B) | Not retried within the time box. | none | FUNCTIONAL, unchanged. |
| `func_80035724` | 452 | 17 lines (432 / 452 B, link fails) | Not retried: the body still has an unused pad local (`s32 pad[4]`, a device) and is 20 B short. | none | FUNCTIONAL, unchanged. |
| `Moji_start_slot_message` | 476 | 11 lines | Register choice only: `slot` in s2 and the 0x40000 mask in s3 (target the other way). Hand: the first test through `Moji_work[slot]` (nm 68 lines, 504 B), `record` set before the guard (nm 37 lines, 480 B), the two locals swapped (11, unchanged). | `nc9zvohb` (1500 s, 13,603 iterations): best 30 / 40, all devices: the two `Moji_work[4]` stores duplicated in both arms of an `if (text)` (D12), a constant parked in `new_var` (0x80, 0), a moved independent store | FUNCTIONAL, unchanged. |
| `func_800414F0` | 604 | 39 lines (596 / 604 B) | Not retried: retry35a's defined-arithmetic forms miss (42 lines). | none | FUNCTIONAL, unchanged. |
| `func_80019210` | 692 | 15 lines | Register choice only: the display-buffer pointer (`D_80098934[0]`) and the row offset `disp_buf * 0x480` swap a1/a2. The body also keeps two older devices (`band_alias`, `disp_buf = 1` in the counter store). | `ne6xn32s` (1200 s): **score 0** at iteration 68 with `u32 *new_var = D_80098934; shade_db = (ShadeDB *)new_var[0];`, a one-use address local the asm does not hold apart (`lui a1; lw a1`): linked in place (`buf_word`) **MATCH** | **FAKEMATCH candidate, tool pending** (edited body, class D7 one-use pointer; the body's older `band_alias` and `disp_buf = 1` devices would need their classes checked too). Not committed. FUNCTIONAL, unchanged. |
| `func_80049470` | 764 | 104 lines (768 / 764 B) | Not retried within the time box. | none | FUNCTIONAL, unchanged. |
| `func_800272D0` | 936 | 137 lines | Not retried within the time box. | none | FUNCTIONAL, unchanged. |
| `func_8002E3D0` | 984 | 214 lines (992 / 984 B) | Not retried within the time box. | none | FUNCTIONAL, unchanged. |
| `func_80046B34` | 1028 | 52 lines (1032 / 1028 B) | Not retried within the time box. | none | FUNCTIONAL, unchanged. |
| `func_80049C54` | 1036 | 13 lines (1028 / 1036 B) | `part` read after the four box stores, as the asm does: **1,036 / 1,036 B**, 15 lines, score 90 (was 310), register choice only (the masked header in s4 where the target uses a temp; s1/s2 for the cursor and `part`). A `list` local for the header: 20 lines; a ternary on `list[1]`/`list[2]`: 20; the two loop locals swapped: 15. | `nd6xkz7v` (1500 s, 54,733 iterations): best 15 with the whole body after the first test wrapped in `do { ... } while (0)` (the reload-block device), not 0 | FUNCTIONAL, body kept closer (4f5b3de8b). |

## Notes
- `Stage_effect_pickup_test`: the first MATCH form typed the tables as rows (`u16 [][4]`, `PickupAmounts { zenny[4]; other[4]; }`). The
  sanitizer suite (`make pc-san-test-farm`) then failed its functest: `index 4 out of bounds for type 'u16 [4]'` (the asm does not bound the
  entry f0A to 4, and the fixture drives larger entries). The committed form keeps flat `u16 []` arrays with row pointers
  (`kind_row = table + kind * 4`, `amounts = Pickup_amounts + row * 8`, `Pickup_life_amounts` its own `u16 []`): MATCH, no casts, no bound.
- The permuter's isolated compile of `func_80019210`'s unchanged body: 42 lines unlinked (`--nonmatching`), 15 linked; the search hit 0
  only with the address local above.
- `docs/naming.md` is 49 bytes under the 512 KiB hygiene cap: the naming pass's two rows are in `docs/naming-log.md` (m7-retry41m r1).

## m7-retry41mfix r1 (review fixes)

Baseline `d9e280fa106c9add1e3bba2cc721043772752c70`. Forms measured with `tools/diff.py --nonmatching` (lines / score / built:target B);
farm permuter runs `tools/permute_farm.py --where nfs --cores 8 --time 25m`, one at a time.

- `Stage_effect_pickup_test` (296 B) is **FUNCTIONAL again** (88994f5c7): it builds byte-identical, but its indexes leave the linked
  objects (mode byte Game_stage_mode 1 reads `Pickup_amounts + 8` = 0x8008A688, the fixture's mode -2 reads before `Pickup_life_amounts`, kind 1
  entry 4 reads 0x80097EFC inside `Stage_pickup_spray_angle_steps`). No linked object covers those extents, so the flat tables are a bound overrun, not an
  honest representation. Body, fixture and names kept.

| Row | B | Forms measured (this round) | Permuter | Result |
|---|---:|---|---|---|
| `func_80019DE0` | 436 | the store-order candidate of r1 (stores in the asm's order) is the committed body | `nfjycjay` (1500 s, 213,326 iterations): base 690, best 130, only with 0x7F parked in the loop counter `i` for the six stores and `SsSetSerialVol` (parked constant, refused 11-01/11-02), not 0 | FUNCTIONAL, unchanged |
| `func_80012BC4` | 188 | base 27 / 1435 / 192:188; `slot[i]` indexed 42 / 1815 / 180; the kernel word read through `PS1_KUSEG_P(u32, PS1_KVAR_TCB)` (KUSEG, as the asm's `lw 0x110($zero)`; KSEG0 alias on PC) 36 / 1755 / 184: the first read now matches, the loop lacks the asm's `0x100` base register and its reload of `slot->tcb` after the store; `PS1_KUSEG_P(u32, 0x100)[4]` the same 36; the permuter's order (the `slot->tcb` store before sp/gp) **22 / 995 / 188:188** (committed 9fb77d837 as the FUNCTIONAL body; the order moves the kernel read above independent stores, refused for MATCHING 11-04/11-09) | `nheccz05` (1500 s, 190,178 iterations) from the KUSEG form: base 1400, best 480 with that store order, not 0 | FUNCTIONAL, body closer |
| `func_80035724` | 452 | base 17 / 1000 / 432:452 (with the pad); without the pad local 30 / 1186; the hit-slot test written whole in each `side` arm 17 (with the pad) / 30 (without): gcc still cross-jumps the arm tails | retry19b's `8g19l9ga` searched the committed body (with the pad; best 490 only through a `volatile long long` return). m7-retry41mfix2: `nk8ny1lu` (1500 s, 52,130 iterations) from the pad-free form (30 / 1186, no pad, no `volatile`): base 2315, best 360, only by reusing `fx` as the slot pointer (the later `fx` stores then land in the actor record: a different program) plus `do { } while (0)` and `if (1)` wrappers; next 540 the same `fx` reuse; not 0 | FUNCTIONAL, unchanged |
| `func_800414F0` | 604 | base 39 / 1742 / 596:604; the six probe stores in the asm's order 38 / 1731; the same with the `a` reads after the `v1` stores 38 / 1731; that with `a.vx >> 16` reads instead of the halfword cast reads 38 / 1731; the shifts alone 39 / 1742 | not rerun: m7-userpath3's 30 min run on this body (best 920, `docs/hard-ptrorder.md:66`); 38 lines is not a near-match (`CLAUDE.md`, per-function loop: the permuter for near-matches only) | FUNCTIONAL, unchanged |
| `func_80046B34` | 1028 | base 54 / 1535 / 1032:1028; the first spray's three +0x3E copies as one chained assignment (the asm loads +0x3E once) 36 / 1535 / 1024; plus the second spray's colour after +0x34 **32 / 1320 / 1024** (committed 495a890e1); the row pointer formed inside the loop 53 / 2147 and 49 / 1932; `count = spec & 0xFF` without `count_a` 32 / 1320 | `ngh3prll` (1500 s, 34,880 iterations) from the closer body: base 695, best 460, only with a one-use `new_var = D_8008A5A8` (D7) and `(8 * row_b) * 2`, not 0 | FUNCTIONAL, body closer |
| `func_8004EF90` | 448 | base 87 / 4895 / 428:448; the scratchpad record as a constant address (no base pointer) 87 / 4895; plus each absolute value as the reverse subtraction (the asm's negative arm) 91 / 4660 | not run: 87 lines, not a near-match (`CLAUDE.md`) | FUNCTIONAL, unchanged |
| `func_80049470` | 764 | base 106 / 3627 / 768:764; the point copied straight to scratchpad 0xC0 as `func_800497CC` does (no stack copy, no `PS1_ORDER`) 74 / 2638 / 736 (committed 8f521d1d9, withdrawn in m7-retry41mfix2 1f8e372fd: the fixture's caller passes scratchpad 0xBC, so the struct copy overlaps 0xC0 by four bytes, undefined in C; now a local snapshot without `PS1_ORDER`, **106 / 3627 / 768**; two `Bytes4` word copies, loads before stores, 112 / 4184 / 792); the mask's `^ 0x8000` at its use 75 / 2643; plus the inner `goto` loop as `do { } while (cnt != 0)` 62 / 2801 / 776; the do-while alone 65 / 3317 / 780 | not run: 62+ lines, not a near-match (`CLAUDE.md`) | FUNCTIONAL (the closer body withdrawn as undefined; snapshot form) |
| `func_800272D0` | 936 | base 140 / 6110 / 908:936; `delta` declared after the loop state 140 / 6110; the direction pair declared first 140 / 5883: register roles differ from the prologue on | not run: 140 lines, not a near-match (`CLAUDE.md`) | FUNCTIONAL, unchanged |
| `func_8002E3D0` | 984 | base 214 / 14197 / 992:984; `blk->vtx` read before the vertex-count test (the asm loads it first) 213 / 14176 / 988; plus the vertex loop as a do-while under that test 212 / 13754 / 984:984: the asm keeps the GTE output cursors and the six preload words in saved registers (frame 0x38 against 0x18) | not run: 212 lines, not a near-match (`CLAUDE.md`) | FUNCTIONAL, unchanged |

Tiers of the 20 rows after this round: 0 MATCHING, 0 FAKEMATCH, 19 FUNCTIONAL (9,928 B; 5 bodies closer over both rounds: r1's 3 and this round's `func_80012BC4`, `func_80046B34` (`func_80049470`'s closer body withdrawn in m7-retry41mfix2: an overlapping copy); the 18 rows of r1, 9,632 B, plus
`Stage_effect_pickup_test`, 296 B), 1 excluded (`func_8005DE28`, already MATCHING as `Map_stage_marker_draw`, 276 B).
