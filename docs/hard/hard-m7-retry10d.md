# hard.md continued: m7-retry10d

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

m7-retry10d r1 (decomp lane) rechecked the main FUNCTIONALs that `docs/hard/hard-m7-mainrule1.md` excluded, against the rulings since
2026-11-01. Figures are `tools/diff.py FUNC --nonmatching`. `func_80062118` matched (sibling cursor form, frame slot shared with
`func_8005CCF4`/`func_8001BB4C`). Six came closer and stay FUNCTIONAL (after the r1fix review fixes below). The rest stay as they were.

## User rulings, 2026-11-04

- `func_80027678`: a `memmap.h` constant for `Draw_timer_last`: refused.
- `func_80031F84`: a narrower `u16` parameter (callers pass a word): refused.
- `func_80027BE0` / `func_80027D94`: the tag as a cast word store: refused.
- `func_80025900`: keeping the closer form is fine, subject to C6 (the r1fix review); with `PSX_LINK` restored it is back to the
  pre-retry10d body.

## Closer, still FUNCTIONAL

- `func_80031F84` (13 → 12 lines): the two call arms duplicated (11-02 ruling). The rest is the prologue: a `u16 flag` parameter
  matches, but the callers pass a word: refused (user, 2026-11-04: narrow param vs word callers).
- `func_80027678` (43 → 33 lines): frame slot shared with `func_80024E94`. A `memmap.h` constant for `Draw_timer_last` gives a full
  match: refused (user, 2026-11-04: memmap constant for a game variable).
- `func_80027BE0` (70 → 49 lines, 416 / 436 B) and `func_80027D94` (65 → 31 lines, 464 / 484 B): named mask locals (11-01 named
  const local), record iteration (`rec++`, `&rec->prim[buf]` and `rec->idx` from the current record each pass). The record cursors
  of r1 (33 / 13 lines) stepped a scalar's address across records and cast an interior primitive to a record pointer (UB); the r1
  review refused them. A cursor variant (p computed before the loop and again after `rec++`) gave 39 / 25 lines at a higher score
  (1510 / 1605) and was not kept. The tag store the asm does as one word through a cast: refused (user, 2026-11-04: cast word
  store). A 30-min farm permuter on the r1 D94 (job 1q6q7t20) found nothing honest: its best output (12155) zeroes the quad count.
- `func_8002AEE4` (217 → 151 lines, 996 / 996 B): record cursors; PS1-layout tags on the header and vertex views. The r1 named
  tag/mask locals (114 lines) built the OT link by hand; the review restored `addPrimLen(slot, packet, 6/8)` (C6: the mask-local
  ruling does not waive it).
- `func_80023144` (179 → 173 lines, score 4710 → 4300): the w/h word and the SPRT command word as locals set once per tile row.
  The command word `code | 0x64000000` written inline is hoisted by cc1 to the record loop. The target builds it at the row loop.

## Back to the pre-retry10d body

- `func_80025900` (181 lines, score 6428, 2416 / 2412 B): r1's link mask as a named local (173 lines, score 4691) replaced
  `PSX_LINK(p)` at both link sites, against C6. With `PSX_LINK` restored the mask local is unused and the body is the pre-retry10d
  one, so it no longer counts as closer. The user (2026-11-04) had accepted the closer form subject to C6.

## Unchanged

- `func_800177CC` (2 lines): no new ruling applies. Goto was tried in swfix16; the post-increment copy is codegen.
- `func_800316BC` (2 lines): no new ruling applies. Remaining lines: the in-branch `Pool_classC0_in_use` reload and the slot-pointer copy.
- `func_8003EEC0` (1 line): no new ruling applies. Remaining line: the delay-slot fill (a1/a0 order).
- `Map_window_draw` (8 lines): no new ruling applies. The pad store is sunk and `move s2,v0` remains. Store order changes neither.
- `func_80039E50` (8 lines): no new ruling applies. The `CAMW(0xC)` load is hoisted, and the early-load ruling needs an opaque call
  between, which this function lacks.
- `func_8006227C`, `func_80062028`: no new ruling applies. cc1 hoists the loop constants (a set-once local changes nothing), and
  goto was already tried.
- `Light_fixed_models` (25 lines): a mask local was tried, with no gain.
- `func_800394AC`: no new ruling applies. What remains is layout work.
- `func_800238B4`, `func_80027F78`, `func_80020BB4`: no new ruling applies. These are handwritten functions.
- `func_80024F30`: a mask local was tried, with no gain. The rest is register allocation; the frame is 0x70 vs 0x68.
