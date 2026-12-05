# Main map collision rows with shared typed records (m7-mapcoll1)

BASE `e9fadc2e8cd3bccddbecdb2036f7e4eb011d0bfe` is the Step 0 master merge on lane4. Claude Opus 5.5 worked on 2026-12-03, about
00:55–04:25 Pacific. The study wrote the shared records once (`include/mapcoll.h`), then retried the nine FUNCTIONAL rows from their
committed bodies. No row matched; four committed bodies moved closer or kept their distance with typed records.

## The shared records

`include/mapcoll.h` declares `MapCell` (12 B), `MapChain` (12 B), `MapBox` (16 B) and `MapPart` (8 B), each `PS1_LAYOUT`-checked.
Before it, `func_80048EA4`, `Map_ground_height`, `Map_probe_ceiling`, `Map_probe_trigger_part` and `Map_collide_move` each declared
local `Cell` / `Chain` / `Box` / `Part` copies, with the chain fields named differently. The header comment lists each field's readers.
It also holds `MapClipWork`, the 0x6C-byte scratchpad view of `Map_clip_diamond` and `Map_clip_octagon`. Before, it was declared
twice (`DiamondWork`, `OctagonWork`). `Map_ground_height` and `Map_probe_trigger_part` keep their local copies because they are
outside this task's claim; a later naming pass can switch them.

What the records do to the distance (by-name scratch figures, `tools/diff.py FUNC --nonmatching --by-name`):
- `Map_wall_probe` raw byte offsets → typed records: 120 → 82. This is the lever astrapass10 measured (82); it is now committed.
- `Map_trigger_lookup` raw → typed: 43 → 43 when the part type goes to `Map_part_slope_height` as `(u8)part->type` (the asm's
  `lbu`); passing `part->type` gives 44.
- `func_80048EA4`: a typed `MapBox *` cursor with a `MapChain` local gives 80 against the raw cursor's 64. The raw cursor stays
  and only the type names changed.
- `Contact_push_out`: typed box and part cursors 100 (also with a raw part cursor: 101) against the raw cursors' 77. It stays raw.

## Rows

Figures are differing lines from `tools/diff.py FUNC --nonmatching --by-name` in MJS scratch jobs (batches 261203-013143-790891,
261203-014648-cdb3e6, 261203-021122-160d6c). The committed tip measured linked (`--nonmatching`, lane job 261203-020924-684d34
at `8de53609c7`) is in the last column. The time is the wall time each row had in this task's three batches, not 25 minutes each
(each MJS round took 15–40 minutes of queueing and publishing).

