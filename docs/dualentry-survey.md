# Dual-entry survey (m7-dualentry1, 2026-12-01)

**Status (2026-12-01, m7-dualentry2 r1):** DE-Q1 answered (a): rule [M42] (`docs/lane-rules-promotion.md`) and its tooling are in
the tree: `include/entryalias.h` (`PS1_ENTRY_ALIAS`), `tools/dualentry.py` with the allowlist `config/dualentry.us.yaml` (run by
`make check`), and `tools/progress.py`, `tools/pc/functest_names.py`, `tools/diff.py`, `tools/formlint.py` and
`tools/pc/closure.py` read the macro. Rows: **DE1 live, DE2 live, DE3 live** (all three since m7-dualland1 r1, 2026-12-08).
DE2 landed in m7-de2acc1 r1 (2026-12-07; user ruling DE2-Q1 (b)): st13 `Stg_chase_player_timed` is FAKEMATCH with st14's body and
`PS1_ENTRY_ALIAS(func_8010D9F8, Stg_chase_player_timed, 208, 60, STOP)`; the player position goes through `PLAYER_POS_SVECTOR()`
(`include/playerpos.h`), so the body holds no hand cast of `D_800B51C4` (`docs/hard/hard-m7-de2acc1.md`).
DE1 and DE3 landed in m7-dualland1 r1 (2026-12-08; `docs/hard/hard-m7-dualland1.md`): st03 `St03_step_idle` plain C (32 B, the shared `nop`),
the D404 body `St03_step_face_near_object` plain C in its sibling's spelling, and
`PS1_ENTRY_ALIAS(Stg_face_near_obj_step, St03_step_idle, 28, 192, FORWARD(St03_step_face_near_object))`; st14 `St14_spawn_crossing_fx` plain C
over the whole 172 B (the `$s2` copy is a `u8` local with an initializer; the sound choice spelt `!(kind & 1) ? 0x192 : 0x195`) and
`PS1_ENTRY_ALIAS(St14_stop_at_crossing_fx_tail, St14_spawn_crossing_fx, 116, 56, STOP)`. The entries count with their owner (DE3) or target (DE1).

A **dual entry** is code reached at a second address inside, or at the edge of, another function's extent: a `jal`, a
`j`/branch from outside, or a stored code pointer to an address that is not that function's C entry. User ruling
2026-12-01 ~00:40 ([M41] Q2) refused a one-off build-defined "func + N" symbol for st13 `Stg_chase_player_timed` and asked
for one survey over every such row, proposing a single strategy. This file is that survey. Survey only: no promotion,
tier change or `src/` edit came with it. The question for the user is **DE-Q1** (end of file).

## How the rows were found

Two scratch scripts (not kept: the follow-up tooling task below turns them into `tools/dualentry.py` with a test), run over
every built ELF (`build/us/main.elf`, `logo.elf`, the 43 overlay ELFs; the build is byte-identical, so their bytes are the
original's and their function symbols are the split's):

1. **Pointers and calls to a non-start address.** Every `jal`, every `j` leaving its function, and every data/rodata word
   whose value lies inside a function symbol's extent but not at its start. Words next to another word into the same
   function were dropped as jump tables. Result: 5 interior `jal`s (all libgte `VectorNormalSS + 48`, library code), and
   97 interior words. 96 of those 97 are not code pointers: packed data that happens to fall in the window (flag bit 31 plus
   an offset, e.g. `0x80101500` among `0x00101E00`/`0x00181D00`), and one five-word table copied byte for byte into st00,
   st09 and st1a whose words land in unrelated functions of each overlay (so they do not point at that overlay's code).
   The only real one is st03 `D_80117110[2]` = `0x8010D404` (its neighbours are function starts, its target is a prologue
   right after a `jr ra`).
2. **Split boundaries crossed by control flow.** For every function symbol: a branch or `j` into another symbol's extent,
   and a fall-through (the symbol before it does not end in `jr`/`j`/`b`). In game code this finds exactly the st03, st13
   and st14 rows below, plus main `Stack_switch_high`'s `j` to the *start* of `func_800176DC` (a tail jump to a function
   start, not a dual entry). The rest are Psy-Q library symbols (libgte `RotMatrix*` fall-throughs, `VectorNormalS` into
   `VectorNormalSS`, the BIOS call stubs; LOGO `jal`-looking words in its data area): library code stays asm
   (`docs/legal.md`), so out of scope.

