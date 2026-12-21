# m7-cgen1d: codegen census retries with the farm permuter (swfix)

Lane 5, task m7-cgen1d r1, base `7ae18169f` (no master merge). Figures are `tools/diff.py FUNC --nonmatching` differing lines (score),
bytes built / expected, measured by address on a built tree; `--by-name` figures, where quoted, are marked so (by name a `lui`
with no relocation in the target counts as equal, so it can read one line lower). Rulings: `docs/lane-rules.md` (master's copy,
through "User 2026-11-10").

Result: 4 of the 13 census rows retried, 0 MATCHING gained; the other 9 are skipped because an open branch changes their file.
No source change is left in the range (`84c829f85` was reverted by `536023802`: it compared a by-name figure against a by-address one).

## Retried and missed

| Unit | Function | Figures | Forms tried (30 min each) | Farm permuter (45 min, 8 cores, NFS) | Why it stays FUNCTIONAL |
| --- | --- | --- | --- | --- | --- |
| support/support_screen | `func_801D8490` | 8 (250), 148 / 148, unchanged | the OT ends as byte offsets (`(u8 *)D_800A4D40 + (b << 14) + 0x3FFC`), as indexes (`&D_800A4D40[(b << 12) + 0xFFF]`), base-first (`(D_800A4D40 + 0xFFF) + ...`), index-first, and four 2-D forms (`((u32 (*)[0x1000])D_800A4D40)[b]`, `+ 0xFFF`, `&...[b][0]`, pointer-to-row): all 8 lines (the same RTL) or 31 lines, 156 B | job aysp7qoa (big-box), 610,679 iterations, base 120, best 115: a `u8` local holding the constant 12 and the shifted byte (it truncates `b << 12` to 0: not even equivalent), a parked constant and a dead pointer. Not usable | register allocation only: the original keeps the table base in a0 and the scaled index in a1 and adds 0x3FFC after the sum; every C form above folds 0x3FFC into the base first. Main's `func_800137D4` / `func_80015DB4` have the same miss and are FUNCTIONAL too |
| st0b/lake_encounter | `func_80117B14` | 7 (255), 316 / 316, unchanged (by name 6 (250)) | the side test as if/else (by name 6 / 250, the same as the ternary; committed in `84c829f85` on a misread 7 → 6, reverted); the player's coordinate on the left (`*playerX < row->x`, `D_800B51C8[0] < row->z`): the load order is then right but the result takes the other operand's register (by name 7 / 240, 9 lines 320 B, both 10 lines 320 B); `!=` / swapped arms 9 lines (450); difference forms 10-11 lines, 320-324 B | job ayvhbvn7 (dl360), 179,012 iterations, base 120, best 90 (three outputs): (1) `row->x` staged through `hit` before the compare plus the z swap, (2) the dead parameter `table_index` reused as the flag plus the z swap, (3) a `do { } while (0)`: (1) and (2) measure 11 lines (90) by name, more lines than the base; (3) is a refused device | two comparison load orders: the original loads the player's coordinate first and still gives it v0; no plain C form found gives both |
| st02/opening_flight_scene | `func_8010348C` | 46 (3693), 356 / 360, unchanged | the two sequence globals as one typed state record (`{ u32 cursor; u16 elapsed; }` through a pointer to `D_8010A610`): 49 lines, 344 B, worse (and a cast view of two separate globals: not a candidate to commit) | job ayx440sy (white-box), 410,531 iterations, base 4170, best 1940: `do { } while (0)` (refused, 11-03); next ones `(short)` narrowing plus `do { } while (0)`, and forms that reuse `cursor` for the tick count and then compare `(s16)cursor` (the address) with the ticks: wrong code. Not usable | the original holds `&D_8010A614` in a3 across the tick update and updates the cursor through `&D_8010A610` in a register: the refused early-address / `&counter` device (`docs/hard/hard-m7-stagesingle1.md`, `docs/hard-ptrorder.md`) |
| st0b/effects_and_shots | `func_80111E90` | 25 (563), 364 / 372, unchanged | none new: the call `Stg_rowtab_create(rec, 2, &rec->pos)` is passed as six words in the original (a0 = rec, a1 = 2, a2 = `&rec->pos`, a3 unset, `&rec->pos` again at sp+0x10 and sp+0x14), so the frame is 0x28 against 0x20 | not run: the brief keeps the permuter for near-misses, and no permutation of a three-argument call makes the six-word call | matching needs extra arguments through a declaration that disagrees with the definition (refused 11-02, "extra arg via unprototyped decl"; xdeclcheck). The two `func_80031618` blocks' store orders (the rest of the 25 lines) are not worth chasing while the call cannot match |

## Skipped: an open branch changes the file

Checked with `git diff --name-only master...<branch>` for `swfix decomp lane3 lane4 lane6` at the start of the task.

| Unit | Function | Branch changing the file | Note |
| --- | --- | --- | --- |
| st03/forest_dialog_lead | `func_8010D3E4`, `func_8010D400` | lane6 (m7-macretry1: `func_8010D130`, `func_8010D268`, `func_8010D9A4`, `func_8010DAE8`) | |
| st09/stage_entry_and_linked_chaser | `Stg_obj_init_links` | lane6 (m7-d16macros1 macro sweep) | its census note is StgRec +0x36E (11-10: two byte fields plus the computed-pair macro, lane6's `stgrec.h` work) |
| st08/near_actors | `func_8010683C`, `Stg_init_inward_slide`, `func_80105C2C` | decomp (m7-retry25b, m7-decmerge3) | `func_80105C2C` is already MATCHING on decomp (`aa9cea180`): the census row is stale |
| st08/walkers_and_painter | `func_80107C70`, `func_8010A418` | decomp (D16 A2 pair macros, formlint sweep) | |
| st1d/gunner_and_patrol | `func_8010CDE4` | decomp (`57ef93771`, D16 A2 pair macros in `func_8010AD08`) | the scalez3b `child->pos = *(StgPos *)&rec->f180[i + 1];` try is left for when the file is free |

## Found work

- st02 `text.c`: `extern volatile u32 D_8010A5F8, D_8010A600, D_8010A610, D_8010A618` carry the comment "matching: volatile keeps the
  original reload and scheduling". That is `volatile` used only to steer the scheduler (compiler.md section 7, lane-rules), yet the
  MATCHING `func_801029F4`, `func_80102A68`, `Stg_start_sequence_c` and `Stg_start_sequence_d` depend on it. devicelint D3 only flags
  volatile locals, so it does not see these. Not touched here (outside the census rows).
