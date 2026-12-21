# m7-cgen1g: codegen census retries with the farm permuter (swfix)

Lane 5, task m7-cgen1g r1, base `f4e28d193` (no master merge). Figures are `tools/diff.py FUNC --nonmatching` differing lines
(score), bytes built / expected, measured by address on a built tree. Rulings: `docs/lane-rules.md` (master's copy, through
"User 2026-11-10").

Result: 10 of the 11 census rows retried, 0 MATCHING gained. Four improved and stay FUNCTIONAL with their functests: main
`func_80047354` 9548 -> 2210 (3948 after the r2 overlap fix), main `Effect_draw_radial_lines` 3785 -> 136, st05 `func_801188C0` 1500 -> 755, st09 `func_80114A18` 210 -> 65.
Six unchanged. shl_0d `func_800D8D08` skipped: lane6 changes `src/ovl/shl_0d/segmented_beam.c`. None of the eleven is MATCHING on master
or on `farmhits decomp lane3 lane4 lane6`, and no family member of any of them is MATCHING (`tools/families.py --json`).

## Improved, still FUNCTIONAL

| Unit | Function | Before -> after | Form (ruling) | Farm permuter | What is left |
| --- | --- | --- | --- | --- | --- |
| st09/slam_and_throwables | `func_80114A18` | 3 (210) -> 3 (65), 836 / 836 | the own-position pointer (`mypos`) set between the two player copies instead of after `plpos` (11-02: independent statement order) | job bcx6pk70 (big-box, 8 cores, `--time 25m --deadline 1800`, ran 1500 s of the 1800 s deadline, 25 min wall), 172,178 iterations, base 70, best 70: ties only (the `mypos` set moved later, a duplicated `if (rot) break; else break;`), nothing applied | the target sets up `rec + 0x14` (`s1`) after `pl->pos` (`s4`) right before the first `func_80031198` call; the C still uses the StgFx view at +0x14 and `*(StgPos32 *)D_800B51CC`, so even a match would need typing first |
| st05/paprika_and_talkers | `func_801188C0` | 24 (1500) -> 12 (755), 796 / 784 | case 0: the `f46` read before the `f4E`/`f0E`/`f0F` stores; `D_800B526D` (Player_work +0xBD) written as `pl->fBD` (the same byte the function clears through `pl`); `rec->f0E++` in each arm, as the asm repeats it (11-02 order; duplicated arms) | job bdu4x5n2 (white-box, 8 cores, `--time 25m --deadline 1800`, 679 s in the queue, then 1500 s of the 1800 s deadline; 16:30 to 17:06 wall), 158,467 iterations, base 790, best 345: `rec->f44 >>= new_var` with `new_var = 2` (360, 490: the same on f48): a shift count in a named local where the asm shifts by the immediate, a named-constant device outside the 11-01/11-04 limits; not applied | the hit path's `rec->f48 >>= 2; rec->f44 >>= 2;` fold into `lhu`/`sll 16`/`sra 18` where the original keeps `lh`/`sra 2` (tried `(s32)` casts, `x = x >> 2`, `/ 4`: 535 but adds the `bgez` rounding, so not the same code); the f46 table read through `D_801318B8[(s8)rec->f0E]` gives the same code as the `PS1_P` form but the function is not near enough to change that line |
| main/effect_scale_radial | `Effect_draw_radial_lines` | 81 (3785) -> 45 (911) -> 23 (136), 928 / 928 | `u16 amplitude` (the asm spills it as a halfword, `sh`/`lhu` at sp+0x20: narrow local the asm shows); `vy` stored through a `(u16)` wrap; the packet words add the shifted high half first; then, from the permuter, `packet[0]` stored before `packet[1]` and `packet[6]` after `packet[4]` (11-01: independent store order is never a device), 911 -> 136 | job bf5npce2 (aramis-farm, 8 cores, `--time 25m --deadline 1800`, 363 s in the queue, then 1500 s of the 1800 s deadline; 17:07 to 17:38 wall), 59,950 iterations, base 650, best 20: the two store moves plus the `packet[0]` value computed into a temp before the `packet[1]` store (a carry temp across a store: refused 11-02); the store moves alone are applied | the spill slots of the arm pointer and amplitude are swapped (target: amplitude at sp+0x20, the arm pointer at sp+0x28); amplitude declared at function scope before or after `arms` ties (136), `arms` assigned after the gate call (483) or before the loop (473) is worse; an inline arms view (1815) and the arms pointer declared in the loop (1085, a loop-invariant recompute: refused 11-02) are worse or refused |
| main/effect_scale_radial | `func_80047354` | (9548) -> 39 (2210), 804 / 848; r2: 71 (3948), 868 / 848 | rewritten after `rec[0] \|= 2` in the asm's shape: the 0x20 arm makes its own `func_8002F9C4` call and the two child spawns (r1 copied the child position with one `StgPos` assignment, undefined when the records overlap; r2 copies it through a `u32 position[2]` with two `memcpy` calls, which costs a stack slot and a second lwl/lwr/swl/swr round per site); cases 4/5/6 store their own constants; the matrix as eight words with the diagonal then cleared; the velocity pair through `s16 *vel = (s16 *)(rec + 0x44)` | not run | gcc cross-jumps the identical tails of cases 4/5/6 and of the 0x80 arm into the default's `entry = 0`, which the original keeps apart (44 B short); the `rec[3]` reload is hoisted above the `rec[0]` store. A `goto` past the common call gives the same score |

