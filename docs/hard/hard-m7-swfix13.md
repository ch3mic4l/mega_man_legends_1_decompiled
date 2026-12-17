# hard.md continued: m7-swfix13

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-swfix12.md` does.)

## m7-swfix13 (swfix lane, r1): wave 27's gate-blocked give-ups, then overlay FUNCTIONAL -> MATCHING

Wave 27 (the swarm's one-off Fable run on the hard pool) left several functions that already matched but could not pass a cross-file gate
(a header prototype, a table's handler types, an old-style definition). This task fixed the declarations and converted them.

What made the matches (the declaration change in its own commit before each function):

- **st06 `func_80102288`**: the slot index is `s8` (the body narrows it with `sll`/`sra`), like its st04 (`func_8010207C`) and st09
  (`func_80100D14`) twins; `st06_decls.h` said `s32`. With `void func_80102288(s8 which)` the swarm's old-style definition becomes a
  prototyped one, and its `(s8)` casts become redundant (formlint PLAIN MATCHES, removed). `D_8012BE88` is declared beside it, with the
  swarm branch's comment (its `func_8010214C` declares it too; the two `extern` lines are compatible).
- **st02 `func_80103704`**: the swarm matched it only as an old-style definition because its caller `func_80103D18` called it with no
  argument and the swarm worker thought passing the record changed the caller. It does not: `h` is still in `a0` at that call, so
  `func_80103704((StgRec *)h)` compiles to the same bytes (the delay slot stays a `nop`), and the definition is prototyped
  `void func_80103704(StgRec *h)`. The PC build needs the argument (the callee reads it). The third zero argument the original passes to the
  two-parameter `func_8002F9C4` is written as a call through `PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))`, the form the swarm branch
  uses for st02 `func_80103F08`. The word store at +0x158 must go through a byte offset: the field store `h->f158` is scheduled after the
  cursor stores (6 differing lines, 132 -> 128 B), commented.
- **st05 `func_80105E2C`** is byte-identical to `func_80105F2C` (same globals): the same C, `s8 slot`. Its per-file declarations (`s32` in
  `text.c`, unprototyped in twelve other st05 files) are replaced by one `void func_80105E2C(s8 slot);` in `include/ovl/st05obj.h` beside the
  twin. The tablecheck "gate" the swarm hit is the seven handlers of main's scratchpad tables (0x58/0x60) typed `StgRec *`/`StgFx *` but
  called as `ObjCall`: the twin already reports them in the base, so the identity comparison shows no new finding.
- **st04 `func_80107850`** is `s32 (StgRec *)` (reads `a0`, returns 1); the four st04 files declared `void (void)`. Its three callers in
  `text_801061D8.c` pass the record (same bytes); they got their formlint plain forms in the same commit (casts dropped, an `s32` state
  copy, codegen comments at the `s16` countdowns and the `f09` reread).
- **st03 `func_8010E4D8`, `func_8010E950`, st05 `func_80116578`** (one family: the per-frame wrappers of one-entry object tables, called as
  `ObjCall`): the state tables they call as `StgFn` (`D_80117178`, `D_80117198`, `D_801317DC`) held `void (StgRec *, s32)` handlers with an
  unused `s32` (`func_8010E5C8`, `func_8010E720`, `func_80116668`, `func_801167C0`) and `void (u8 *)` ones (`func_8010E800`, `func_8010EC34`,
  `func_801168A0`): the `s32` dropped, the `u8 *` ones take `StgRec *`, their declaration lines in the other files of the overlay follow
  (st03: two lines each in `text_8010EC54.c` and `text_80111524.c`, declaration lines only). The wrappers take `ObjHdr *h` and view the record
  through a cast at each use: a `StgRec *` local copy of `h` takes a second saved register (12 differing lines, 240 -> 252 B).
- **st02 `func_8010554C`**: the compute farm's permuter found the store order (`f14` stored second, right after `f24`), which gives the
  original order of the two constants' `lui`; stored after `f18` (the swarm's best) it is 3 lines off. Plain C, commented.
- **st03 `func_8010C6A8`** (the swarm's 9-line near-miss): the sub-record pointer (`+0x348`) is set once, before the `if`, and the key is
  `&arg0->f03` written at the call. The swarm set it in both arms and read the key through a `u8 *kind` local: with the local kept and the
  assignment hoisted, 10 lines; the `== 0` arm first, 3 lines; a `?:` or a key local, 29 lines. No permuter run needed.

Overlay FUNCTIONAL -> MATCHING (smallest first):

- **st00 `func_801159F8`** (84 B, FUNCTIONAL since m7-sndsep, `docs/hard-ptrorder.md`): the new idea was to read the target's registers as
  allocation evidence. The record moved to `a2` and the first test's temporaries in `v1`/`a0` mean `v0` is taken during the first test,
  i.e. the result is not a variable but the return register set by a `return` of a constant. Two nested ifs with `return 1` / `return 0`
  match: cc1 turns `if (y < h) return 1; return 0;` into the returned `sltu`, with `v0 = 0` put in the first branch's delay slot. Measured on
  the way: one `u16` variable reused for both differences 14 lines, the result variable reused for both tests 19, `?:` either way round 21
  (88 B), `&&` into a variable 20, a `goto` 20, `arg0 = arg0;` 7 (the old note's permuter residue). The functest stays (it still checks the
  C on the PC build); its header says MATCHING.

Not converted:

- **st03 `func_801071F4`**: already matched by wave 27 in another item; it is on the unmerged swarm branch (`b39390bf`), not this lane's.
- **st03 `func_8010D400`**: can it be split? Not without a splat change. Its first word (0x8010D400) is the `nop` that `func_8010D3E4`'s
  `jr` uses as its delay slot; the table `D_80117110[2]` points at 0x8010D404, but the C call in `text_801048E0.c` (`func_8010D400()`) is a
  `jal 0x8010D400`. A resplit at 0x8010D404 would let both be C (`func_8010D3E4` then 32 B, the shared `nop` being the one its C emits for
  the `jr`; `func_8010D400` starting at 0x8010D404, the table's entry), but the `jal` target 0x8010D400 would then be the last word of `func_8010D3E4`: the caller would
  need an alias symbol at `func_8010D3E4 + 0x1C` (a linker-script definition), which C alone cannot express. That is a splat/linker
  decision for the user, not a form; both stay as they are (`func_8010D3E4` FUNCTIONAL). Also open: the asm of `func_8010D400` reads
  `a0` while every st03 file declares it `void (void)` (the caller in `text_801048E0.c` passes nothing).
- **st03 `func_8010A4EC`** (168 B, FUNCTIONAL since m7-card-t9k, 21 lines then): the same shape (`addu v0,zero,zero` in the first
  branch's delay slot), the same cure: the FUNCTIONAL C with its final `return a && b;` written as nested ifs returning 1, then 0, matches
  as it is. Dropping the `ox`/`oz` locals gives 14 lines, the `(u16)` casts in place of the masks 6.
- **st00 `func_80115D38`** (188 B, FUNCTIONAL since m7-sndsep, 2 lines then): the original compares with limits held in registers
  (`sltu` with the limit first: a `>` against a register, which cc1 never folds into `sltiu`), 0x78 once for two tests, 0xAA loaded right
  before the third. A second local for 0xAA, assigned after the height difference is computed, matches. Set at the top it is hoisted into
  the first branch's delay slot (12 lines); `lim` reused for it, 4 (188 -> 184 B); 0xAA written in the test, 3 (188 -> 184 B: `sltiu`).
  What matters is only that order: the whole test as one `||` chain with dy and the limit assigned in its third operand, nested ifs, or a
  block-scoped limit all match too; dy computed before the chain with only the limit assigned in the third operand gives 25 lines.
  (Re-measured in m7-swfix14; the figures first written here for the `||`, block-scoped and nested-if forms did not reproduce.)

Tried, not matched (stays FUNCTIONAL):

- **support `func_801D8490`** (148 B, 8 differing lines): the support screen's draw step, ending in `addPrims` of the current big ordering
  table (`Main_ordering_tables` + the scratchpad byte 0 << 14) behind slot 4 of the display buffer. The original computes the table's end as
  `(base + off) + 0x3FFC`, separately from the start `off + base` (two `addu` with the operands swapped, base in `a0`); cc1 folds the
  constant first (`base + 0x3FFC`, then `+ off`) and swaps `a0`/`a1`. Twenty forms gave 8 lines or worse: the index forms
  (`&D[(b << 12) + 0xFFF]`, `&(D + i)[0xFFF]`, an `s32` index local), a two-dimensional view (`u32 (*)[0x1000]`, 8 lines through a cast,
  29 as a local), casts on the inner sum (`(u32 *)`, `(s32 *)`, `(u8 *)` + 0x3FFC), a `u32 *` or `u8 *` local for the start (29),
  integer sums (31, 156 B). The permuter (30 minutes, `-j 6`, about 141,000 iterations) found nothing below its start. Its two main twins,
  `func_800137D4` (`game.c`) and `func_80015DB4` (`game_800155A4.c`, at its end), are FUNCTIONAL with the same 8 lines: one form would fix all
  three (not this lane's files).