| Row | Function | Before (by name) → best | Forms | Forms tried (differing lines) | Result |
|---|---|---|---:|---|---|
| F074 | `Map_collide_move` | 126 → 105 | 16 | Countdown entry 126; cell/tile at function scope 126; both 126; plus count declared before pass 121; skip, res or cnt at function scope 121 each; adjust block plain 131 (and on 121: 126); `tile` reused for the result 107; `cell` reused for dx 116; dy before dz 130; single return 109; dominant-axis test nested 105; nested and single return 107. | **Committed** at 105 (`7ecd9fe6ea`; the 107 form measured 109 linked at `8de53609c7`). fablepass7's 33-line experiment form was not in git (its variants are not in `hard-m7-fnlmain9-variants.md`), so this started again from the committed body. |
| F082 | `Map_trigger_lookup` | 43 → 43 | 7 | Typed records, full `part->type` 44; `(u8)part->type` 43; part pointer at its declaration 45; type local 44; cells as do-while 46; floor s32 43. | **Committed** the typed form (43, linked 45). The residue is still the box test's one-argument call (m7-lane6big8). |
| F079 | `Map_clip_octagon` | 138 → 129 | 7 | Negated `d` 136; low-word products 138; `f` s32 146; clamp then store 143; chained prologue assignments 131; chained + negated 129 (score 5965 → 7115); chained with s16 locals 140. | Not committed: the 129 form has a higher score. astrafar1's 69 form is not in the committed body either. |
| F078 | `Map_clip_diamond` | 87 → 83 | 7 | Reads inline in the prologue 83; reversed `d` 91; octagon's prologue 90; dx first 87 (and with inline reads 83); no px reload 87; s32 locals 93. | Not committed: 83 at 428 vs 448 B, the same as astrapass9's best; the adjustment arithmetic still differs. |
| F067 | `func_80048EA4` | 64 → 64 | 7 | Typed `MapBox *` cursor 80; typed cell with raw cursor 80; cells as do-while 80; u16 type 83; count before the test 81; `top - 1` written out 84; cell slot pointer 80. | Raw body kept (linked 66); shared type names only. |
| F070 | `Map_probe_ceiling` | 104 → 88 | 9 | Parts as do-while 90 (812 B); u32 type 102; cells as while 104; height in one expression 107; y1 first 105; do-while + u32 type 88 (score 3617 → 3949, 812 vs 764 B); count at top 90. | Not committed: the 88 form grows the function by 48 B and raises the score. |
| F071 | `Map_wall_probe` | 120 → 81 | 10 | Typed records 82; typed + do-while cells 84; continue form 82; count read early 81 (score 2787); field-first sums 103; u32 flip 82; mask local 86; no cell local 82; part pointer at declaration 85; point pointer 135. | **Committed** the typed form at 82 (score 2042; the 81 form scores 2787). |
| F076 | `Map_edge_move` | 57 → 57 | 8 | Probes declared first 57; reversed declarations 57; ternary probe 57; or-test 66; pos copy 67 (a device, measured only); probe_y declared first 57; reordered none test 59; nested none test 57. | Unchanged: the arg0/first-probe s1/s2 swap (m7-mainuntried3) does not respond to declaration order. |
| F084 | `Contact_push_out` | 77 → 77 | 9 | Typed records 100 (u16/u32/s32 type alike, skip mask, init declaration); typed box with raw part 101; `hit` reused for the result 92; `pass` reused 122; pass declared first 77. | Unchanged. |

## Fix round (m7-mapcoll1fix1 r1)

Figures are differing lines from `tools/diff.py FUNC --nonmatching --by-name`, from the BASE body each row was committed at (MJS
scratch jobs f1-f56, 2026-12-03 and 2026-12-04). By-name figures count every shifted address (5 points a line), so a low score with
only such lines is a match. Active minutes are this round's form work per row, summed from the time log's clock stamps without the time
the MJS jobs took (a span shared by rows is split evenly). The stamps have minute resolution, so each cell gives the sum of the
spans and the sum with one more minute per span. The first version of this table gave higher single figures (72 minutes in all)
that the log does not support; the spans add up to 42. By the spans, no row reached 25 minutes: five rows matched, three match except for one refused copy, and
`Map_trigger_lookup` stopped at a refused call form.

| Row | Function | Active minutes | Forms | Forms tried (differing lines) | Result |
|---|---|---:|---:|---|---|
| F074 | `Map_collide_move` | 7.1–33.3 | 309 | Declaration, grid and register-pressure forms 105 -> 57 -> 37 (score 1400 -> 220, registers only); cell loop with `goto` 33; early exits 18; both tests in one condition: 15, all address shifts. | **MATCHING** (`e7e1864d82`). |
| F076 | `Map_edge_move` | 5.2–12.4 | 25 | Edge delta in a local 52; y per arm 37; tail forms 32 and lower. | **MATCHING** (`a1edeb3bd9`). |
| F078 | `Map_clip_diamond` | 7.3–15.0 | 91 | Work fields by address 87 -> 51 -> 3 with the midpoints written out. | **MATCHING** (`d6f7f4e9d2`). |
| F079 | `Map_clip_octagon` | 4.3–14.0 | 131 | Same steps 138 -> 80 -> 25; placement of the clamp. | **MATCHING** (`2ee2615ba8`). |
| F084 | `Contact_push_out` | 6.0–15.3 | 54 | Point through one pointer 77 -> 33 -> 28; three F1 boundaries matched (FAKEMATCH, since replaced); a refused box steps on where it fails: match. | **MATCHING** (`878a4f10a9`), no device. |
| F067 | `func_80048EA4` | 3.7–14.7 | 77 | Snapshot forms 64 -> 50; direct copy with typed chain and early exits: 3 lines, shifts. | Committed at 50; **byte-identical with the direct copy** (MC-Q1). |
| F070 | `Map_probe_ceiling` | 2.5–15.9 | 84 | Scratchpad halfwords read through a struct member 55 -> 29; stepped height 16; early exits: 4 lines, shifts. | Committed at 38; **byte-identical with the direct copy** (MC-Q1). |
| F071 | `Map_wall_probe` | 1.4–8.9 | 58 | Direct copy 59; early exits for boxes 41; also for parts: 12 lines, shifts. | Committed at 49; **byte-identical with the direct copy** (MC-Q1). |
| F082 | `Map_trigger_lookup` | 4.5–13.4 | 77 | Declaration forms 43; F1 boundaries 35; early exits 14 (1144 vs 1140 B, score 715); the angle in a local, read before the identity's first word 11 (score 595); the copy's address in a local that the call also gets 26 (a2, not a1), 62, 13. | Committed at 11. **Byte-identical with the one-argument call** (MC-Q2; measured only). |

