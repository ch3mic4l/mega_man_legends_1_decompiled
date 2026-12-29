## Word masks

Proposal B of the user's ruling of 2026-10-05 (ramexcl r1). The Redux reference is unchanged and the probe clears no RAM: **both sides apply the same
word-granular mask list to a scratch copy of the 2 MiB before hashing** (pages and 64-byte lines), so ps1ram and Redux's RAM are never written. The list is the new
`words:` section of `config/pc_ram_excluded.yaml` (its header documents the keys: `lo`+`hi`, or `symbol` (+`words`), or `generate: psyq-only`; optional `stride`+`offsets`
(the masked word offsets in each record of a range), `keep` (the mask of bits that stay compared, default none), `when_window` (`0x14` or `0x13`: applies only at checkpoints
whose own window word is that loaded chunk id; each side tests its own word), `class`, a one-line `reason`).

**Classes** (the first five existed; a one-line definition each, also in the file header):
- `kernel`: the BIOS/kernel area, or a word the BIOS/crt0 start-up or the kernel's event table fills (the HLE keeps its own kernel block).
- `stack`: stack pages: native stacks (`pc_coro`) differ from the PS1's, and the PS1's hold return addresses.
- `pointer-extern`: a page or word holding a pointer-bearing extern or a kernel TCB record (host-sized slots).
- `sound-staging`: SPU/VAB staging the PC's sound stubs do not fill (the in-place rewrite of a VAB head by `SsVabOpenHeadSticky`; `when_window: 0x14`, stride 16, offsets 8 and 12 as measured).
- `host-value`: a word where the game stores a host-specific value (`VSync(1)`'s scanline counter: `D_800D9BCC`, `D_800D9BD0`).
- `loader-leftover`: LOGO.EXE's residue in Redux's RAM (its CD sector buffer `0x800F0000-0x800F07FF`, its STR buffers in the stage window at checkpoints 4 and 5) that the PC never had. **Guarded, by
  ownership and not by value**: the entry hides only residue nobody wrote. Redux's probe puts Write breakpoints over the guarded ranges at checkpoint 0 and records, per checkpoint, the guarded words a
  load has written since then (a word counts when a written byte overlaps the bits its run masks: a load that writes only the kept half of a word leaves the masked half residue); such a word is no longer
  leftover, so **neither side masks it** and it is compared as it is (`owned_words`, the `ramowned.txt` record). The PC keeps its zero guard on every word still masked: its masked bits must be zero
  and Redux's must equal its checkpoint-0 values; a word that violates this is counted (`guard_violations`) and makes the checkpoint a DIFF. So a load that restores the checkpoint-0 bytes, or one the PC
  misses, cannot hide behind a value check: the word is owned, compared, and differs when the PC lacks the copy; and an incorrect PC zero copy where Redux's load owned the range is a DIFF too.
  The two breakpoint controls (the stage window word's watch fired, and the small-OT watch saw DMA writes) keep the visibility honest; the watches cost nothing measurable (two runs 1 m 40.5 s with and without).
- `hle-state`: the Psy-Q library's own variables, which the PC never writes (no library code runs) or the HLE keeps differently (`Cd_result` and the generated set below).
- `documented-deviation`: a difference of an HLE that this document documents (the eight ordering-table first words `ClearOTag(R)` writes: "libgpu HLE").
- `timing`: a loop-pass word that hides a real, known one-pass difference of the PC's CD timing (`Cd_state_ticks`, `D_80098934`, `Moji_frame_counter`, `D_800C0CC4`, `D_800C0D54`; "Attribution", Timing). These
  hide a real difference until the timing question is settled; each reason says so.

**psyq-only generator.** `generate: psyq-only` is resolved by `tools/pc/ramhash_mask.py` by **address and span**, not by symbol name: the game's roots are the targets of the game objects' relocations,
each **symbol plus its effective addend** (ramexcl r3): the MIPS REL entries keep the addend in the instruction or data word, so the generator reads it from the object's section contents
(`rel_addends`): an `R_MIPS_32` is the word at the site, `R_MIPS_GPREL16` the sign-extended low 16 bits, an `R_MIPS_HI16`/`R_MIPS_LO16` pair `(high << 16) + sign-extended low` (each HI16 pairs with the next LO16 of the same
symbol in the table, as the ABI says; that pair is exact). A LO16 with no HI16 pending (several loads after one `lui`, or a base kept in a register) is **reused**: the table does not say which `lui` supplies its base, so the generator does not try to tell:
the candidates are the HI16 relocations of the same symbol *in the same object section* (a section holds every function, so a pairing across
a function boundary and a loop's back edge are covered); with one distinct high half for the symbol it is that one (exact); with several the reference reaches `symbol + (hi_k << 16) + lo` for **every**
high half `hi_k` of the symbol in the section (one target per `hi_k`: that set contains the true one whichever `lui` it was). No register is matched and no dataflow analysed: the load's base register does not say which `lui` supplied it (a copy or an `addu` can put another base there). The rule is conservative and complete, with no residual.
A `jal`/branch target (code) is 0. A reference then reaches the symbol's own span (the whole object is
reachable from its base) and the one byte its addend computes, also past the symbol's size or inside the neighbour of an unsized symbol. An addend that cannot be determined (an unpaired HI16, an undecoded relocation type,
a site outside the section's contents, a reused LO16 of a symbol with no HI16 in the section) reaches the **whole candidate data interval** (`main_DATA_START`..`main_BSS_END`, below the symbol too: the target may be negative), for a direct reference and for a data-table entry alike. A reference through a data section symbol (`.data`/`.sdata`/`.bss`: the link places it, the objects do not say where) is placed through the link map (`build/us/main.map`, m7-ramhashmask1): it reaches that object's own section span and the byte its addend computes, like a symbol's span. When the map does not place it (no map, a size other than the object's, two placements) it reaches
everything, so no candidate is masked, and one warning line on stderr says so. The current build has one such object, `memcard_save.c.o` (6 GPREL16 references into its 15 B `.sdata`, all placed), and no undetermined addend (0 of 21,942 relocations; of the 6,222 HI16/LO16 pairs all 6,222 are table pairs, 0 reused LO16 sites). The reached storage is every definition of every reached name, by address span (an unsized symbol is one byte, an alias or an
interior address reaches the object it sits in), followed through the data objects' relocations (a game-referenced table that holds the address of a library variable, plus the table entry's own addend, reaches that storage) to a
fixpoint; a site the generator cannot resolve exactly (an inexact or source-less one) is followed conservatively, that is the target is kept compared. The candidates are the sized, single-address, non-function, library-named,
non-heap data symbols between `main_DATA_START` and `main_BSS_END` whose span overlaps no reached storage; a word is masked only if every other symbol touching its bytes lies wholly inside the merged candidate spans (a word that
rounds into game storage stays compared). Words an explicit entry lists are subtracted. `.venv/bin/python tools/pc/ramhash_mask.py --psyq-only` prints the symbols and the word count, `--list` the resolved
entries. It is regenerated at every run from the build. Against r2 and r3 (addends ignored / the last high half paired): the same 363 symbols and 10,668 words, the same mask (120,112 words, SHA-1 unchanged); of the 21,942 relocations 1,185 carry a nonzero
addend (1,157 in game objects, 24 in library objects, 4 in data objects) and none lands in a selected variable. Against r1 (name-based): the one word that left is `0x800C0F94` (`D_800C0F68`, 46 bytes, ending mid-word,
`D_800C0F96` is game storage). Seven data relocations target candidates, all from sources no game code reaches.

