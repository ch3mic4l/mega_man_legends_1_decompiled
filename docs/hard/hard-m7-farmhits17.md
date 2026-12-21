# hard.md continued: m7-farmhits17

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-farmhits16.md` does.)

## m7-farmhits17 (farmhits lane, r1): overlay `INCLUDE_ASM` of 600..800 B, hand conversion

Converted to MATCHING: st08 `func_80106428`, st11 `func_80108DA4`, st14 `func_80110130`, st0b `func_80110EDC`,
st05 `func_80126160` (naming passes in `docs/naming.md`). The functions below were tried by hand (30 min box) and stay `INCLUDE_ASM`.
Every figure is `tools/diff.py FUNC --unit U` on the built tree after a hand-written C body (reverted afterwards); "farm" is
`tools/permute_farm.py FUNC --unit U --time 30m --where nfs` (8 cores), client kept attached until it exited.

### Step 1: the farmhits16 runs

| Function | Farm best (score, never 0) |
|---|---|
| `func_80106238` (st19) | 405 |
| `func_8010B29C` (st0d) | 6850 |
| `func_8011EAFC` (st1a) | 240 |
| `func_8012BF74` (st05) | 240 |
| `func_8010A924` (st19) | 2165 |

None is a conversion. The two farmhits15 runs (`func_8010162C`, `func_80102718`) both ran the full 1800 s and ended `done exit 0` (the
`rc=124` of `timeout` is normal): they were not killed. The results were lost because the `permute_farm.py` client was not attached when
the jobs finished (inferred). Rule used here: start the client with `nohup` and do not finish before collecting it.

### Functions tried this task

| Function (unit) | Target B | Best hand attempt | Farm | Notes |
|---|---|---|---|---|
| `func_80107264` (st04/gate_tour_actors) | 744 | 740 B, score 1964 | best 1075, not 0 | 4 B short: case 3 of the state switch has `lhu 0x348; nop; ori` (the `lhu` after the `sb` of `pl->f00`); mine fills the slot. Prologue saves s4 before s3; the `a1` base of `D_800A395A` (mine `a0`/`a2`); case 0 store/load order of `Camera_follow_blend_position..D_800A39D8` differs. 60 statement orders tried |
| `func_80103438` (st06/intro_cue_steps) | 728 | 744 B, score 895 | job pp6qpcs7 (dl360, 30 min, 79,219 iterations): best 615, not 0 | 16 B over |
| `func_80104624` (st0e/ruins_actors) | 724 | 720 B, score 980 | 30 min, best 755, not 0 | same shape in six overlays (st09 `func_8010CDEC`, st0e `func_80104624`, st13 `func_8010E83C`, st14 `func_8010AF40`, st1d `func_8010A570`, st1d `func_8010F180` with `f44 = 0x80`): one result for all six |
| `func_8011D82C` (st06) / `func_801220E8` (st05/stage_objects) | 660 | score 1145 | 30 min, not 0 | same code twice. The shared `and` mask, the `lb 0xd` placement, the flash constant order and its register |
| `func_80121ED4` (st1a) | 300 | 292 B, score 1528 | not run | 8 B short |
| `func_8011BDD8` (st1a) | 680 | score 3705 | not run | structure differs |
| `func_80111AB8` (st17) | 668 | score 325 | 30 min, not 0 | register allocation |
| `func_80118B1C` (st00) | 656 | score 160 (near) | not run | family of `func_80113D90` (st0a, farm best 80, not 0) and `func_80104F18` (st14): one fix would serve three |
| `func_80121968` (st1a) | 684 | score 3625 | not run | |
| `func_80121164` (st1a/boss_and_shots) | 692 | score 110 | 30 min, not 0 (one run for the three st1a/boss_and_shots rows) | |
| `func_80121C14` (st1a/boss_and_shots) | 704 | score 1245 | as above | |
| `func_8011CB80` (st1a/boss_and_shots) | 716 | 632 B, score 5772 (102 differing lines; re-measured in r2, the r1 figure was not kept) | as above | structure differs: the built body needs a 0x28 frame (extra saved `s3`) against the original's 0x20, and the branch layout of the last case differs |
| `func_80110AC4` (st0a) | 668 | 676 B, score 4371 | farm best 2215, not 0 | same 668 B family: `func_801114E4` (st17), `func_801102A4` (st0b), `func_8010A924` (st19, 2165 above); not tried separately |

Already logged hard on other branches, not re-attempted: the 716 B family (`func_8010B0A8`, `func_80108028`, `func_80107D4C`,
`func_80106964`). Skipped: `func_80105578` (goto-ridden), `func_801006A8` (identical copy already C in st01), `func_80107EF8` (three units),
`func_80115780` (two units), the 744 B families with a MATCHING twin in another overlay (st05 `func_80129E84` / st08 `func_8010F3DC`
with st06 `func_8011A2B4`; st00 `func_801098F0` with st09 `func_80111DC0`).
