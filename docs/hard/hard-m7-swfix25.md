# m7-swfix25: main FUNCTIONAL -> MATCHING, and what stays FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked otherwise. In place means the `#ifdef NON_MATCHING` guard dropped, the body swapped,
`ninja`, `tools/diff.py FUNC` against the linked ELF, then the source restored. The range base is the master merge `75050ac3`.

## Done this task (each in its commit, the figure at its definition)

MATCHING (was FUNCTIONAL); functests kept, their headers say MATCHING:
- `Actor_texture_apply_uv_offset` (`game_8002D004.c`, 348 B), 3 lines before (m7-swfix24). The header word `hdr`, dead once its two counts `n1` / `n2`
  are taken, is the inner loop counter of both loops (`for (hdr = 0; hdr < 2; hdr++)`), so the header word and the counter share the asm's
  a2. Committed under the user's ruling of 2026-10-24 (a dead variable reused as a loop counter is MATCHING), with a NEEDED comment; no
  other device: `hdr` is not read after `n2` is taken, the masks are the values' own (formlint: two mask NEEDED entries, both commented).
  A separate counter `j`: 3 lines (the header word in v0).
- `Card_free_blocks` (was `func_80064C08`, `game_80064060.c`, 176 B), 10 lines before (m7-swfix23). The patterns `"bu00:*"`
  / `"bu10:*"` are string literals: at `-G32` cc1 puts them in the file's `.sdata` and copies each with the asm's lw / lh / lb block move,
  reached `$gp`-relative. That needs the 16 bytes at 0x8009808C in `game_80064060.c`'s own `.sdata`, so the split gives the file a
  `.sdata` subsegment between main's asm `sdata` rows (`config/splat.us.main.yaml`: `[0x8888c, .sdata, game_80064060]`, the rest after it
  as `sdata_8009809C`). Measured as the user asked (2026-10-24, the terms of the `-G` block approvals): diff.py 10 lines -> MATCH;
  `make check` all 251 files byte-identical, disc verify matched, the `-G` tripwire unchanged (699 functions), the shift census
  4,855 -> 4,853 sites (the file's two sdata references are now its own; `config/shift_acknowledged.us.yaml` game_80064060
  `abs-sym.sdata` 20 -> 18). The cut gains, so it is committed.
  - The file's `.sdata` links as 0xF bytes (the last literal is 7 bytes; ld pads to the next input's alignment). `tools/shift.py` now lets
    an input end up to 3 bytes short of a span that ends on the 4-byte input alignment (`fills_span`; the placement check and
    `ld --nonmatching`'s measure), its own `[tools]` commit with tests.
  - The functest and the card model (`src/pc/functest/cardfix.c`) read the patterns as the literals: the rows that swapped or patched the
    pattern symbols in RAM went with the symbols, and so did the two flawed models only they rejected.
- `Card_choose_card` (was `func_80066764`, `game_80064060.c`, 312 B), 14 lines before (the if-chain on the choice). Two steps, each
  committed: the choice byte as a `switch` (cases 0 / 1, and 2) gives the asm's bounds test (`bltz`, `slti 2`), its arm order (the `== 2`
  arm last) and its jumps: 7 lines (score 225), 304 against 312 B; then the farm permuter (below) found the rest: the choice as an `s16`
  local of the low byte, which keeps the asm's two copies of the byte (`move v1,v0` for the switch's compares, `move a0,v0` for the store
  into `Card_selected_port`). NEEDED comment: as `s32` 7 lines, without the mask 4 (formlint). Hand figures on the switch form: the choice as `u8`
  (`= v` or `= v & 0xFF`): 7 lines, 308 B (score 325); `switch ((u8)choice)`: 6 (score 320, the copy an `andi`); `u32 choice` with
  `switch ((s32)choice)`: 7 (score 225); `switch (v & 0xFF)` with the local for the store: 9; no local: 10.

## Improved, still FUNCTIONAL