## Unchanged

| Unit | Function | Figures | Forms tried | Why it stays FUNCTIONAL |
| --- | --- | --- | --- | --- |
| st17/group_06_scripts | `func_80106B70` | MATCH in the nonmatching build; FUNCTIONAL for typing | a `SceneRec *` for the scene reads (`f09`, `f10`) with the byte at +7 as `D_800C4C48[7]` (70 lines, 1518), or through a second `u8 *` to the same record (64 lines, 1285); only `((u8 *)sc)[7] = n` (a cast byte store, D14: refused) matches | the function writes scene byte +7, inside `SceneRec.f04` (s32, `include/scene.h`); an honest form needs a byte field there (found work: a decision on splitting f04) |
| st17/point_actors_shots | `func_801114E4` | 94 (3249), 676 / 668 | the rise/angle/radius order (5416, 5476), the `t`/`d` narrowing order and `t = d = ...` (3249, ties) | the target frame is 0x58 against 0x50, and it spills `t` at sp+0x18 where ours uses sp+0x20: the gap is a reload spill slot left by the original's register pressure, not a local, so no honest form adds it; same family as st19 `func_8010A924` (identical asm, 3249) and st0a `func_80110AC4`, st0b `func_801102A4` (all FUNCTIONAL) |
| st19/proximity_actor_shots | `func_8010A924` | 94 (3249), 676 / 668 | as `func_801114E4` (identical asm) | as above |
| st0a/shots_and_particles | `func_80110D60` | 110 (2340) | none beyond reading the asm against the ring form | the same reload-spill frame gap in the 764 B sibling family (st0b `func_80110540`, st17 `func_80111780`, st19 `func_8010ABC0`, all FUNCTIONAL) |
| st09/tile_triggers_and_shootables | `func_801196C0` | 180 (8777), 880 / 924 | the dead 8-byte copy of the tile position to sp+0x10 (`StgPos tile_pos = *PS1_P(StgPos, STAGE_IDX + off)`, block-local or function-local): 174 lines (7384) but 928 B and the copy is unused, an unread local only there to make a frame slot (not committed) | far from the asm (44 B short, many spill slots at sp+0x18..0x50); not a permuter candidate |
| support/support_screen | `func_801DA7DC` | 196 (11631), 856 / 892 | none: written in the PS1_ORDER / `sup_*` helper style shared by the four support FUNCTIONALs; a match needs a full rewrite (swfix15's best natural C was 129 lines) | out of this task's time box |

## Skipped

| Unit | Function | Why |
| --- | --- | --- |
| shl_0d/segmented_beam | `func_800D8D08` | lane6 changes `src/ovl/shl_0d/segmented_beam.c` (`git diff --name-only master...lane6`) |

## r2: overlap-safe child position (review P2)

The r1 form `*(StgPos *)(child + 0x38) = *(StgPos *)(rec + 0x38)` is undefined when the two records overlap partly, and the
functest gives children at `rec + 4` / `rec - 4`. The target loads both source words before it stores either
(0x80047550..0x8004756C, 0x80047598..0x800475B4). r2 copies through a separate eight-byte temporary at both sites, overlap
fixture cases unchanged. Measured: a typed `StgPos position` local copied in then out and the `u32 position[2]` + two `memcpy`
form both give 71 lines (3948), 868 / 848 B: the temporary lives at sp+0x18 (frame 0x28 -> 0x30) and each site gains a second
lwl/lwr then swl/swr round. The `memcpy` form is kept (the pre-r1 form, independent of the type's alignment).
