# Main map collision rows with shared typed records (m7-mapcoll1)

BASE `e9fadc2e8cd3bccddbecdb2036f7e4eb011d0bfe` is the Step 0 master merge on lane4. Claude Opus 5.5 worked on 2026-12-03, about
00:55–04:25 Pacific. The study wrote the shared records once (`include/mapcoll.h`), then retried the nine FUNCTIONAL rows from their
committed bodies. No row matched; four committed bodies moved closer or kept their distance with typed records.

## The shared records

`include/mapcoll.h` declares `MapCell` (12 B), `MapChain` (12 B), `MapBox` (16 B) and `MapPart` (8 B), each `PS1_LAYOUT`-checked.
Before it, `func_80048EA4`, `Map_ground_height`, `Map_probe_ceiling`, `Map_probe_trigger_part` and `Map_collide_move` each declared
local `Cell` / `Chain` / `Box` / `Part` copies, with the chain fields named differently. The header comment lists each field's readers.
It also holds `MapClipWork`, the 0x6C-byte scratchpad view of `Map_clip_diamond` and `Map_clip_octagon`. Before, it was declared
twice (`DiamondWork`, `OctagonWork`). `Map_ground_height` and `Map_probe_trigger_part` keep their local copies because they are
outside this task's claim; a later naming pass can switch them.

What the records do to the distance (by-name scratch figures, `tools/diff.py FUNC --nonmatching --by-name`):
- `Map_wall_probe` raw byte offsets → typed records: 120 → 82. This is the lever astrapass10 measured (82); it is now committed.
- `Map_trigger_lookup` raw → typed: 43 → 43 when the part type goes to `Map_part_slope_height` as `(u8)part->type` (the asm's
  `lbu`); passing `part->type` gives 44.
- `func_80048EA4`: a typed `MapBox *` cursor with a `MapChain` local gives 80 against the raw cursor's 64. The raw cursor stays
  and only the type names changed.
- `Contact_push_out`: typed box and part cursors 100 (also with a raw part cursor: 101) against the raw cursors' 77. It stays raw.

## Rows

Figures are differing lines from `tools/diff.py FUNC --nonmatching --by-name` in MJS scratch jobs (batches 261203-013143-790891,
261203-014648-cdb3e6, 261203-021122-160d6c). The committed tip measured linked (`--nonmatching`, lane job 261203-020924-684d34
at `8de53609c7`) is in the last column. The time is the wall time each row had in this task's three batches, not 25 minutes each
(each MJS round took 15–40 minutes of queueing and publishing).

| Row | Function | Before (by name) → best | Forms | Forms tried (differing lines) | Result |
|---|---|---|---:|---|---|
| F074 | `Map_collide_move` | 126 → 105 | 16 | Countdown entry 126; cell/tile at function scope 126; both 126; plus count declared before pass 121; skip, res or cnt at function scope 121 each; adjust block plain 131 (and on 121: 126); `tile` reused for the result 107; `cell` reused for dx 116; dy before dz 130; single return 109; dominant-axis test nested 105; nested and single return 107. | **Committed** at 105 (`7ecd9fe6ea`; the 107 form measured 109 linked at `8de53609c7`). fablepass7's 33-line experiment form was not in git (its variants are not in `hard-m7-fnlmain9-variants.md`), so this started again from the committed body. |
| F082 | `Map_trigger_lookup` | 43 → 43 | 7 | Typed records, full `part->type` 44; `(u8)part->type` 43; part pointer at its declaration 45; type local 44; cells as do-while 46; floor s32 43. | **Committed** the typed form (43, linked 45). The residue is still the box test's one-argument call (m7-lane6big8). |
| F079 | `Map_clip_octagon` | 138 → 129 | 7 | Negated `d` 136; low-word products 138; `f` s32 146; clamp then store 143; chained prologue assignments 131; chained + negated 129 (score 5965 → 7115); chained with s16 locals 140. | Not committed: the 129 form has a higher score. astrafar1's 69 form is not in the committed body either. |
| F078 | `Map_clip_diamond` | 87 → 83 | 7 | Reads inline in the prologue 83; reversed `d` 91; octagon's prologue 90; dx first 87 (and with inline reads 83); no px reload 87; s32 locals 93. | Not committed: 83 at 428 vs 448 B, the same as astrapass9's best; the adjustment arithmetic still differs. |
| F067 | `func_80048EA4` | 64 → 64 | 7 | Typed `MapBox *` cursor 80; typed cell with raw cursor 80; cells as do-while 80; u16 type 83; count before the test 81; `top - 1` written out 84; cell slot pointer 80. | Raw body kept (linked 66); shared type names only. |
| F070 | `Map_probe_ceiling` | 104 → 88 | 9 | Parts as do-while 90 (812 B); u32 type 102; cells as while 104; height in one expression 107; y1 first 105; do-while + u32 type 88 (score 3617 → 3949, 812 vs 764 B); count at top 90. | Not committed: the 88 form grows the function by 48 B and raises the score. |
| F071 | `Map_wall_probe` | 120 → 81 | 10 | Typed records 82; typed + do-while cells 84; continue form 82; count read early 81 (score 2787); field-first sums 103; u32 flip 82; mask local 86; no cell local 82; part pointer at declaration 85; point pointer 135. | **Committed** the typed form at 82 (score 2042; the 81 form scores 2787). |
| F076 | `Map_edge_move` | 57 → 57 | 8 | Probes declared first 57; reversed declarations 57; ternary probe 57; or-test 66; pos copy 67 (a device, measured only); probe_y declared first 57; reordered none test 59; nested none test 57. | Unchanged: the arg0/first-probe s1/s2 swap (m7-mainuntried3) does not respond to declaration order. |
| F084 | `Contact_push_out` | 77 → 77 | 9 | Typed records 100 (u16/u32/s32 type alike, skip mask, init declaration); typed box with raw part 101; `hit` reused for the result 92; `pass` reused 122; pass declared first 77. | Unchanged. |

## Notes for later passes

- The typed records help where the original walked the box list through one cursor and read every field off it (`Map_wall_probe`).
  They hurt where the original kept a second, offset part pointer (`q = part + 4` in `Contact_push_out`, and
  `func_80048EA4`'s chain re-use of `ent`). There the asm shows two pointer registers stepping by 8, so the raw form is closer.
- `Map_collide_move`: reusing `tile` for the result is the "one variable per register" sign fablepass7 described. The remaining
  difference is again in the call-saved registers of the box walk.
- The PC function tests could not build on lane4 at BASE: `make pc` stops in the closure step on `Thread_current_slot`
  (0x801F8300), which m7-namepass29 (`69f36c9d18`, in review) named without a PC definition. The functests of the edited bodies
  ran on master with this task's four code commits cherry-picked (scratch branch, MJS job named in the report).