- `func_8001E968` (`game_8001DDE4.c`, 384 B), 48 -> 20 lines (score 2,283 -> 108), committed. The asm gives class 0xE0 its own copy of the
  live marking (`c` is not kept past the switch, so the original never tested it again) and holds the result in s1 at 0 until an actor is
  filled. The 0xE0 case now allocates, fills and records its actor itself; both paths fill under `if (p != 0)` and return the result.
  Left: the asm keeps `d` in s0 and the result in s1, here the other way round. Figures: the same with `if (p == 0) return act;` before the
  fill: 37 lines (score 1,053, 400 B, the null test's constant result); the result declared after `p`, or set by a statement, or the `h4`
  local dropped, or the table store before `act = p`: all 20; `return p` in the fill (no `act = p`): 30. The functest gains class 0xE0,
  the full pools and the classes without one (3 -> 10 checks; two mutants of the new paths fail it).

## Tried, still FUNCTIONAL (figures for the next attempt)

- `func_8002CB18` (`game_8002C794.c`): rechecked for the ruling (Addendum 1: were any of m7-swfix24's permuter hits a dead variable
  reused as a counter?). No: the best hit (score 320) needs the shift count 14 parked in a local (`new_var = 14`) and an unsequenced
  `(new_var2 = v)` inside the call's arguments (undefined behaviour), neither a reuse of a dead variable. The honest reuse forms, all 12
  lines (score 695): a `hi` local with `v &= 0xFFF`; `hi` with `w &= 0x3FFF`; both; `w &= 0x3FFF` alone.
- `func_8003EEC0` (`game_8003BE40.c`): 1 line. cc1's own output (before the assembler) has `li a1,2` in the `beq`'s delay slot and a
  second `li a1,2` in the `jal`'s; the asm has `move a0,s0` in the `jal`'s slot, so the arguments were set up a0-last before reorg in
  the original. No source order tried changes it.
- `Moji_start_slot_message` (`game_800485E4.c`): 11 lines, the s2 / s3 swap of `slot` and the hoisted 0x40000 (m7-swfix23 / -24); the permuter's best
  (below) is a device.
- `func_80037440` (`game_800358F0.c`, 244 B): 38 lines in place. The asm zeroes the 16 counters at `Actor_effect_counts_by_class` with four `$gp`-relative
  word stores (`%gp_rel(Actor_effect_counts_by_class)`, `+4`, `+8`, `+0xC`) and counts through the bytes. A union view (`extern union { u32 w[4]; u8 b[16]; }`
  over the symbol, a probe): 32 lines (score 1,450); the first store is `$gp`-relative, the other three `lui` / `%lo`: maspsx gives
  `%gp_rel` to symbol + offset only for a symbol defined in the unit (as for `Card_free_blocks`'s `.sdata`). **Lead:** `Actor_effect_counts_by_class`
  defined in `game_800358F0.c`, which needs main's `.sbss` / `.bss` split per unit (a structural cut, like the `.sdata` one, for the
  orchestrator to rule on). The table walk is also off (the asm indexes `Pool_child_effect_records` by the byte offset, `lui` per access).

Not tried, with the reason:
- `Stage_effect_pickup_test`: its committed form holds a codegen local assigned inside a call argument (a device under the rulings); the honest
  typed forms are 39 to 43 lines (m7-swfix24). No new lead.
- `game_80031618.c`'s functions: the file's `-G` question is a decision gate, not this lane's.

## Permuter runs

- `Card_choose_card`: `tools/permute_farm.py`, job `n19ushwf` (8 cores, on big-box) from the 7-line switch form: **score 0** after 1,902
  iterations (20 s). The one change: `s32 choice` -> `short choice`. A type choice, no device: committed as `s16`.
- `Moji_start_slot_message`: job `n1a8ascg` (20 min, 8 cores, on white-box, 168,453 iterations) from the 11-line form: best score 30, only through a
  device (`if (record) { Cd_enqueue_2(0, 1, 0); } else { Cd_enqueue_2(0, 1, 0); }`, the same call in both arms). Not applied.
- `func_8001E968`: job `n2lyceng` from the 20-line form: still queued on the farm at the tool's 3,000 s deadline, cancelled, no result
  (not resubmitted: the task's time was up). The next attempt starts from the committed form.

## Lessons

- **A literal in the asm's `.sdata`: split the unit's `.sdata`.** A string literal of 32 bytes or less goes to the file's `.sdata` at
  `-G32`; when the asm reaches it `$gp`-relative with an offset, only a per-unit `.sdata` subsegment matches (maspsx's `%gp_rel` for
  symbol + offset needs the symbol in the unit). Measure first: the census and `make check` say whether the cut gains.
- **A switch for a bounded choice.** `if (c >= 0) { if (c >= 2) { if (c == 2) ... } else ... }` and `switch (c) { case 0: case 1: ...
  case 2: ... }` both compile to a bounds test, but only the switch gives the asm's arm order and its jump to the return
  (`Card_choose_card`, 14 -> 7; the `s16` local did the rest).
- **A block the asm has twice was written twice.** When a case of a switch carries its own copy of code the other cases share, and the
  switch's value is not kept afterwards, the source did not test the value again: write the case out (`func_8001E968`, 48 -> 20).
