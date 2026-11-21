# m7-sweep65 (decomp lane, r1): the forged-stage sweep's next overlay stops

Six functions MATCHING (no FUNCTIONAL, no new functest; the cap of six is reached): `st16:Stg_anim_start` (156 B, stage 22), `st1c:func_80102E3C` (276 B, stage 28), and four title draw set-up functions that share one recipe (below) but not one assembly: `st17:Stg_entry_setup` (stage 23) and `st1d:Stg_entry_setup` (stage 29) are identical after normalising overlay addresses (90 instructions each), `st18:Stg_entry_setup` (stage 24, 89 instructions) clears `D_800B55FE` where they set it, and `st0d:Stg_entry_setup` (stage 13, 91 instructions) also clears `D_800989FC`; 356..364 B each. The seventh stop of the list, `st13:Stg_entry_setup` (392 B), matched too but is over the cap: it is left `INCLUDE_ASM` (below).

- **`st16:Stg_anim_start`** starts an animation script (the `StgAnim` view of `stganim.h`): the script address from `D_80103E78[f03]` goes to `f1C` and `f20` (the chained store `a->f1C = a->f20 = ...`), then the first entry's duration to `fC`, the frame words to `f18` (the first step of `func_801030B4`, inlined by hand in the original) and the call of `func_801030B4`. The order that matches, found by the permuter (260 -> 0): read the entry (`c`), store `fC`, read the script's first entry (`d`), then store `fD = 0`; the plain order (the zero before the duration) gives 3 lines, and a pre-read duration local makes the compiler drop the second load.
- **`st1c:func_80102E3C`** is the object initialisation of the family of `st08:Stg_init_uptown_scene_object` (the `StgMove` view: zero stores, `rot2 = rot`, `pos2 = pos`, the `fix`/`fix2` chains). The only surprise: the chained fix stores in the order x, **z, y** (x, y, z gives 6 lines), as in `st08`. The repeated `0x64` zero store stays.
- **The title draw set-up recipe** (`func_8010009C` of sweep64 in `st15`, `st16`; here `st17`, `st18`, `st1d`, `st0d`; only the st17/st1d pair is identical asm, so they share a commit and st18 and st0d have one each, per the review): the form of `st15:Stg_entry_setup`, first try each. Differences: `st17` and `st1d` set `D_800B55FE` to 1 (the others clear it); `st0d` clears the scene word `D_800989FC` in place before the controller's next step (the tail of the other three is the call alone); `st0d` declares `D_800C356D` as a scalar. The six table symbols are the %hi names of the asm in order of appearance after the rectangle table (the lists: func_80022FD4's, the spawn list, the extra word, the records, the block index, the blocks); `/home/chris/MML1/.team/` has no tool for it, a ten-line script generated the four.
- **`st13:Stg_entry_setup` (392 B; not committed, over the cap)** is the same family with two changes: no `func_80022FD4` list, `func_8005DC10` takes the entry's word from `D_80115C64[D_800C1B61[0]]`, and the flag `D_800B55FE` is set to 1 for the entries below 10 and cleared (with `func_8001DCD0(0x642)`) from 10 on. It matched with the entry kept out of a local until the second half (`if (D_800C1B61[0] < 10)` and `off = D_800C1B61[0] * 8`; a local `entry` for the whole function costs 13 lines). The patch is `/tmp/claude-1000/-home-chris-MML1-decomp/2b158ff2-1ff0-44b7-aaa7-63ccdcae193e/scratchpad/st13-func_80100350.patch` (session scratchpad; the next round redoes it in ten minutes from this paragraph).

## Checks (base `06250403`)
See the report (`m7-sweep65-r1-report.md`); the sweep64 review's fixes are in `m7-sweep64-r2-report.md`.

## The sweep (`ssweep.sh N`, 20,000 frames, own log `build/pc/rt/s65N.log`; stages not re-run keep the stop of sweep64)

| stage | old stop (sweep64) | new stop |
|---|---|---|
| 13 | `st0d:Stg_entry_setup` (364 B) | none in 20,000 frames |
| 22 | `st16:Stg_anim_start` (156 B) | none |
| 23 | `st17:Stg_entry_setup` (360 B) | `st17:Stg_anim_palette_step` (500 B, `text_8010C36C.c`) |
| 24 | `st18:Stg_entry_setup` (356 B) | none |
| 28 | `st1c:func_80102E3C` (276 B) | none |
| 29 | `st1d:Stg_entry_setup` (360 B) | `st1d:Stg_anim_start` (156 B, `text_801108AC.c`) |

None of the two new stops is on the swarm list. Next, smallest first: `st1d:Stg_anim_start` (156), `st13:Stg_entry_setup` (392, patch ready), `st0b:Stg_entry_setup` (396), `st0e:Stg_entry_setup` (408), `st19:Stg_entry_setup` (436), `st0c:Stg_entry_setup` (464), `st04:Stg_entry_setup` (484), `st17:Stg_anim_palette_step` (500), `st08:Stg_entry_setup` (500), `st1b:func_80100818` (520), `st1a:Stg_entry_setup` (532), `st09:Stg_entry_setup` (604), `st14:func_801044F8`, `st02:func_80101CC0` (mml-coder5's file), `st10:Stg_entry_setup`.
