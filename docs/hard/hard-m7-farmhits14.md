# Hard functions from m7-farmhits14 (overlay asm, 400-800 B, by hand)

Source: overlay functions of 400-800 B still `INCLUDE_ASM` on master and every lane branch (2026-10-25), smallest first; swarms paused.
Each row: the best plain-C form (no scheduling device), its `tools/diff.py` figures, what still differs. All stay `INCLUDE_ASM`.

| Function | Unit | Best plain form | What still differs |
|---|---|---|---|
| `func_8010DB28` | st14/boss_and_lake_group | not matched in the 30 min box | breadth over depth: left in asm, no figures kept |
| `func_8010A54C` / `func_8011CFE8` | st08/walkers_and_painter (a family) | not matched in the 30 min box | breadth over depth: left in asm, no figures kept |
| `func_80105F1C` | st08/near_actors | not matched in the 30 min box | breadth over depth: left in asm, no figures kept |
| `func_80122A24` | st1a/boss_and_shots | not matched in the 30 min box | breadth over depth: left in asm, no figures kept |
| `func_80100BA4` | st0d/boat_shop_scenes | farm permuter best 470 after a 15 min run | register/schedule differences not reached by plain C |
| `Stg_texture_sequence_pair7` (was `func_80103B84`) | st1e/sprite_scroll_textures | 120 plain; farm permuter 55 (114,662 iterations, 8 cores, 900 s) | the permuter's best needs a scheduling device |
| `func_801114D0` | st0a/shots_and_particles | 60 (one `lbu` position differs); farm permuter no gain in 600 s (76,548 iterations) | a single load position the plain forms do not move |
| `func_8010FCD4` | st19/sparks_and_particles | 3663 at 408 B (target 436 B); parked-constant variant 3793 at 424 B | the target keeps `s7` = 0 and `fp` = 0x1F5F across the loop; plain C needs parked constants, a device |
| `func_8011AA10` / `func_8012A5E0` / `func_8010FB38` | st06/flyers_and_routes (family of three) | 190 at 404 B (target 408 B) | the permuter reaches 0 only with `char res`, for which the asm shows no width evidence, so a device; for lane3 to rule on (family) |
| `func_8011137C` | st03/walkers | 3802 at 412 B, then 1422 at 416 B (target 424 B) | target frame 0x48 against 0x28: it needs an unused aggregate local, a device |
| `func_8010720C` | st19/near_actors_and_gun_foes | 975 at 428 B (target 440 B) after four variants; farm permuter job o9u1op7d (8 cores, 600 s, 78,247 iterations) best 640 | the target computes `(f360 & 7) * 10` twice (once for the `slot` `lbu`, once shared by the four `lwl`/`lwr` loads); gcc shares one multiply; draft kept outside the repo |
| `func_801005E4` | st1c/museum | 680 at 452 B (target 444 B); farm permuter job oa04zi00 (8 cores, 480 s, 79,488 iterations) best 170 | the target has `addiu s2, s0, 0x348` in the first `beqz` delay slot and `sh 0x4210` in the flags `beqz` delay slot; the permuter's 170 uses a ternary argument and a cancelling `do { } while (f02 * 0)`, devices, so not used |
