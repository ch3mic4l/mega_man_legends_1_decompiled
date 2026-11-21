# m7-solsw45 r1: bounded MATCHING retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`. All main pool units use -G32; overlay pool units use -G0.
No compiler settings, claims, non-pool source, farm jobs, permuters or local PC test suites changed.
Measurements marked by name used `tools/diff.py --nonmatching --by-name` while the linked overlay was stale.
ASM measurements of the original INCLUDE_ASM are not C matches.

## Priority ASM functions

- st06 `func_8011A59C` (about 5 focused minutes): measured the current st05 FUNCTIONAL sibling as a scratch C baseline:
  22 differing lines, score 340, 572/572 B (by name). Moving the signed-separation narrowing after the direction arms,
  instead of chaining both assignments in each arm, gives 40 lines / 440 / 572 B. The baseline retains the documented
  sub-pointer/axis register rotation, an extra move after mflo, and the final speed-load order. Prior forms and excluded
  devices: `hard-m7-families12.md`, `hard-m7-stagefam2.md`, `hard-m7-stageasmfam1.md`. No fresh match; original ASM restored.
- st06 `func_8011CBE4` (about 4 focused minutes): sibling baseline 59 / 2175 / 716:720 B (by name).
  Fresh sequential x-absolute-value then z-distance form: 100 / 1865 / 712 B; adding an independent z-position snapshot
  and moving route-mode extraction beside the z-distance: 100 / 1725 / 708 B. All three naturally allocate the 32-byte
  frame; no explicit frame pad was added. Register choices, field-load scheduling and branch tails remain different.
  Earlier history: `hard-m7-families9.md`, `hard-m7-stageasmfam1.md`. Original ASM restored; no FUNCTIONAL body added.

## Fresh FUNCTIONAL retries

- st1e `func_80102FD8` (about 9 focused minutes): a complete data-object byte view makes the row-zero previous-row
  read defined (it reads the last sprite byte), but gives 54 / 793 / 492:512 B by name; signed index arithmetic is identical.
  A real union-backed `u8 rows[363][4]` covering all 195 sprite records and 168 scroll rows, with index `195 + row - 1`,
  gives 13 / 65 / 512 B by name, then **3 / 15 / 512 B with a fresh linked ELF**. The three true differences are the
  addiu index constant and two relocation immediates: gcc adds 194 to the row before scaling, whereas the target subtracts
  one and uses the list address. Equal final addresses are not byte identity. An interior pointer to row 195 gives
  51 / 778 / 492 B after address normalization; narrowing the previous-row index gives 66 / 973 / 504 B by name;
  a full-width row with explicit signed-halfword comparisons gives 67 / 2218 / 512 B by name. No pointer held across
  calls, artificial constant local, fake inner-array overrun or uninitialized read was retained. Prior history:
  `hard-m7-stageasm21.md`. All type and source probes restored exactly; existing fixture unchanged.
- st06 `func_8011C0CC` (about 4 focused minutes): a complete record view with four real two-word entries at +0xD4 gives 10 / 60 / 224 B by name
  (eight register differences plus two symbol-name differences), versus baseline 8 / 50 / 224 B with address resolution.
  Reversing the independent counter initializers gives 13 / 88 / 224 B by name. A standard for-header index update
  gives 11 / 80 / 224 B by name. The original index/object saved-register swap persists. No cancelling
  operations were added. Prior history: `hard-m7-families15.md`, `hard-m7-stagefam6.md`, prior Sol swarm 3.
  Source restored exactly; no fixture changed.

- st1e `func_80102FD8`, final typed-row follow-up (about 2 more minutes): a genuine four-field row record and a table
  pointer used for all three glyph fields and the previous row height gives 47 / 1613 / 480:512 B by name. It eliminates
  too much index work. This also was restored; no source improvement or type change was retained.
- st06 `func_8011FC94` (about 3 focused minutes): a real +0xCC route sub-record plus a shared Boolean arrival condition
  gives 29 / 1863 / 412:424 B by name. A full-width heading in that same fresh form gives 36 / 1562 / 396 B by name.
  The source still differs in facing/heading reloads, prologue scheduling and merged branch tails. Earlier typed route,
  s16, reload and shared-exit work is in `hard-m7-stagefam5.md` and `hard-m7-stageasm6.md`. Original body restored.

## Measured and history-screened without a fresh form

These twelve entries are untried in the fresh-form count; their entry measurements are not new attempts.
No fixture or declaration was altered. Entries with a historic device remain FUNCTIONAL.

| Function (unit) | Entry lines / score / bytes if unequal | Reason and consulted history |
| --- | --- | --- |
| `func_8011DEA8` (st06) | MATCH, 244 B | Position self-stores are D2; `hard-m7-stagefam4.md`, prior Sol swarm 22. |
| `func_801028DC` (st0c) | 3 / 15 | Explicitly excluded 388 B family despite appearing in the pool. The 11-03 solsw34 ruling refuses splitting its one halfword read into manufactured field uses. `hard-m7-stagefam3.md`, prior Sol swarm 11/19. |
| `func_80062CF0` (main) | 5 / 265 | Row-word carry across an unrelated clear remains refused by the 11-02 ruling; no opaque call intervenes. `hard-m7-lastasm1.md`, prior Sol swarm 5/19. |
| `func_8011EEBC` (st06) | 6 / 320 / 756:760 B | Signed random shift/register choice remains; parking 0xF has no target-held-register evidence. `hard-m7-stagesingle1.md`, `hard-m7-retry7b.md`, prior Sol swarm 22. |
| `func_80101E90` (st0c) | 7 / 285 / 640:644 B | Shadow-copy/y-update scheduling gap. Typed, arithmetic and complete-copy probes already logged in prior Sol swarm 11/19/22 and `hard-m7-stagerule1.md`. |
| `func_800D8988` (shl_0d) | 19 / 684 / 212:228 B | Explicit 11-02 refusal: two reads of the same level byte are one distinct field; no second use may be manufactured. `hard-m7-leftover1.md`. |
| `func_8011CEB4` (st06) | 21 / 780 / 304:308 B | Callee copies eight bytes. Six-byte probes are invalid, complete-copy/pad-value probes already logged. `hard-m7-stagefam2.md`, `hard-m7-stageasm6.md`, prior Sol swarm 22. |
| `func_800D8D08` (shl_0d) | 45 / 443 / 768:776 B | Register rotation and hazard nops; goto/while, offset type, reversed clears and real segment-view forms already tried in prior Sol swarm 14. |
| `func_80103438` (st06) | 47 / 950 / 708:728 B | Closer mixed player views are a device; `hard-m7-stagesingle1.md`, `hard-m7-retry2a.md`, prior Sol swarm 17. |
| `Effect_draw_radial_lines` (main) | 79 / 3785 / 924:928 B | Complete radial-record, loop widths and arithmetic reassociations already logged; trig/primitive allocation remains. `hard-m7-mainretry5.md`, `hard-m7-maintwentieth1.md`, prior Sol swarm 19. |
| `func_800477A0` (main) | 88 / 3270, 1064 B | Complete motion/matrix and per-case forms already logged; branch/register choices remain. `hard-m7-mainbig5.md`, `hard-m7-stageasm48.md`, prior Sol swarm 19. |
| `func_80047354` (main) | 153 / 9548 / 768:848 B | Mode-specific stores and duplicated switch arms already tried; tail merging remains. `hard-m7-mainretry5.md`, `hard-m7-maintwentieth1.md`, prior Sol swarm 19. |

Outcome: 0 promoted / 5 fresh misses / 12 untried. All source probes were restored exactly to the base.
