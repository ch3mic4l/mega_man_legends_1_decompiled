# hard.md continued: m7-retry10d

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

m7-retry10d r1 (decomp lane) rechecked the main FUNCTIONALs that `docs/hard-m7-mainrule1.md` excluded, against the rulings since
2026-11-01. Figures are `tools/diff.py FUNC --nonmatching`. `func_80062118` matched (sibling cursor form, frame slot shared with
`func_8005CCF4`/`func_8001BB4C`). Eight came closer and stay FUNCTIONAL. The rest stay as they were.

## Closer, still FUNCTIONAL

- `func_80031F84` (13 → 12 lines): the two call arms duplicated (11-02 ruling). The rest is the prologue: a `u16 flag` parameter
  matches, but the callers pass a word (question in the report).
- `func_80027678` (43 → 33 lines): frame slot shared with `func_80024E94`. A `memmap.h` constant for `D_800D9BE4` gives a full
  match; it is not a ruled form (question in the report).
- `func_80027BE0` (70 → 33 lines) and `func_80027D94` (65 → 13 lines): named mask locals and record cursors (11-01 named const
  local). The remaining lines are the tag store, which the asm does as one word through a cast (question in the report). A 30-min
  farm permuter on D94 (job 1q6q7t20) found nothing honest: its best output (12155) zeroes the quad count.
- `func_8002AEE4` (217 → 114 lines): named tag/mask locals and record cursors; PS1-layout tags on the header and vertex views.
- `func_80025900` (181 → 173 lines, score 6428 → 4691): the link mask as a named local. Size 2428 B vs the target's 2412 B.
- `func_80023144` (179 → 173 lines, score 4710 → 4300): the w/h word and the SPRT command word as locals set once per tile row.
  The command word `code | 0x64000000` written inline is hoisted by cc1 to the record loop. The target builds it at the row loop.

## Unchanged

- `func_800177CC` (2 lines): no new ruling applies. Goto was tried in swfix16; the post-increment copy is codegen.
- `func_800316BC` (2 lines): no new ruling applies. Remaining lines: the in-branch `D_800987EC` reload and the slot-pointer copy.
- `func_8003EEC0` (1 line): no new ruling applies. Remaining line: the delay-slot fill (a1/a0 order).
- `func_80020A4C` (8 lines): no new ruling applies. The pad store is sunk and `move s2,v0` remains. Store order changes neither.
- `func_80039E50` (8 lines): no new ruling applies. The `CAMW(0xC)` load is hoisted, and the early-load ruling needs an opaque call
  between, which this function lacks.
- `func_8006227C`, `func_80062028`: no new ruling applies. cc1 hoists the loop constants (a set-once local changes nothing), and
  goto was already tried.
- `func_8003A744` (25 lines): a mask local was tried, with no gain.
- `func_800394AC`: no new ruling applies. What remains is layout work.
- `func_800238B4`, `func_80027F78`, `func_80020BB4`: no new ruling applies. These are handwritten functions.
- `func_80024F30`: a mask local was tried, with no gain. The rest is register allocation; the frame is 0x70 vs 0x68.