### Question MC-Q1: the probe point's direct copy

**Answered** (user 2026-12-04: yes; applied by m7-mapcoll2, outcome in `hard-m7-mapcoll1-variants.md`).


`func_80048EA4`, `Map_probe_ceiling` and `Map_wall_probe` copy the 8-byte point straight to scratchpad 0xC0. Their functests also
pass a point at scratchpad 0xBC, which overlaps it, so the plain struct copy is undefined there and [P5] refuses it. Where a caller
overlaps, the asm loads both words before it stores, which the macro `PS1_COPY_OVERLAP` (FP8-Q1, on branch `swfix`, not merged) gives
on both sides: the PS1 assignment, memmove on PC. The ruling admits that macro for `func_80049C54` only. **Question for the user:**
may the macro also be used for these three functions? The three bodies in `hard-m7-mapcoll1-variants.md` are byte-identical apart
from that copy, and one line each would make them promotable. The `Map_probe_trigger_part` snapshot (hard-m7-retry31a) is the same case.

Read as two unaligned words (defined under overlap, no macro), the point copy does not match: cc1 compiles a packed `u32` to byte
loads (66, 71 and 58 lines) and a packed 32-bit bitfield to plain `lw` (19, 21 and 27). Only the block move gives the original's
`lwl`/`lwr` pairs, so more forms of these three rows cannot settle the question.

### Question MC-Q2: the trigger lookup's one-argument call

**Answered** (user 2026-12-04: yes, narrow: class `incompatible-call` for this one call; applied by m7-mapcoll2).


`Map_trigger_lookup` calls the box test with the box alone; a1 keeps the address 0x1F8000C0 the point copy left there. With the call
through a one-parameter function type and nothing else changed, the committed body is byte-identical (7 lines, all address shifts;
job f58, 2026-12-04). That call is the refused `incompatible-call` form ([P5]), and the committed body passes the address as the second argument
instead. A local that holds the address for both the copy and the call does not help: cc1 splits its load and puts it in a2.

## Notes for later passes

- The typed records (`MapBox *` cursor, `MapPart *` part, `MapChain` local) match in the probes and in `Map_collide_move` once the
  refused boxes step on by themselves (next note). Before that the raw cursors measured closer, which was misleading.
- **Let each failed test step on by itself.** `if (bad) { ent++; continue; }` before the fall-through `ent++` makes cc1 merge the
  tails, as the original does, and counts the extra uses: the box cursor then outranks the part pointer, which no declaration order
  or single device does. It matched `Map_collide_move`, `Contact_push_out` and the three probes.
- Read scratchpad halfwords through a struct member (`((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vy`, or a small struct at 0x124);
  a cast read lets cc1 hoist the address into a saved register. Do not use `const` on those pointers: cc1 keeps the read in a register.
- Write `h` and `depth` in steps (`h = tile & 0x1F00; h >>= 1; ...`) where the original reuses one register per value.
- By-name diffs: shifted addresses cost 5 points a line, so score = 5 x lines is a match.
- `make pc` builds on lane4 (the closure note in the first version of this file is out of date).
