# m7-exitshape241: F241 `Stg_spawn_pass_nodes`, the group-0 exit shape (2026-12-17)

Unit `st1d/key_door`, 1,248 B, FUNCTIONAL (+4 B), census class SCHED (`tail-census.md`, F241 row).
Earlier: [hardhand4](hard-m7-hardhand4.md#st1d-stg_spawn_pass_nodes-srcovlst1dkey_doorc-1248-b), [spawnpass1](hard-m7-spawnpass1.md#result),
[handround1](hard-m7-handround1.md) (`i = 1` before the compare, row-pointer forms; the lever named there, line 132),
permhard2 (6 seeds, no hit).

**Result: the lever is now tried. No form is byte-identical; the function stays FUNCTIONAL, body unchanged.**
Under TAILPLAN-Q2 (a) the F241 row can be final.

## The 4 B

The group-1 head compares `list[1].head` with the node key (`beq a0,v1`). The target puts the group's `i = 1`
(`li s3,1`, s3 = `i`) in that branch's delay slot; ours leaves the slot a `nop` and sets s3 at the join label after the
second compare (`list[1].key`). Reorg may only fill the slot with the set if s3 is dead on the fall-through, and with
group 0's loop ahead of it s3 is not.

## Forms tried (one attempt; each a full body, built and measured by `tools/diff.py` in MJS)

Measured as MJS jobs on scratch commits (never merged) of a worktree at this branch's BASE:
`261217-185307-99659b` (forms 0-12), `261217-190018-2a7102` (0-12, full listings), `261217-191153-001276` (0, 13-17).
"Slot" is the delay slot of the group-1 head compare in our build.

| Form | Shape | Size (B) | Lines | Score | Slot |
|---:|---|---:|---:|---:|---|
| 0 | BASE (the FUNCTIONAL body's shape) | 1252 | 30 | 300 | nop |
| 1 | every group-0 exit as `goto g1` (shared tail) | 1252 | 30 | 300 | nop |
| 2 | group-0 loop `for (;;)`, exit test last + `break` | 1256 | 35 | 810 | nop |
| 3 | group-0 loop `for (;;)`, exit test first + `break` | 1252 | 30 | 300 | nop |
| 4 | after group 0, `if (done1) continue;` | 1252 | 30 | 300 | nop |
| 5 | s3 consumer moved: `f03 = i` in group 0 (diagnostic) | 1232 | 41 | 1000 | nop |
| 6 | group 0's two iterations peeled, no loop (diagnostic) | 1448 | 154 | 7978 | **`li s3,1`** |
| 7 | group-0 `do { } while ((i += 2) < 4)` | 1252 | 30 | 300 | nop |
| 8 | `if (done1) continue;` inside group 0's arm | 1272 | 46 | 865 | nop |
| 9 | group-0 loop as label + backward `goto` | 1256 | 38 | 840 | nop |
| 10 | group 0 in if / else `goto g1b` | 1252 | 30 | 300 | nop |
| 11 | group 0 in `do { ... break; } while (0)` | 1252 | 48 | 408 | nop |
| 12 | group-0 loop `while (i < 4)` | 1252 | 30 | 300 | nop |
| 13 | group 0 BASE; group-1 loop `do { } while ((i += 2) < 4)` | 1252 | 30 | 300 | nop |
| 14 | group 0 BASE; group-1 loop `for (;;)` + `break` | 1256 | 34 | 805 | nop |
| 15 | group 0 BASE; group-1 guard as early `continue` | 1252 | 30 | 300 | nop |
| 16 | group 0 BASE; group-1 guard as `goto next` | 1252 | 30 | 300 | nop |
| 17 | the cell guard as `if (cell <= 0) continue;` | 1252 | 30 | 300 | nop |

Target: 1248 B. Forms 1, 3, 4, 7, 10, 12, 13, 15, 16, 17 compile to the BASE code (the front end normalizes the
exit); 2, 8, 9, 11, 14 change the loop rotation or add a block and get worse; 5 (no `f03` branch in group 0) is
smaller but differs elsewhere.

## What it shows

Only form 6, with no loop in group 0, fills the slot with `li s3,1`, at +200 B. So the slot is lost to s3's liveness
across group 0's loop back edge (its `i` survives the loop's exit into the group-1 head), not to the spelling of the
exit: every exit form that keeps the loop keeps s3 live, and the one that removes the loop is not the original code.
Not a FAKEMATCH candidate either (no marked device fills the slot without changing the loop). With the farm
permuter run (permhard2) and handround1 also empty, no lever is left: the row is final.
