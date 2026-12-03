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
| F090 | `Moji_cmd_E9_number_entry` | 151 → 32 (1,824/1,828 B); fix round: linked MATCH (1,828 B) | 46 + 57 | byte-identical FUNCTIONAL body (782bf1d396), not promoted ([P5] device) |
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

Seeded from astrafar6's prose (its 36-line control shifted a byte by 24 to test it for zero; not used here; the fix round below rebuilt it). In order of gain:
- The sum in two statements (`D_800987E0 *= 10; D_800987E0 += glyph - '0'`): 150 → 67. The biggest step.
- The pad tests under one `if (slot->cnt <= 0) { ... } else { slot->cnt--; }`, `ret = 0` just before the cursor load, the blink step
  without a `step` local, the set-up's count through a local `n`, the 0x4000 and 0x1000 arms' order (sound, flag clear, `ret = 1`): 67 → 41.
- The cursor load in `do { cur = slot->b71; } while (0)` (marked in the source as a scheduling device, as the opuspass4 F088 seed does): 41 → 32.
- No effect (same bytes): the cursor written as `(s8)cur != 0`, `cur << 24`, a `u16 ret`, the blink in a local, the view.
- Worse: `ret = 0` on both arms of the set-up (41, more spilled), `do { ret = 0; } while (0)` (37).

Left: the target loads the cursor with `lbu` and keeps `sll 24` of it early; this cc1 folds every source form of that shift back into a
byte test. The set-up's `lw 0x6C` position and the delay slots around the 0x20 and 0x1000 arms differ; the rest is register naming.
astrafar6 already ran the permuter on this row (MJS `261202-101314-aedbd8`, 11,910 iterations, no exact form); none ran here.

### Fix round m7-mojicmd1fix1 (2026-12-03): astrafar6's seed rebuilt, normal-link MATCH

The review's P2 asked for astrafar6's two F090 forms. Its scratch was gone, but its session log kept both bodies verbatim (the
`F090-keygate-copied` and `F090-keypos-calib_direct` bodies, read back with `sed`), so nothing was rebuilt from prose. Measured in MJS
at BASE `76d810e295` with a scratch harness (each form spliced into the `NON_MATCHING` arm; "linked" = the arm switched on in the
normal build, `ninja`, `tools/diff.py Moji_cmd_E9_number_entry` by address; "edits" = aligned 32-bit word edits of the linked function
against the matching build; functest = `make pc` + `build/pc/pc_functest --only Moji_cmd_E9_number_entry`):

| Form | Linked | Edits | Size | Functest | MJS |
|---|---|---:|---|---|---|
| mojicmd1's committed body (control) | 32 lines | 45 | 1,824/1,828 | PASS (6,051 checks) | `261203-074100-b4da3b` |
| astrafar6 38-line (`keygate:copied`) | 4 lines | 4 | 1,828/1,828 | PASS (6,051 checks) | `261203-070359-09b558` |
| astrafar6 36-line (`keypos:calib_direct`) | 2 lines | 2 | 1,828/1,828 | PASS (6,051 checks) | `261203-070359-09b558` |

The two forms differ only in the cursor: the 38-line form loads `s8 cur` with a `u8 raw` copy and tests it through a one-case
`switch (cur)`, decrementing `raw`; the 36-line form loads `u8 cur`, keeps `old = (u32)cur << 24` and tests `if (old != 0)`, decrementing
`cur`. Both share the rest: the set-up writes `hBC`, `h86`, `b72` (from the script byte +1), `b71`, `cnt`, `b73`; `ret = 0` before the cursor
load; the delay through a `delay` local; the sum as `(u32)D_800987E0 * 10u` plus the digit. The 38-line form's four edits are the set-up's
`lw 0x6C` before the flags `or` (target: `or`, `lw`, `sw`) and the cursor pair (target `sll a2,a1,24` kept for the zero test and
`addiu v0,a1,-1` from the raw byte). The 36-line form leaves only the set-up swap.

Retry from the 36-line form, ported to `include/mojislot.h`'s view (`MOJI_SCRIPT_CMD`, `MOJI_ENTRY_CELL`: same 2 lines), 57 forms in
four batches plus one permuter search:
- Set-up order, 10 forms on both seeds (b01, `261203-074100-b4da3b`): the flags through a local or a pointer, `b72` through a pointer or
  `n` local, `=` instead of `|=`, chained zeroes, `w6C + 1`, the view: all keep the swap (2 / 4 edits); `or` after the zeroes, `b72`
  first or last: 1,832 B.
- Cursor without the shift (b01, b02 `261203-083803-dbca8b`): `(u8)cur != 0` and `(s8)cur != 0` give 3 lines (`andi a2,a1,0xff` for
  `sll a2,a1,24`); a one-case `switch (cur)` on a `u8` 3; `s8`/`s32` copies, the shift inline, a `u32` or `s32` cursor with a `(s8)`
  test: 1,824 B (41 to 47 edits); `slot->b71 != 0` 14 edits; `(s8)` copy computed early 10.
- More set-up (b02): `goto` past the block, the mask in a local, `== 0` test, `n` local: 2 edits; `b72` after the globals or `ret = 0`
  first: 1,824 B.
- Permuter (`261203-083803-dbca8b`, `tools/permute.sh Moji_cmd_E9_number_entry --time 30m --stop-on-zero -j 8` on the view-ported
  36-line form, 71,238 iterations, 1,600 compile errors): best score 20 from 80, by `ret` as `unsigned long` and the `b73` store moved
  before `b71`.
- b03 (`261203-092347-36e995`): `b73` first alone gives the linked MATCH (0 edits, 1,828 B), with or without `u32 ret`. The other two
  orders of `b71`/`cnt`/`b73` keep 2 or 4 edits. On that base the device-free cursor tests stay off: `(u8)cur` / `(s8)cur` 1,824 B
  (45 edits), the `switch` 1 line (`andi` for `sll`).
- b04 (`261203-101906-caf4ca`): astrafar6's leftover casts back to the committed spellings (the sum `*= 10; +=`, `-D_80098AF4`,
  `w6C += 2`, the delay without a local, `cur = slot->b71`): each and all together keep the MATCH. A `s32` cursor with a `(s8)` test: 1,824 B.

Committed (782bf1d396): that last form, still under `#ifdef NON_MATCHING`. Its only device is the cursor shift, `cur_hi = (u32)cur << 24`
tested `!= 0`, marked in the source: it is not an allowed FAKEMATCH class ([P3]) and no ruling admits it ([P5], "device-unruled
codegen-only tricks"), so the function is not promoted. The `b73` store order is plain C. The `sll 24` of an `lbu` with no `sra`
suggests the original sign-extended the cursor byte and tested the result for zero, but this cc1 turns every such form tried here into
`andi`. Promotion as MATCHING (the cursor test justified by that `sll` evidence, as the 2026-10-24 narrow-counter ruling did for
sign-extension shift pairs) or FAKEMATCH needs a user ruling.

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

- No permuter runs in m7-mojicmd1: no row came within about 10 lines (the nearest is F088 at 21). The fix round ran one on F090 (above).
