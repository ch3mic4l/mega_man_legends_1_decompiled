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
