# m7-fp8form1: the rulings FP8-Q1 and FP8-Q2 applied to `func_80049C54` and `Tile_draw_by_depth`

BASE `b2dd70d724` (the Step 0 merge of master into swfix). Coder: Claude Fable 5.2, 2026-12-03, from 08:35. The two
rulings are the user's answers of 2026-12-02 to the questions FP8-Q1 and FP8-Q2 of `docs/hard/hard-m7-fablepass8.md`. "Lines" is
the `tools/diff.py --nonmatching` count of the body linked in its unit; it counts the lines whose jump target or symbol display
differs because the function sits at another address in that build, so a body can read 12 lines with two real differences.
Every build and comparison ran in MJS. The forms were measured on off-branch scratch commits (a selector per function and a
scratch driver, as in fablepass8); the figures of the committed bodies were measured again at their own commits.

| Row | Function | Lines before -> after | What changed | Tier |
|---|---|---|---|---|
| F072 | `func_80049C54` (`game_800485E4.c`) | 80 -> 26 (score 2,541 -> 145; 1,100 -> 1,036 B, the original's size) | the two 8-byte point copies go straight from the arguments through the new registered macro `PS1_COPY_OVERLAP` (FP8-Q1) | FUNCTIONAL |
| F028 | `Tile_draw_by_depth` (`game_800203A8.c`) | 14 -> 0: byte-identical under `NON_MATCHING` (score 525 -> 0; 424 B) | (a) the pad halfword unwritten, (b) the queue count a scalar addressed absolutely, (c) the node table as 8-byte records of the HD2 chunk, read at the chunk's fixed address; the sign test spelled as the original's shift; no (d) | FUNCTIONAL (a promotion needs FP8F-Q1 and FP8F-Q2) |
| (F028's sibling) | `Map_draw_queued_tiles` (`game_800203A8.c`) | 12 -> 9 (score 260 -> 240; 380 B) | the same (b) and (c), which it shares; its vector load as one `gte_ldv0` | FUNCTIONAL |

## F072, `func_80049C54`

The original copies each 8-byte point from its argument to the scratchpad with both words loaded before either store. The body
copied through a local snapshot since `30a107069d`, because the functest passes scratchpad addresses that overlap the
destinations and a direct struct assignment of overlapping objects is undefined. FP8-Q1 admits one registered overlap-safe copy:
`PS1_COPY_OVERLAP(dst, src)` in `include/ps1ops.h` is the plain assignment `*(dst) = *(src)` on the PS1 and `memmove` on the host,
for objects of one size of at most eight bytes (a compile-time check in the host arm).

- Before (BASE, MJS 261203-093438-e10cdf): 80 lines, score 2,541, 1,100 against 1,036 B.
- After (`3ecf9d59d7`, MJS 261203-093656-f3c59b): 26 lines, score 145, 1,036 B.
- One form measured this round, the ruling's. The earlier pass measured eleven values around the direct copies (the entry pointer
  by `?:` or if/else, the part and type locals at function or block scope); none was under 26.
- What is left, read from the listing: the masked header address sits in `s4` where the original uses a temporary (3 lines), the
  list cursor and the part pointer are in each other's saved register (`s1` and `s2`, 12 lines), and 11 lines are jump targets and
  symbol displays. No instruction differs.
- It stays FUNCTIONAL: not byte-identical. The macro is admitted for this function only; three siblings still copy through a
  snapshot for the same reason (`func_800497CC`, `func_80049470`, `func_8004AF28`) and were not touched.

## F028, `Tile_draw_by_depth`

Figures at each commit (MJS, the job in brackets):

| State | Lines | Score | Size |
|---|---|---|---|
| BASE (261203-093438-e10cdf) | 14 | 525 | 424 / 424 B |
| (c) the node table as `Stage_hd2_records[]` records, `bdbd79cd86` (261203-085938-175793) | 14 | 525 | 424 / 424 B |
| (b) the scalar count, `44d6169a5e` (261203-093548-eff3f1) | 16 | 180 | 428 / 424 B |
| (a) the pad unwritten and the shift-spelled sign test, `9ccac6dda1` (261203-102829-231865) | 1 | 10 | 424 / 424 B |
| the records at the chunk's fixed address `STAGE_HD2`, `3e85da3327` (261203-105413-5fcb20) | 0 (MATCH) | 0 | 424 / 424 B |

(c) through a symbol changes nothing in this function: the record form and the old word table give the same three instructions.
(b) puts the count's load and store on their own addresses as the original has them; the four bytes over are then the pad
store, which (a) removes. The last line goes with the fixed address (below).

**The forms measured: 51 values in two batches** (MJS 261203-085931-c332f1 and 261203-093431-2d53f8), all with (b); `t` is the
body's copy of the tile.

| Form of the tile's copy and the sign test (with (a), the table through the symbol) | Lines | Score |
|---|---|---|
| no copy, or an `s32` / `u32` copy at any of four places, used for the height, the index or the test (13 values) | 31 to 33, 420 B | 275 to 335 |
| `s32 t = tile & 0xFFFF` for everything | 45, 420 B | 937 |
| the parameter itself a `u16`, no copy (2 values) | 31, 34 | 190, 640 |
| `u16 t`, used for the height and the index too | 31 | 190 |
| `u16 t`, test `t & 0x80` (4 values; `s16 t` the same) | 6 (34 when the index reads `t`) | 475 (640) |
| `u16 t`, test `(s8)t < 0` (the body before this task); also `(s8)(u8)t`, `(s8)(t & 0xFF)`, `(s16)(t << 8)`, `(s8)(s32)t` | 2 | 15 |
| `u16 t`, test `(s32)((u32)t << 24) < 0` (committed), or `((u32)t << 24) & 0x80000000` | 1 | 10 |
| `u16 t; s8 kind = t; if (kind < 0)`: FP8-Q2 (d), refused; measured only as the reference | 1 | 10 |

The index as unsigned (`(u32)tile >> 2`) gives the same counts as the signed one (4 values). With the pad store kept and the
other items in, the body is 16 lines (the symbol) or 13 lines (a fixed address), 428 B.

**The sign test.** The original tests the sign of the tile's low byte on its copy of the tile (`sll v0, t0, 24; bgez`). Every
cast form of the test on `t` compiles to a shift of the parameter's register (`a2`): the compiler looks through the cast to the
value the copy was made from. Only a shift written on `t` itself stays on the copy's register. That is the committed spelling. It
needs no local and no narrow copy, so it is not item (d); it is a spelling chosen for the register, and whether it is plain C for
a promotion is the user's call (below).

**The last line: the node table's address add, and a correction.** The original reads the node word with
`lui $at; addu $at, index, $at; lw`. The assembler step produces that operand order only when the address is a number; for a
symbol it produces `addu $at, $at, index` (`tools/maspsx`, the two `EXPAND_AT` cases of a load; the same fact as item 4 of
`docs/hard/hard-m7-swfix18.md`, where the IDX and HED record walks matched in the literal-address form). So no symbol at
0x80139F00, with any type, gives the original's line: the original read the table at a fixed address. Question FP8-Q2 (c) said a
symbol with a two-word record type would close this line. That was wrong, and it was mine: the earlier pass had measured only the
fixed-address form (its scratch used a number), not a symbol. The ruling was first applied as given (`Stage_hd2_records`,
`HedRecord`, `bdbd79cd86`), and the line was still there.

**The symbol broke the PC build, and what replaced it.** `Stage_hd2_records` was a line in `config/symbols.us.main.txt` and an
`extern` in the C. No assembly names 0x80139F00 (the split's label is `D_80139F04`, four bytes in), and both C users are
FUNCTIONAL, so the PS1 link never needed the name and `make check` stayed green. The PC build compiles the FUNCTIONAL bodies, and
its closure check (`tools/pc/closure.py`) accepts a data name only when the main ELF defines it: `make pc` stopped with
"`Stage_hd2_records`: referenced by game_800203A8.o and defined nowhere" (MJS 261203-103244-711349). `make pc-check` is a syntax
check and does not see this. The PC build was broken on this branch from `bdbd79cd86` to `9ccac6dda1` (four commits, none
merged); the two check jobs of that window lost their functests to it without saying why, because the build's output was not
kept.

A symbol at an address that no assembly names would need a link script of its own for the PS1 link and the PC symbol map: a
tooling change outside this task. The fix that needs no tooling is the form the neighbouring chunks already have: `3e85da3327`
reads the records as `((HedRecord *)MEMMAP_PTR(STAGE_HD2))[(tile >> 2) & 0x1F].node`, with a new constant `STAGE_HD2`
(0x80139F00) in `include/memmap.h` beside `STAGE_HED`, `STAGE_IDX` and `STAGE_STG`, and the symbol is gone again. This keeps what
(c) asked for in substance (8-byte records from 0x80139F00, the record type, both users updated, no `D_80139F04[]`) and departs
from its letter (a symbol). FP8-Q2 had called "the address as a number" refused under [M27]; whether a `memmap.h` constant for a
stage archive chunk at its load address is inside [M27] is question FP8F-Q1 below. The other fix would have been to go back to
the word table `D_80139F04[]`, which undoes (c).

Measured before the fix (second batch, the same source with a scratch-only `#define STAGE_HD2 0x80139F00`), and again in place
at `3e85da3327`:

| Sign test, table at a fixed address | Result |
|---|---|
| `(s32)((u32)t << 24) < 0` or `((u32)t << 24) & 0x80000000` | MATCH |
| `(s8)t < 0` and the four other cast forms | 1 line, score 5 (the tested register) |
| item (d), refused | MATCH |

## The second user, `Map_draw_queued_tiles`

It shares the count and the node table, so (b) and (c) changed its declarations and its two uses. Figures (MJS):

| State | Lines | Score | Size |
|---|---|---|---|
| BASE (261203-093438-e10cdf); its tier text said 11 lines and score 255, a stale count | 12 | 260 | 380 / 380 B |
| (c) through the symbol, `bdbd79cd86` (261203-085938-175793) | 27 | 747 | 388 / 380 B |
| (b), `44d6169a5e` (261203-093548-eff3f1) | 25 | 737 | 388 / 380 B |
| `9ccac6dda1` (261203-102829-231865) | 27 | 747 | 388 / 380 B |
| the records at the fixed address, `3e85da3327` (261203-105413-5fcb20) | 24 | 727 | 388 / 380 B |
| the vector load as one `gte_ldv0`, `2890361478` (261203-113304-c941c9) | 9 | 240 | 380 / 380 B |

The record form cost this function eight bytes until the last commit. With the node read as a record field and the two GTE
loads of the vector written as two statements (`gte_lwc2(0, &v, 0); gte_lwc2(1, &v, 4);`), the compiler computes the vector's
address once before the loop and keeps it in a saved register, one register more to save and restore. Written as one statement
(`gte_ldv0(&v)`, the same two instructions from `include/gte.h`), the address is formed where it is used, as in the original.

**The forms measured: 28 values** (MJS 261203-093431-2d53f8 and 261203-104508-3f949c; three of them again with listings in
261203-102748-832811). "Pad" is the body's `v.pad = 0`, which this task keeps: FP8-Q2 (a) names `Tile_draw_by_depth` only.

| Node table | Vector load | Lines with the pad store | Lines with the pad unwritten (`PS1_RESIDUE`) |
|---|---|---|---|
| the old word table `D_80139F04[((w << 1) & 0xF8) >> 2]` | two statements | 12 (260), the body at BASE | 26, 388 B (547) |
| the old word table | `gte_ldv0` | 17, 392 B (779) | 16, 392 B (579) |
| records through the symbol, index `(w >> 2) & 0x1F` | two statements | 27, 388 B (747) | 26, 388 B (547) |
| the same, index `((w << 1) & 0xF8) >> 3`, `(tile >> 2) & 0x1F`, `((s32)w >> 2) & 0x1F`, `(w & 0x7C) >> 2` or `((s32)tile >> 2) & 0x1F` | two statements | 27 to 30, 388 B | 26 or 27, 388 B (two measured) |
| records through the symbol, index `(w >> 2) & 0x1F` | `gte_ldv0` | 12 (260) | 11 (60) |
| records through the symbol, index `((w << 1) & 0xF8) >> 3` | `gte_ldv0` | 12 (260) | not measured |
| records at the fixed address, three spellings of the index | two statements | 24 or 25, 388 B | 23 or 24, 388 B |
| records at the fixed address, index `(w >> 2) & 0x1F` (committed) | `gte_ldv0` | 9 (240) | 8 (40) |

`gte_ldv0` with the vector declared at function scope gives the same counts as in the loop's block (four values). Of the
committed body's 9 lines one is an instruction: the pad store, where the original has the load-delay `nop`. The other 8 are jump
targets and symbol displays (the function sits at a lower address in the `NON_MATCHING` build). With the pad unwritten no
instruction differs; that is question FP8F-Q3.

## Questions for the user

Named FP8F so they cannot be taken for FP8-Q3 and FP8-Q4 of `docs/hard/hard-m7-fablepass8.md`, which are other questions.

- **FP8F-Q1: the node table at its fixed address (applied in `3e85da3327`; confirm, or choose the other fix).** FP8-Q2 (c) was
  answered "a new symbol and a record type". The symbol cannot be linked (above), so the two users now read the records through
  the new `memmap.h` constant `STAGE_HD2`, the form of `Stage_idx_hed_init` and `func_8003B140` for the IDX and HED chunks
  (m7-swfix18) and of this same function for the STG chunk. FP8-Q2 called an address as a number refused under [M27] ("a game
  variable reached through a `memmap.h` constant instead of its extern"). The chunk is not a variable with an extern: it is a
  piece of the stage archive that the loader puts at a fixed address, as its three siblings are. Options: (a) keep the constant
  (recommended: `Tile_draw_by_depth` is byte-identical with it and the PC build links); (b) back to the word table
  `D_80139F04[]`, which undoes (c) and leaves 1 line; (c) a tooling task that lets a symbol file define a data name no assembly
  references, and then the symbol again (1 line stays: the assembler's operand order for a symbol).
- **FP8F-Q2: the shift-spelled sign test, and the promotion.** `if ((s32)((u32)t << 24) < 0)` for "bit 7 of the tile's low byte
  is set". It is defined C with no extra local, so it is not item (d). With FP8F-Q1 (a), `Tile_draw_by_depth` is byte-identical
  and its only registered device is `PS1_RESIDUE(v.pad)` (ps1-split, R2). If the spelling is accepted as plain, the function can
  be promoted to FAKEMATCH(ps1-split) in a promotion task; if not, it stays FUNCTIONAL (with `(s8)t < 0` it is 1 line, score 5).
  Recommendation: accept it; it is what the original's instruction does.
- **FP8F-Q3: the pad unwritten in `Map_draw_queued_tiles` too.** The same residue as (a): the original never writes the vector's
  pad there either. With `PS1_RESIDUE(v.pad)` in place of `v.pad = 0` no instruction differs (8 lines of jump targets and symbol
  displays are left in the comparison, which cannot place the function at its own address). Not applied: the ruling names
  `Tile_draw_by_depth`. Recommendation: yes, with its functest's model updated in the same task.

## Notes

- The scalar count (b) is the twenty-ninth D1 amendment (`docs/compiler.md`). Every other function of the file and every other
  file stays byte-identical (`make check` at `44d6169a5e`). The per-symbol settings rule keeps such an entry only on an exact
  MATCH: the body it was approved for is byte-identical in the `NON_MATCHING` comparison since `3e85da3327`, but it is not a
  MATCHING function yet, so until its promotion the entry stands on the user's ruling.
- `PS1_COPY_OVERLAP` is admitted for `func_80049C54` only (FP8-Q1). Its three siblings with the same snapshot copies
  (`func_800497CC`, `func_80049470`, `func_8004AF28`) are a question for their own rows.
  Later (user 2026-12-04 MC-Q1, m7-mapcoll2): also admitted for `func_80048EA4`, `Map_probe_ceiling`, `Map_wall_probe` and
  `Map_probe_trigger_part` (`hard-m7-mapcoll1-variants.md`).
- A lesson for the check jobs: keep the PC build's output (`make pc > pc.log 2>&1; echo "exit=$?"`), never `>/dev/null && ...`.
  Two jobs here reported green checks and silently skipped their functests.
- STAGE_HD2 constant kept by user ruling FP8F-Q1 (a) 2026-12-04; F028 promoted FAKEMATCH(ps1-split) in m7-fp8promo1 (FP8F-Q2/Q3).
  The same task promoted `Map_draw_queued_tiles`: with `PS1_RESIDUE(v.pad)` (FP8F-Q3) it is byte-identical built in place (the 8 lines left
  above were the comparison's addresses, not instructions). For the ps1-split body rules both read the node as a typed `StgNode` (`sub[0..2]`
  for the words at +0x18 / +0x1C / +0x20, no hand cast), and F028's queue arm sits inside the last `else` so every arm of the chain sets `p`
  (same bytes; MJS 261206-114805-664ec8).
- The permuter was not run: nothing is left that a rule-clean source change could reach (F028's last line is the assembler's
  operand order; F072's are register choices the earlier passes already searched).