Also read: [M39] (`docs/lane-rules-history.md`), [M41] Q2, `docs/hard-ptrorder.md` (`st03:St03_step_idle`),
`docs/hard/hard-m7-nearpass2.md` (joint F140/F141), `docs/hard/hard-m7-fnlstage3.md` (P020), `docs/hard/hard-m7-fnlstage11.md`
(P115/P116), `tools/pc/closure.py` (`R4_ENTRY_ALIASES`).

## Inventory

Three dual-entry sites, six symbols. "Split symbol" sizes are the split's symbol sizes; a "full span" or "real function"
is every byte from the host's start to the end of its last instruction, including a word the split leaves between two
symbols (DE3's `nop` at D9F4). Figures are `tools/diff.py --nonmatching` on this branch's BASE unless a log is cited.

| # | Unit / file | Host (first entry) | Second entry | Reached by | Shared part | Tier today | What blocks MATCHING | PC build today |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| DE1 | st03 `forest_dialog_lead.c` | `Stg_face_near_obj_step` prologue at `0x8010D404` (F141) | `0x8010D400` (the split's symbol start; also `St03_step_idle`'s `jr` delay word, F140 / P020, `0x8010D3E4`, 28 B) | `jal 0x8010D400` from `Stg_roamer_frame` (`0x8010519C`, C); the handler table `D_80117110[2]` holds `0x8010D404` | one word (the `nop` at D400): idle's delay slot and the face symbol's first word | both FUNCTIONAL (idle 1 line, 32/28 B; face 16 lines, 176/192 B) | C idle always emits the `nop` itself (32 B); C face starts at D404. Measured jointly (nearpass2, typed approach-tail form): the 220 B pair is byte-identical, the whole overlay differs in one word, the `jal` at `0x8010519C` (now D404); with a D400 alias on idle + 28 (experiment below) no word differs | both FUNCTIONAL bodies; the D404 table word maps to `Stg_face_near_obj_step` through `tools/pc/closure.py` `R4_ENTRY_ALIASES` (hand-written); the `jal` is a C call by name |
| DE2 | st13 `objects_and_actors.c` | `Stg_chase_player_timed` `0x8010D928` (F204 / P115; split symbol 208 B, real function 268 B) | `func_8010D9F8` (`+208`, 60 B, P116) | falls through from the host; the host's two `j` at D9C0/D9DC to D9F8+40; 16 `jal`s from `St13_call_stale_tail_at_square_offsets` (a copy of st0e code whose `jal` meant st0e's own `Stg_fx_spawn_radial_burst` at the same address: a stale call, [M39]) | the last 60 B: the host's tail, run on its frame | host FUNCTIONAL (21 lines, 264/208 B); tail FUNCTIONAL stub + `INCLUDE_ASM` | none in the code: st0e/st14's FAKEMATCH body compiles to the whole 268 B (measured below). Blocked only by the symbol at `+208` ([M41] Q2) | host: FUNCTIONAL C; tail: `PC_HOOK(stale_tail, "st13:func_8010D9F8")` stops the PC build if a stale call is ever reached |
| DE3 | st14 `boss_and_lake_group.c` | `St14_spawn_crossing_fx` `0x8010D984` (split symbol 112 B; full span to the tail D984..D9F8 116 B, the extra word the `nop` at D9F4 after the symbol's endlabel; real function 172 B, ending at DA30) | `St14_stop_at_crossing_fx_tail` (`0x8010D9F8`, `+116`, 56 B) | a host branch into tail+4; 16 stale `jal`s from `St14_call_stale_tail_at_square_offsets` (same st0e copy as DE2) | the last 56 B | host FUNCTIONAL (27 lines, 160/112 B; C is 12 B short of the real 172 B); tail FUNCTIONAL stub + `INCLUDE_ASM` | host codegen first (27 lines), then the `+116` symbol | as DE2 (`"st14:func_8010D9F8"`) |

Not dual entries: main `Stack_switch_high` (jumps to a function start); the 96 coincidental words; library code.

## Experiment (scratch, not committed)

DE2 in place, source restored afterwards (`build/us/ovl/st13.bin` checked back to the good hash):

- st13 `Stg_chase_player_timed`'s `INCLUDE_ASM` replaced by st14's FAKEMATCH body (`src/ovl/st14/interactive_and_patrol_actors.c`, identical
  text), `func_8010D9F8`'s `INCLUDE_ASM` replaced by a top-level
  `__asm__(".globl func_8010D9F8\n.set func_8010D9F8, Stg_chase_player_timed + 208\n")`.
  **`make check`: `all 251 files byte-identical`, exit 0.** The alias came out `STT_FUNC`, size 268 (GAS copies the host's
  size); adding `.type func_8010D9F8, @function` and `.size func_8010D9F8, 60` gives `STT_FUNC` size 60 in `.st13_text`,
  `st13.bin` unchanged.
- The same object linked with a linker-script line `func_8010D9F8 = Stg_chase_player_timed + 208;` (an extra `-T` script):
  `st13.bin` byte-identical too, but the symbol is `SHN_ABS`, size 0, no type.
- DE1 (m7-dualentry1fix1), same method: both FUNCTIONAL arms of `src/ovl/st03/forest_dialog_lead.c` enabled, the face body in
  nearpass1's typed approach-tail form (`docs/hard/hard-m7-nearpass1-variants.md`, F141 "tail-reproduction") renamed to a
  scratch name `St03_face_body`, and after it
  `__asm__(".globl Stg_face_near_obj_step\n.type Stg_face_near_obj_step, @function\n.set Stg_face_near_obj_step, St03_step_idle + 28\n.size Stg_face_near_obj_step, 192\n")`.
  **`nice make check`: `all 251 files byte-identical`, exit 0.** `st03.elf`: `St03_step_idle` D3E4 size 32,
  `St03_face_body` D404 size 188, `Stg_face_near_obj_step` D400 size 192 `FUNC`; the call at `0x8010519C` is
  `jal 8010d400 <Stg_face_near_obj_step>`, so nearpass2's one differing word is gone. Source restored with `git checkout`.
- Tooling seen on the experiment: `tools/progress.py` reports `func_8010D9F8` as "neither defined in C nor INCLUDE_ASM'd";
  `tools/tablecheck.py` 44 units clean; `tools/fakematch.py` unchanged for st13. `tools/diff.py` compares against the split's
  208 B host symbol, so a host covering 268 B needs the alias's extent added.

## Strategies

| Strategy | `make check` byte-identical? | PC build (C1-C8) | Tooling cost | Unblocks |
| --- | --- | --- | --- | --- |
| **S1** `.set` alias next to the host, through one macro in `include/` (PS1 arm: `.globl/.type/.set alias, owner + off/.size`; PC arm: `STOP` or `FORWARD(target)`) | **yes**, measured (DE2, DE1) | no address in C (offset only, C5 clean, follows shifts); the alias is a real native function on PC: a forwarder to its named target (DE1: the face body) or the stale-tail stop (DE2, DE3) at a `PC_HOOK` site; R4 table aliases generated from the macro list instead of the hand-written `R4_ENTRY_ALIASES` | progress.py, untested_functional.py, formlint/devicelint/fakematch and extentlint learn the macro (the alias counts with its host); diff.py compares the host over host + alias extents; one lint that every dual entry has exactly one alias | DE1 and DE2 now (both measured), DE3 after its codegen |
| **S2** linker-script alias list (`config/entry_aliases.us.txt`, `ALIAS = HOST + OFF;`, like `config/link_aliases.us.txt`) | **yes**, measured (DE2) | same PC story; the list is the single source for PC tools | an extra `-T` per overlay in configure.py; the symbol is ABS with size 0, so every symbol-reading tool (diff, closure, redux_fncov, the R4 tables) must take sizes from the list | same as S1 |
| **S3** separate asm stub per second entry (host C + `INCLUDE_ASM` of the tail) | **no**: the host's C already emits the tail (268 B with the tail, DE2) and idle's C already emits the D400 `nop` (DE1); a stub duplicates those bytes and shifts the file (nearpass2: a config-only split loses the D400 entry; ptrorder: the file grows by 4) | n/a | n/a | nothing |
| **S4** C tail function + matching-only alias | the tail cannot be its own C function: DE2/DE3 tails have no prologue and run on the host's frame; DE1's "tail" is the host itself. Reduces to S1/S2 with a PC-only body for the alias, which S1 already has | as S1 | as S1 | as S1 |
| **S5** leave FUNCTIONAL (status quo, [M39] + [M41] Q2) | yes (asm) | unchanged | none | nothing: 6 symbols, 660 B (DE1 220, DE2 268, DE3 172) stay FUNCTIONAL/asm for good |

## Recommendation: S1

S1 keeps the build byte-identical (measured), gives the alias a proper sized function symbol in the text section (so
diff, objdiff, closure and the coverage tools see it with no special size table, unlike S2's ABS symbol), keeps the alias
on the line after the code it names, and covers all three rows with one rule: the rule separates the PS1 address (an
**owner** C function plus an offset) from the PC behaviour (**`STOP`**, or **`FORWARD(target)`** to a named C function),
because DE1's alias address lies in one function (idle's delay-slot `nop`) while a call to it runs another (face). S2 is the fallback if the user prefers no
top-level asm in game C (precedent for S1: `INCLUDE_ASM` is the same kind of top-level asm macro).

Proposed rule text (for `docs/lane-rules-promotion.md`, next free number after [M41]):

> **[M42] Dual entries** (user DE-Q1). Code entered at a second address that another C function's bytes hold gets
> one line after the C functions it names: `PS1_ENTRY_ALIAS(alias, owner, offset, size, pc)` (`include/entryalias.h`).
> **PS1 address:** `alias` is defined at `owner + offset` (a `FUNC` symbol of its own size, so every `jal` and table
> word resolves to the original address); `owner` is the C function whose bytes hold the alias's first word,
> `0 <= offset < sizeof(owner)`, `offset % 4 == 0`. **Extent:** either (i) **inside**, `offset + size <= sizeof(owner)`;
> or (ii) **shared prefix**, `pc` is `FORWARD(target)`, `target` is the C function that starts at the owner's end in the
> same file, `offset + size == sizeof(owner) + sizeof(target)`, and every owner word from `offset` to its end is a
> `nop`. **PC body:** `STOP` (form (i) only: a stale tail entered on another function's frame; the alias stops through
> `pc_hook_stale_tail`) or `FORWARD(target)` (form (ii) only: the prefix does nothing, so the alias calls `target` with
> its own arguments; `target` is a normal C function, and a table word holding `target`'s address names `target`).
> The alias has no tier of its own: it counts with its owner (form (i)) or its target (form (ii)), whose tiers follow
> the usual rules. Only addresses `tools/dualentry.py` lists may use it; `make check` fails on an unlisted alias, on an
> owner, offset, size, target or `nop` prefix that breaks the bounds above, or on an alias whose address or size
> differs from the split's symbol. No other `.set`, linker-script expression or hand-written `func + N` symbol.
> Supersedes [M39]'s "FUNCTIONAL body per symbol" and [M41] Q2's refusal for the rows it lists.

The three sites against this text:

| # | Declaration | Form and bounds | PC body |
| --- | --- | --- | --- |
| DE1 | `PS1_ENTRY_ALIAS(Stg_face_near_obj_step, St03_step_idle, 28, 192, FORWARD(<face body>))` after the face body | (ii): owner `St03_step_idle` C 32 B, `28 < 32`; target the face body at D404, C 188 B; `28 + 192 == 32 + 188 == 220`; the owner's word at +28 (D400) is the `nop`; address D400 = split symbol D400/192 | forwards to the face body: a call to D400 runs face (the `nop` does nothing), a return through idle never reaches the alias. `D_80117110[2]` (D404) names the face body itself, so `R4_ENTRY_ALIASES` loses its hand-written row |
| DE2 | `PS1_ENTRY_ALIAS(func_8010D9F8, Stg_chase_player_timed, 208, 60, STOP)` | (i): owner C 268 B; `208 + 60 == 268` | `STOP`, as the `PC_HOOK(stale_tail, ...)` today |
| DE3 | `PS1_ENTRY_ALIAS(St14_stop_at_crossing_fx_tail, St14_spawn_crossing_fx, 116, 56, STOP)` | (i): owner C must be 172 B (160 today); `116 + 56 == 172` | `STOP` |

`<face body>` is the C function at D404 (scratch name `St03_face_body`); its name is the DE1 promotion's naming choice. The
caller `Stg_roamer_frame` keeps calling `Stg_face_near_obj_step`, which stays the D400 name, so no caller changes.

Follow-up tasks it implies:

1. **m7-dualentry2 (tooling, Claude or Sol):** `include/entryalias.h` (PS1 and PC arms); `tools/dualentry.py` (the two
   sweeps of this survey, with an allowlist of the three sites, run by `make check`) and its test; `tools/progress.py`,
   `tools/pc/untested_functional.py`, formlint/devicelint/fakematch/extentlint and `tools/diff.py` learn the macro (host
   extent = host + aliases); `tools/pc/closure.py` reads its R4 entry aliases from the macro instead of the hard-coded
   `R4_ENTRY_ALIASES`. No game C.
2. **DE2 promotion (st13):** `Stg_chase_player_timed` to FAKEMATCH with st14's body (ps1-split, D7, as its copies; measured
   byte-identical here) + `PS1_ENTRY_ALIAS(func_8010D9F8, Stg_chase_player_timed, 208, 60, STOP)`; functests
   `st13_Stg_chase_player_timed` and `st13_func_8010D9F8` kept.
3. **DE1 promotion (st03):** `St03_step_idle` as plain C (32 B, carries the shared `nop`), the face body at D404 in
   nearpass1's typed approach-tail form under a new name, and the DE1 line of the table above (form (ii), `FORWARD`).
   Measured byte-identical here (scratch); the promotion re-measures the whole overlay and checks the typed-tail form's
   device status (`NearpassApproachTail`, a `/* PS1-layout */` cast) against the [P]/[M] rules first.
4. **DE3 (st14):** `St14_spawn_crossing_fx` codegen to the whole 172 B (27 lines and 160 B today, 12 B short; normal time
   box), then `PS1_ENTRY_ALIAS(St14_stop_at_crossing_fx_tail, St14_spawn_crossing_fx, 116, 56, STOP)` (inside: 116 + 56 =
   172; until the host's C reaches 172 B the bounds check refuses the line, as it should).
5. **Docs:** [M42] text, [M39] marked superseded for these rows, `docs/hard-ptrorder.md` st03 entry and the source comments
   of the six symbols updated as each promotion lands.

## DE-Q1 (for the user)

Adopt **S1** with the [M42] text above: one `PS1_ENTRY_ALIAS(alias, owner, offset, size, STOP | FORWARD(target))` line,
PS1 address = owner + offset (a sized `.set` alias), PC body = stale-tail stop (alias inside its owner) or a forwarder to
the named C function that starts right after a `nop`-only prefix (DE1), tool-listed sites only. It covers all three
sites with one rule; DE1 and DE2 are measured byte-identical, DE3 waits for its host's codegen. Choices: (a) S1 as
proposed (**recommended**); (b) S2, the same owner/offset/target contract as a linker-script list instead of inline
`.set` (ABS symbols of size 0, so every symbol-reading tool takes sizes from the list); (c) S5, leave the six symbols
FUNCTIONAL for good (status quo, 660 B).
