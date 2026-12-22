# hard.md continued: m7-farmhits16

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-swfix15.md` does.)

## m7-farmhits16 (farmhits lane, r1): overlay `INCLUDE_ASM` of 576..740 B, hand conversion

Converted to MATCHING: st05 `func_80108BA4`, st1a `func_8010808C` (each with its `[sym]` naming pass). The functions below were tried by hand
(30 min box) and stay `INCLUDE_ASM`. Every figure is `tools/diff.py FUNC --unit U` on the built tree after a hand-written C body (the body was
reverted afterwards); "farm" is `tools/permute_farm.py FUNC --unit U --time 30m --where nfs` (8 cores).

| Function (unit) | Target B | Best hand attempt | Farm | Notes |
|---|---|---|---|---|
| `func_8012A984` (st1a/effects) | 608 | 604 B, score 1337 | 30 min, best 130, not 0 | register allocation / schedule |
| `func_80122448` (st1a/boss_and_shots) | 608 | 608 B, score 500 | job ph52q6er, 30 min, 204,499 iterations, best 235, not 0 | same size, register allocation only |
| `func_80106238` (st19/near_actors_and_gun_foes) | 616 | 620 B, score 1029 | job phdl7xw1: pending | 4 B over |
| `func_8010B29C` (st0d/near_actors_and_awards) | 620 | 576 B, score 9199 | job phj7rrh8: pending | 44 B short, structure differs |
| `func_8011EAFC` (st1a/boss_and_shots) | 624 | 592 B, score 3775 | job phngo07o: pending | 32 B short |
| `func_8012BF74` (st05/timed_trial) | 640 | 636 B, score 550 | job phrue4or: pending | 4 B short |
| `func_8010A924` (st19/proximity_actor_shots) | 668 | 676 B, score 3840 | pending (this task, `--where nfs`) | the target frame is 0x58 with `$fp` holding the rise, my body gets 0x48 and the angle/packet pointers in other registers; dt is the unextended `a2` (`mult a2,..`) with the `sh a2,0x18(sp)` before the sign extension |

Not tried (same shape as `func_8010A9EC` in `docs/hard/hard-m7-swfix15.md`, score 280): the 644 B family st10 `Stg_actor_shadow_step`, `func_80101E90`,
`func_801007CC`, st06 `Stg_actor_shadow_step`.

Skipped, not hard: `func_8010421C` (copies in 3 overlays: lane3's family), `func_80112AC8` and `func_80110C3C` (already C on lane3).

Pending: the five farm jobs marked pending above; none is a conversion until a figure of 0 is read and the body needs no device.
The farm runs of the previous task (`p02664je` func_8010162C, `p0ho9qvr` func_80102718) were lost: the run folders were deleted and the logs
show only `pfjob rc=124`, so no result exists for them.
