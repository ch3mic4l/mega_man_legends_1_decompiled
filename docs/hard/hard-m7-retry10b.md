# hard.md continued: m7-retry10b

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

m7-retry10b r1 (decomp lane) retried the free stage files: st15 `text.c`, st18 `text.c`, st1b `walker_talk_actor.c` and
`route_actor.c`, st1e `text.c` and `sprite_scroll_textures.c`, st07 `text.c`, st02 `flight_motion.c`. Figures are
`tools/diff.py FUNC --nonmatching`. Two functions matched under the 11-01 named-constant ruling: st15 `func_80101DF8` and st18
`func_80100AE8`. Both hold the 0x4210 brightness in a register of its own ahead of the fill loop, and both use a non-const local
because `const` folds the value into the loop. The rest stay as they were.

## Unchanged

- st15 `func_801003A0` (20 lines, 264 / 256 B): a full match needs two forms together. The first is a non-const `s32 bit = 2;`
  used as `f00 &= ~bit` / `f00 |= bit`; the asm keeps -3 in a register. The second is a second pointer local (`child` for the
  f34/f2C/f38/f30 children, `obj` for f24/f28). The f38 read also has to be the word read `*(u32 *)&rec->f38`. With these the
  function MATCHES. Declared `const`, the mask folds to `andi 0xFD`: 17 lines. With one pointer local and the non-const mask: 13
  lines (score 65). The 11-02 rule allows a named local without a loop only when it is `const`. No ruling covers the second
  pointer local. The function stays FUNCTIONAL; the form is a question in the m7-retry10b report.
- st1b `Stg_intro_step` (50 lines, 440 / 472 B; family st03 `Stg_intro_step`, st08 `func_80108D18`, st10 `Stg_intro_step`, st12
  `func_80105DA0`, st13 `func_80110E1C`, all FUNCTIONAL): the target carries an always-0 register in s2. The register is added to
  the halfword and tested. Only the 0-in-an-s16-local device closes the gap (D4/D10, `hard-m7-devsweep2.md`). That use is
  arithmetic on a zero, not a constant kept for a use the source has, so the 11-01/11-02 named-constant rules don't cover it.
- st1b `func_8010A380` (44 lines, 436 / 424 B; 8-copy family F129): register allocation and the order of the f44 stores. Logged
  as far off in `hard-m7-stagerule1.md` and `hard-m7-families3.md`; nothing new within the time box.
- st02 `func_8010469C` (score 7): only the early OT read (D10) closes it; farm job txzkkcx5 found no other form.
- st02 `func_80105AB8` (score 0): an isolated frame pad, and no sibling has its frame (11-02 frame-gap ruling; `hard-m7-devsweep2.md`).
- st1e `func_80100D84`: needs a write-only StgPos pad (D5); even with it, 29 lines remain (an a0/v1 swap).
- st1e `func_80102FD8`: only the UB `[row-1]` read matches (refused).
- st07 `Stg_entry_setup`: only the refused F354 early pointer matches (11-03 ruling).