**Consistency.** The resolved list is written as `build/pc/ramhash/rammask.txt` (`rammask 1`, `sha1`, `runs N words W`, one `run ADDR NWORDS KEEP WHEN GUARD` line each, `end`; the SHA-1 is of the run lines).
`redux_ramhash.py` passes it to the probe (`MML_RAMHASH_MASK`; `--mask FILE` or `--no-mask`) and records `mask` (`sha1`, `runs`, `words`, or null) in both JSON files. **What each file records**:
`redux.json` (the page file) has per checkpoint `masked`, `guard_violations`, `owned_words` and `owned` (the owned runs `[address, words]`), and `owned` (`sha1` of the ownership record, or null) at top
level; `redux.lines.json` (the line file) has per checkpoint `masked`, `guard_violations`, `owned_words` and the `owned` identity at top level, no owned runs. `redux_ramhash.py` also writes
`ramowned.txt` (`ramowned 1`, the mask's SHA-1, the SHA-1 of the cp lines, one `cp N <-|0xADDR:NWORDS,...>` line per checkpoint, `end`). `ramhash_run.py` hands the mask to `pc_game --rammask FILE` and the record to
`--ramowned FILE`; `pc_game` refuses a malformed file (misaligned, overlapping, outside the RAM, wrong counts or SHA-1, a record of another mask) and records the same fields in its page file (`masked`,
`guard_violations`, `owned_words`, top-level `owned`) and line file. A mask with a guarded run needs the record: without it the first checkpoint is refused, as is a checkpoint the record has no line for.
**The comparer requires the evidence**: a file hashed with a mask must carry `masked`, `guard_violations` and `owned_words` at every checkpoint (page and line files; the writers emit them in both: the Redux
runner copies the page log's counts of the same checkpoint into `redux.lines.json`, `pc_game` writes the same three numbers in both files), Redux's page file the owned runs at
every checkpoint when the mask has a guarded run, and both files (and both line files) the same `owned` identity; a missing field, a mismatch or a count of the wrong type is exit 2, and the legacy defaults apply only to an
unmasked file. Every checkpoint of a line file is held to the mask list and the ownership record (`masked` = words that apply at its page checkpoint's window word minus the owned, `owned_words` = the record's)
and to the same checkpoint of its page file (all three counts equal, so a nonzero `guard_violations` in a line file the page file does not have is exit 2), also at checkpoints beyond `--common`. It resolves the list itself, checks both files were hashed with its SHA-1, derives the expected `masked` (words that apply minus owned) and compares it per checkpoint and side.
The match line adds `words masked: class count, ...` and `leftover words a load owns, compared: N`.

**Result** [M] (`make pc-ramhash`, 6 of 6 checkpoints on both sides): differing lines before the masks 33/131/135/140/5332/5332 (unchanged since r1), after 0/0/0/0/0/0; every checkpoint MATCH (checkpoints 0-3: 296 pages compared, 216 excluded;
4-5: 480 compared, 32 excluded); guard violations 0; the two Redux runs identical. Words masked at checkpoints 4 and 5: loader-leftover 108,186, hle-state 11,380 (r1 11,381: the word `0x800C0F94`), sound-staging 524,
documented-deviation 8, kernel 7, timing 5, host-value 2 (checkpoints 0-3: loader-leftover 512, hle-state 11,380, documented-deviation 8, kernel 7, timing 5, host-value 2). **Owned words: 0 at every checkpoint.** The probe's Write
breakpoints saw two CPU writes (PC `0x8001C314`, in `Cd_state_read_chunks`'s range) to the two kept bytes of the word `0x8016734C` (the MDT chunk's last two bytes, the kept half of that entry): the masked half is still
residue, so the word stays masked and guarded (r1's value-based guard happened to pass for the same reason). No difference remains outside the masks; the `timing` entries do hide the one-pass difference of "Attribution".

Tests: `tests/test_ramhash_mask.py` (schema and field types, resolution, overlaps, symbols, the generator rule and its regressions, the mask text, the reference application, the guard, the ownership record), the Lua side in `tests/test_redux_ramhash.py`, the comparer in
`tests/test_ramhash_compare.py`, the writer in `pc_cdtest` (`exetest.c`, `test_ramhash_mask`) and `tests/test_pc_ramhash.py`. `tests/test_ramhash_scenario.py` composes the two ownership controls end to end (needs `make pc-test` for `pc_cdtest`): synthetic Redux and PC images, the Redux side hashed by the probe's own Lua `apply_mask` under LuaJIT with the written-bytes array the ownership record comes from, the PC side by the C writer through `pc_cdtest --ramhash-scenario MASK OWNED PAGES LINES WINDOW:IMAGE...` (loads the images into `ps1ram`, one checkpoint each), then `ramhash_compare.py` on the page and line files: a correct copy MATCHes with the owned words compared; a missed copy where Redux's load restored the checkpoint-0 bytes, and a wrong all-zero copy, are DIFFs; a PC run with another ownership record is exit 2; and the same images with the ownership handling disabled in memory (the Lua branch off, the comparer's record lookup off, the record emptied) no longer give those verdicts.

