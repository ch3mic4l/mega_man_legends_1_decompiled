# m7-passnodes1: st1d `Stg_spawn_pass_nodes` (F241, 1,248 B)

Task m7-passnodes1 r1 (2026-12-05, decomp lane). The function stays FUNCTIONAL with its body unchanged; no demotion.
Every figure is `tools/diff.py Stg_spawn_pass_nodes --nonmatching` (linked) in an MJS job; scratch commits only, never on a branch.

## Row layout (study)

`StgSpawnRow` (`include/ovl/stgspawnpass.h`, 0x10 bytes) is already typed from proven readers, so no file-local type was added:

| Offset | Field | Width | This function | Other readers |
| --- | --- | --- | --- | --- |
| 0x00 | `head` | u32 | key test, `match`, retarget, `func_8003AC24(head)` into f30 | st09 `row->head`, st0e `row->head` |
| 0x04 | `key` | u32 | key test, `func_8003AC24(key)` into the tile node | st09/st0e/st13/st14/st1a `.key == node_key` |
| 0x08 | `dx` | s16 (read `lhu`) | f38.x | st09 `row->dx` |
| 0x0A | `dy` | s16 | not read | st09 `row->dy` |
| 0x0C | `dz` | s16 (read `lhu`) | f38.z | st09 `row->dz` |
| 0x0E | `kind[2]` | u8 | `kind[0]` f0C, `kind[1]` f0D | st09, st0e/st13/st14/st1a `kind[which]` |

Rows are walked as `&list[g]`, `&list[g + 2]` (pointer +0x20 per step in the asm, s1). The done flags are two spilled
byte slots (sp+0x38, sp+0x40), `match` a byte register (s7, `andi 0xFF`), the tile offset `cell * 12` is s2 (group 0
copies a1 from the key read, group 1 recomputes it).

## The failing delay slot

The only difference at BASE (5 lines, 1,252 vs 1,248 B, score 175): group 1's `beq a0,v1` (head == key). The original
has `li s3,1` (`i = 1`) in its delay slot and the label after it; our build leaves the slot empty and keeps
`li s3,1` at the label (4 bytes more). Group 0's `move s3,zero` does get its slot. Filling it from the target thread
needs s3 dead on the fall-through path (`lw 0x14(s5); bne ...` to the x increment at +0x194C); cc1's reorg evidently
treats s3 as live there in our insn stream, and none of the forms below changed that without moving other code.

## Forms (MJS jobs 261205-140321-864236, -141150-a77dd1, -141619-0e9c53, -144112-fc9945, -145703-77687d, -153149-e90591)

| Form | Change | Result |
| --- | --- | --- |
| v00 | BASE body | 5 lines, 1252/1248 B, score 175 |
| v01 | walking `row += 2` in the for header | 86 lines, 1272 B |
| v02 | `match` before `i` (both groups) | 15 lines, 1248 B, 730 |
| v03 | `u8` done flags | 10 lines, 685 |
| v04 | `for (i = g; ...)`, match first | 14 lines, 720 |
| v05 | `f03 = (i == g) ? 0 : 2` | 13 lines, 1252 B, 655 |
| v06 | `!done` | 5 lines, 175 (same code) |
| v10 | `i = 1` before group 1's `if` | 8 lines, 1248 B, 870 (li lands in the done test's slot) |
| v11 | both `i` before their `if`s | 71 lines |
| v12 | group 1 nested `if (done1 == 0) { i = 1; if (key test)` | 6 lines, 1252 B, 515 |
| v13 | v12 for both groups | 15 lines, 1256 B |
| **v14** | group 1 order `match; off; i = 1;` | **4 lines, 1248 B, 265**: the slot is filled, but with `xor` (stolen from the target) and `li s3,1` sits after `move s7` |
| v20 | group 1 `match; i; off` | 4 lines, 265 (as v14) |
| v21/v22 | group 1 `off; match; i` / `off; i; match` | 8 / 9 lines, 445 |
| v23/v24/v25 | v14 plus group 0 `moi` / `mio` / `omi` | 14 / 15 / 6 lines |
| v31 | group 1 key in a local | 10 lines, 555 |
| v32/v33 | nested done, `i` before / after the key test | 6 lines 1252 B / 4 lines 265 |
| v34/v35 | separate counter `j` for group 1 (`moj` / `jmo`) | 4 lines 265 / 5 lines 175 |
| v36/v40 | while / do-while loops | 4 lines 265 / 5 lines 175 |
| v45/v46 | swapped `==` operands (BASE / v14) | 10 / 9 lines |
| v47/v48 | `match` computed before / inside the done test | 37 / 31 lines |
| v50/v51 | group 0 nested with `i = 0` early (BASE / v14) | 14 / 13 lines |
| v53-v57 | group 0 orders `mio`, `omi`, `oim` (BASE), `oim`, `omi` (v14) | 16, 7, 10, 9, 6 lines |

## Permuter

- Portable search 261205-140616-efa685 (preparation 261205-134827-c171b5, start 300 / linked 175) failed after about a
  minute: `portable permuter: portable compiler output differs from preparation (.text and relocations)` (MJS gap,
  reported).
- Non-portable run 261205-141032-c7af73 (1,820 s, 8 cores): best 266 against 300. The one change: group 1's key test
  `(i = list[1].key) == Subcity_spawn_node_key`, a dead store into `i` (refused device, [M1]); not landed.

## Cause and lever

Cause: the empty delay slot of group 1's head test (reorg liveness of s3 on the fall-through path to the x increment).
v14 (4 lines, target size) fills the slot with the wrong insn. Lever left: a form that makes s3 dead to reorg at
+0x194C without moving the set-up, perhaps a different shape of the x loop or of the `cell > 0` test; or a permuter
run seeded from v14. The body also keeps two hand casts (`(u8 *)o + 0xD`, `(MATRIX *)((u8 *)o + 0x18)`), which a
MATCHING promotion would have to settle as well (f0D is `s8` against the callee's `u8 *`).
