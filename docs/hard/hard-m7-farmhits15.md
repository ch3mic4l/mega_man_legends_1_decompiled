# Hard functions from m7-farmhits15 (overlay asm, 400-800 B, by hand)

Source: overlay functions of 400-800 B still `INCLUDE_ASM` on master and every lane branch (2026-10-26), smallest first; swarms paused.
Each row: the best plain-C form (no scheduling device), its `tools/diff.py` figures (differing lines, score, size), what still differs.
All stay `INCLUDE_ASM`. Farm permuter runs: `tools/permute_farm.py --where nfs`, hit = score 0.

| func | unit | figures | reason |
|---|---|---|---|
| `func_8010A54C` / `func_8011CFE8` | st08/walkers_and_painter, st06/flyers_and_routes (twins) | 5 lines, score 50, 420 B equal; farm permuter oz3ovs2q best 30, no hit | only the `addu` operand order differs |
| `func_8010162C` | st0a/woods_scenes_and_hopper | 14 lines, score 100, 452 B equal; farm permuter p02664je PENDING (see report) | a `v0`/`v1` swap through the function; a goto-style form was dropped (device) |
| `func_80105F1C` | st08/near_actors | 4 lines, score 310, 416 B (target 420 B); farm permuter ozc1lmwe best 100, no hit | register choice and a missing 4 B the plain forms do not give |
| `func_8010973C` | st1a/near_actor_modes | 5 lines, score 230, 440 B (target 444 B); farm permuter ozgp2gzv (8 cores, 1500 s, 76,422 iterations) best 170, no hit | register/schedule differences not reached by plain C |
| `func_8010DB28` | st14/boss_and_lake_group | 22 lines, score 205, 416 B (target 420 B); farm permuter oyrj1clr best 150, no hit; a ternary form was no better | the target's schedule and 4 B of extra code need a device |
| `func_80102718` | st14/stage_objects | 775 (target 448 B) for the direct-read form; 900 at 448 B with `f2c`/`y` locals; farm permuter p0ho9qvr PENDING (see report) | the target keeps the sum in `a1` and computes `addiu a1,s0,0x38` after the `D_800B526D` load; plain C puts the sum in `a2` and hoists the address |
| `func_801005E4` | st1c/museum | (from farmhits14) farm permuter oa04zi00 best 170, no hit | stays logged in `docs/hard/hard-m7-farmhits14.md` |
