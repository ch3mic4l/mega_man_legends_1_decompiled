# m7-cgen1e r1: codegen census retries (farmhits)

Twelve FUNCTIONAL functions from the census (`.team/orch/functriage1.tsv`, blocker class codegen / codegen:ptrorder), retried
against the 2026-11-01 to 2026-11-10 rulings. Figures are `tools/diff.py --nonmatching` (differing lines / score; by name when the
form was measured in a scratch copy).

## Result per function

| function | file | before | now | result |
|---|---|---|---|---|
| logo `Logo_scene_fade` | `src/logo/main_80011A64.c` | 0 lines with a refused carry temp (FUNCTIONAL) | MATCH | **MATCHING**: case 1 is `Logo_fade_level = 0x80; Logo_fade_hold = 0; Logo_scene_step++;`, independent stores in any order (11-01). The `+= 1` spelling of the same statement is 8 to 14 lines in every store order; `++` after the two stores matches. |
| st05 `func_80121770` (+ st06 `func_8011CEB4`, st08 `func_8010A418`, 308 B family) | `src/ovl/st05/stage_objects.c` | 3 / 110, 312 / 308 B | unchanged | FUNCTIONAL. The only difference is our store of the probe's fourth halfword: with an `StgPos probe` whose `w` is never written the function matches (the remaining two lines of the scratch diff are jump addresses). The callee `func_8004920C` copies all 8 bytes to scratchpad 0xC0 and never reads 0xC6, but by the existing practice (`func_8002196C`, `func_8002466C`, st0b `func_80115780`) an unset pad that the asm passes on is an unset-local read, so the form is not committed. Question for the user (report). |
| st1a `func_80122FA0` (twin `func_80122DEC`, 436 B) | `src/ovl/st1a/boss_and_shots.c` | 8 / 40 | unchanged (8 / 40) | FUNCTIONAL. The asm puts each `from * step` product in `t2`: one local reused for the four products (`part`, 11-02 reuse ruling) gives `t2`, but the products' order flips (28 / 140); computing `to * left` first in its own statement gets the order and loses `t2` (23 / 120). |
| st1a `func_8012C1C0` (104 B) | `src/ovl/st1a/terminal_messages.c` | 15 / 395 | unchanged | FUNCTIONAL. 15 forms this round (cell locals, a return-value local, reversed compares, unsigned temps, shift spellings): best 15 / 395 again. The asm loads the player halfword before the box byte and gives the byte `a0`; no ruling of 11-01..11-10 reaches it. No permuter run: four earlier runs reached 120 only with a dishonest form. |
| main `func_8003450C` (416 B) | `src/main/game_8003450C.c` | 51 / 2893 | unchanged | FUNCTIONAL, and not a codegen blocker: the asm calls `func_800346AC` with two arguments and the callee reads stale stack slots of that call. The 11-01 fewer-arguments ruling needs a callee that never reads the missing parameter, and this one does. |
| main `func_80061C50` (444 B) | `src/main/game_8005ECE0.c` | 96 / 5235 | unchanged | FUNCTIONAL. The ptrorder shape of `docs/hard-ptrorder.md` (one packet register advanced by 0x28, constants held in registers, `s0` saved in a leaf); no new ruling applies (the uv/clut halves are separate halfword stores, not a pair). Not a near miss: no permuter. |

Skipped, because lane6 has open commits on the file (`git diff --name-only master...lane6`): st19 `func_80110630`
(`sparks_and_particles.c`), st0c `func_801083C4` (`turning_and_leashed_actors.c`), st10 `func_801080E8` (`npcs_and_shooters.c`), st11 `func_80106D00`
(`npcs_and_shooters.c`), st09 `Stg_obj_init_links` (`text.c`).

## Farm permuter

| job | function | seed | settings | elapsed | best |
|---|---|---|---|---|---|
| `bclnv7rx` | st1a `func_80122FA0` | the `part`-reuse form (28 / 140) | `--where nfs --time 25m --cores 8 --deadline 1800` | 1500 s on big-box (rc 124, the time limit; 1522 s for the client), 183,254 iterations | 115, worse than the committed form's 40. Its best diff against the seed: `step = fade->to.z * left;` and `b = (step + part) / fade->steps;` in place of `b = ((fade->to.z * left) + part) / fade->steps;`. That reuses `step` while the w channel still reads it, so it is not equivalent either. |
