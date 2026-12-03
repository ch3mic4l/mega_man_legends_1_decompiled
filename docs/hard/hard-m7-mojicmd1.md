# m7-mojicmd1: the Moji script commands (F090, F088, F086, F085, F091)

BASE `fc10f0a8c63a822e8de4b80627512194c3a2b722` (Step 0 merge of master). Claude Opus 5.5, lane `decomp`, 2026-12-02 from about 22:00 to
about 23:45 PST of form work. Every form was scored in MJS: each batch job (image `localhost/mml-job:0868c6101bb33660`, revision
`8c44f21047d6e95eee12c4d48ffc2dd11bcdf480`) spliced each candidate body into its function's `#ifdef NON_MATCHING` arm and ran
`tools/diff.py FUNC --nonmatching --by-name`. "Lines" below are that tool's differing lines, sizes are ours/original. All five
functions stay FUNCTIONAL; four got a nearer body, one kept its own.

The batch scores were taken with the symbols compared by name (the spliced source leaves the linked ELF stale). The by-address
figures of `tools/diff.py FUNC --nonmatching` on a fresh build (MJS `261202-234030-96cfa5`, BASE and 0c906e8cc0) are the ones in the
source comments: E9 162 → 47, CE 48 → 27, B8 71 → 58, run_windows 72 → 57, build_window_prims 52 → 51 (its body unchanged; the
one line is address drift from B8's smaller size). The table below and the sections give the by-name figures.

| Row | Function | Lines before → after | Forms | Result |
|---|---|---|---:|---|
| F090 | `Moji_cmd_E9_number_entry` | 151 → 32 (1,824/1,828 B) | 46 | nearer body committed (611780f9d1) |
| F088 | `Moji_cmd_CE_name_entry` | 41 → 21 (1,312/1,316 B) | 45 | nearer body committed (af8ad78af5) |
| F086 | `Moji_cmd_B8_answer_list_build` | 64 → 49 (920/928 B) | 42 | nearer body committed (0c906e8cc0) |
| F085 | `Moji_run_windows` | 43 → 28 (1,976/1,980 B) | 38 | nearer body committed (2eaa0c0b7e) |
| F091 | `Moji_build_window_prims` | 50 → 50 (best tried 47, 564/556 B) | 18 | body kept |

## The script-cursor view (2fc3b3a494)

`include/mojislot.h` gains `MojiScriptCmd` (the opcode byte and argument bytes at the parse position `w6C`) and `MojiTextCell`
(the three-byte cells the entry commands edit, `colour` at +1 and `glyph` at +2), with `MOJI_SCRIPT_CMD(slot)` and
`MOJI_ENTRY_CELL(slot, k)`. Readers of the script across the five functions:

| Function | Reads | Moves w6C |
|---|---|---|
| `Moji_run_windows` | `op` (below 0x84 a glyph, else the handler index into D_8008A91C) | +1 per glyph; the handlers move it for commands |
| `Moji_cmd_B8_answer_list_build` | `arg[1]` (the entry of an empty list); the answer bytes before +7 of a list of 1..4 | +7 |
| `Moji_cmd_CE_name_entry` | `arg[0]` (cell count, into b72); cells `glyph` and `colour` | +2 when the entry closes |
| `Moji_cmd_E9_number_entry` | `arg[0]` (cell count, into b72); cells `glyph` and `colour` | +2 when the entry closes |
| `Moji_build_window_prims` | none | none |

E9 and CE use the view; with the view their scores did not move (E9 41 = 41 and CE 21 = 21 in batches b17 and b19). B8 keeps its byte
reads, as it has no new body.

## F090 Moji_cmd_E9_number_entry (151 → 32)

Seeded from astrafar6's prose (its 36-line control shifted a byte by 24 to test it for zero; not used). In order of gain:
- The sum in two statements (`D_800987E0 *= 10; D_800987E0 += glyph - '0'`): 150 → 67. The biggest step.
- The pad tests under one `if (slot->cnt <= 0) { ... } else { slot->cnt--; }`, `ret = 0` just before the cursor load, the blink step
  without a `step` local, the set-up's count through a local `n`, the 0x4000 and 0x1000 arms' order (sound, flag clear, `ret = 1`): 67 → 41.
- The cursor load in `do { cur = slot->b71; } while (0)` (marked in the source as a scheduling device, as the opuspass4 F088 seed does): 41 → 32.
- No effect (same bytes): the cursor written as `(s8)cur != 0`, `cur << 24`, a `u16 ret`, the blink in a local, the view.
- Worse: `ret = 0` on both arms of the set-up (41, more spilled), `do { ret = 0; } while (0)` (37).

Left: the target loads the cursor with `lbu` and keeps `sll 24` of it early; this cc1 folds every source form of that shift back into a
byte test. The set-up's `lw 0x6C` position and the delay slots around the 0x20 and 0x1000 arms differ; the rest is register naming.
astrafar6 already ran the permuter on this row (MJS `261202-101314-aedbd8`, 11,910 iterations, no exact form); none ran here.

## F088 Moji_cmd_CE_name_entry (41 → 21)

Seeded from opuspass4's "F088 retained best" (docs/hard/hard-m7-opuspass4-variants.md: `u16 ret`, the cursor and pad-word loads in
`do { } while (0)`, a `blink` local). That seed alone gave 25 here; with two forms of this task it gives 21:
- `ret = 0` again as the last statement of the set-up block (the `ret` register's clear lands where the target has it): 41 → 40; with
  `u16 ret` 34; with the glyph search written glyph-first (`cur != D_8008D0AC[i]`) 32; with the seed's devices and blink local 21.
- No effect: the cursor variants (`(s8)` casts, shifts, a separate glyph local), the view.
- Worse: `ret` cleared on both arms of the set-up (35), the seed without the in-block clear (23 to 25), returning through a local mask (RET/RETM).

Left: the prologue saves `ra` before `s1` in the target; the `slt` count test uses another register; four register swaps (a0/a1)
through the pad tests. The two scheduling devices are marked in the source.

## F086 Moji_cmd_B8_answer_list_build (64 → 49)

42 forms. The gap at the start was one constant: cc1 hoists the `1` of the two list-number tests (`D_80098850 != 1` before the
known/seen test, `== 1` in the add path) into `s5` for the whole loop, one more saved register (`s6`), where the target
rematerialises `li v0,1` in a delay slot each time.
- The `== 1` test written as a range, `D_80098850 >= 1 && D_80098850 <= 1` (committed, marked in the source): 64 → 49. The equal
  forms `!(< 1 || > 1)` and `> 0 && < 2` give 49 too; the first test so written gives 50, both so written 55.
- No effect: the test through a `switch`, the add path through a `goto`, the range tests as two compares, the base test inverted.
- Worse: `^ 1` (52), the count `++` with `--` on a rejected entry (62), the add test negated (78), the loop counter `u32` (68) or
  `s16` (101), one tail shared by the two arms (64, 852 B: the target keeps both copies), the base test inverted on top of the range (60).

Left: the three saved registers that hold the loop bound and the two flag bases are rotated (s2/s3/s4), and the two tails test
`entry == 0xFF` and `text_base` with the opposite branch sense.

## F085 Moji_run_windows (43 → 28)

38 forms, mostly orders of the two clip blocks:
- `r->cy = r->y + r->lineh;` before `r->color = r->colorSet;`: 43 → 37.
- With it, the second clip block in the order area, rect.x, `*next = PS1_A(area + 1)`, rect.y, rect.w, rect.h: 28 (committed).
  The first block in other orders: 29 to 37; the order a, x, y, w, next, h gives 33 at a lower score (1,445 against 1,620).
- Worse: `next` as a `volatile u32 *` (30 to 45; aimed at the target's `lw v0` then `move s1,v0`), a word temporary for the area.

Left: the target loads the area into `v0` and copies it to `s1` in both clip blocks (a load combine does not fold), and the
`lui 0x8000` flag ordering near the top.

## F091 Moji_build_window_prims (50, kept)

18 forms. Best: the gradient columns as byte arrays with a counter stepping by 4 (`D_80097F6C[12 + j]`, `D_80097F79[j]`, ...): 47 lines
but 564/556 B (target 556), and it walks the records by byte offset where the committed body reads typed `Gradient` records
(rule C7), so it was not committed. Pointer walks, other loop counters and store orders: 53 to 54. The target walks four byte
pointers (the last derived from the first) with no stack frame; every C form here keeps a frame and one more register.

## Not done

- No permuter runs: no row came within about 10 lines (the nearest is F088 at 21).
