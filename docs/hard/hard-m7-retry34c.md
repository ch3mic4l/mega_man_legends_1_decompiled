# m7-retry34c: B5 / B6 / B4 lists, plain C only

Range base `5e494797b` (decomp, master merged first). What this retry measured: the "in place" figure of every row except
`func_80049C54` (not built), taken in the real build (`tools/diff.py`, wrapper removed); plain-C forms (at most 45 minutes each) only
on the rows whose "forms tried" cell lists figures without an **inherited** mark (`func_8004FF14`, `func_8012114C`, `func_80122DEC`,
`func_80108090`, `func_80118270`, `func_8012C1C0`, `func_80030D30`); one farm permuter job for a near-miss (`func_8012C1C0`). Rows marked
**inherited** were skipped or judged on earlier tasks' searches, named in the cell; those results were not re-measured here. Two
functions became MATCHING (`Moji_cmd_87_wait_color`, was `func_800545C8`, 204 B; `Title_menu_tabs_draw`, was `func_8001456C`,
1,364 B). No body was byte-identical as written, so there is no FAKEMATCH; one changed-body form is a FAKEMATCH candidate (ruling
pending; section below). The rows below stay FUNCTIONAL (figures: differing lines / score in place).

## Misses

| function | unit | in place | forms tried (figures) | why it stays |
|---|---|---|---|---|
| `func_80027678` | main | 2 lines | none plain gives it | the target builds the address 0x800D9BE4 with `lui`/`ori` (a fixed-address constant; the siblings `func_800238B4` / `func_80028DE0` mix relocated `lui`/`%lo` and `lui`/`ori` for the same symbol). Only a `memmap.h` constant gives `ori`, refused for this function by name (2026-11-04); `absolute_externs` gives `addiu`. Question in the report |
| `Moji_cmd_EC_swap_answers` | main | 3 lines | - | the body reads `*(u32 *)((u8 *)slot + 0xB8)`, one word over the two halfwords `hB8` / `hBA` of `MojiSlot` (cast word read: excluded class); needs a word-read device ruling or a record retype |
| `func_800598C8` | main | 22 lines (628 / 636 B) | - | the same +0xB8 word read |
| `func_80058F18` | main | 20 lines (988 / 996 B) | - | the same +0xB8 word read |
| `func_8004FF14` | main | 4 lines (score 70) | one-sum denominator 6 / 35 (order right, `dz` in `v0` not `a0`); 7 other expression forms 4-8 lines; inline products 8; five declaration orders of the one-sum form all 6; no `px` / `pz` temps 41-42 | register choice for the z difference |
| `func_80050C2C` | main | 10 lines | **inherited:** not retried; prior permuter `kxzfekyk` and the mainbig5 / mainretry3 / retry11a searches | `a0` / `a1` swapped in a loop; the body reads a raw `u8 *rec` by byte offsets (13 sites) and copies through a `Stg_quad` view, so even a match is not MATCHING without struct work |
| `func_80049C54` | main | not measured | **inherited:** not attempted; the cast-site count is from the source | 19 cast sites: struct work first |
| `Moji_start_slot_message` | main | 11 lines | **inherited:** no form measured this retry (`slot` stays `s32`: callers pass constants and words); earlier named-constant and device forms in mainnear1 / mainretry3 | `s2` / `s3` swapped between `slot` and the CSE'd constant 0x40000 |
| `func_8011B534` | st05 | 4 lines (score 215) | **inherited:** not retried; earlier searches farmperm4, remb1f, solsw3, remb6 | byte-offset reads (`+0x506`, `cycle_block + 4`): not MATCHING without struct work |
| `func_8012114C` | st05 | 5 lines (score 75) | odd arm `(cell_z - 0x40) + (step - 1)`, `cell_z - 0x41 + step`, `step + (cell_z - 0x41)` 16 / 275; `cell_z + step - 0x41` 7 / 230; `+= step - 1` 5 / 75; no `step` local 11 (460 / 456 B); `- 1 + step` 18 (size); `step` as 0/1 then `* 2 - 1` 5 / 75; `f18` stored before `f16` 14 / 500 (all measured this retry) | the target reloads `sub->dir` into `v1` and computes `cell_z - 0x41` early; **inherited:** the settings study (regperm2) and permuter `bfpz3pp1` (best 75) came first and were not repeated |
| `func_8012A16C` | st05 | 22 lines (score 340) | **inherited:** not retried | family x3 (st06 `func_8011A59C`, st08 `func_8010F6C4`), worked in families9/10/12, stageasm3-53 and three farm searches; register rotation of the cell / axis values; `+0xCC` views |
| `func_80122DEC` | st1a | 8 lines (score 40) | `r`/`g`/`b`/`n` locals, split or whole, 8 / 40; a `steps` local 8 / 40; operands swapped 25 / 130; a shared `part` local: from-product first 28 / 140, to-product first 12 / 80; `+=` / `/=` steps 23 / 120 | the third product's `mflo` goes to `t2` in the target (`t1` unused), `v0` here; >270k prior permuter iterations |
| `func_80108090` | st13 | 18 lines (score 95) | latch / flags / row declaration orders (4) and the latch assigned after the declarations: all 22 / 381 | `s1` / `s2` swapped between the row cursor and the latch (retry26c) |
| `func_80118270` | st1a | 9 lines (score 53) | no local, `rec->f08 = +1`, a late local, a `StgRec *` signature: all 9 / 53 | `s0` / `s1` swapped between `rec` and `owner`; the permuter's zero-score forms used devices (FAKEMATCH candidate below) |
| `func_8012C1C0` | st1a | 17 lines (score 405) | 16 forms: 16-24 lines; `cell` reused for z 18 / 150 (load order right); farm permuter `mix8j8vb` (8 cores, 1,500 s) best 130 | register choice; the permuter's best forms re-read the bytes through extra locals |
| `func_8010F6C4` | st08 | 22 lines (score 340) | **inherited:** not retried (families9/10/12, stageasm3-53, three farm searches) | the `func_8012A16C` family copy (same C, same asm) |
| `func_80030D30` | main | 15 lines (score 114) | `s16` result 15; `s16` distance 34 (size) | frame 0x38 against 0x40 (an unused 8 B slot; the only sibling, `func_8003EEC0`, is in another file, so the 11-07 ruling does not cover it; R1 does not apply) |

## FAKEMATCH candidates (ruling pending)

| function | unit | in place (FUNCTIONAL body) | changed-body form | device | evidence | state |
|---|---|---|---|---|---|---|
| `func_80118270` | st1a | 9 lines (score 53), 108 / 108 B (this retry) | the FUNCTIONAL body with the owner call wrapped in an empty `do { } while (0)` | `reload-block` (a `do { } while (0)` boundary) | **inherited:** a prior permuter zero, farm `v53mks7i` (j334, m7-swfixst1a, `docs/hard/hard-m7-swfixst1a.md:13`), not re-linked or re-measured here; no linked match on record | FAKEMATCH candidate (ruling pending): the body changes, so it waits on the user's R1 ruling on changed-body FAKEMATCHes; stays FUNCTIONAL |
