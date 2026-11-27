# m7-sweep79 (decomp lane, r1): hard log

Range base `9fa2d644` (the merge of master). Addendum 1 (the sweep78 review) first: duplicate declarations removed (`cf738338`), `func_80107334`'s `s16 slot` and
`extra_rec` explained from the asm (`09db3e48`; the naming pass is `49a86181`, row in `docs/naming.md`).

## The walks (`tools/pc/swalk.sh N SEED 60000 1500`, 5 at a time under nice, seeds 5 to 8; stage 9 seeds 1 to 4)

| stages | seeds | result |
|---|---|---|
| 1-8, 10-13, 15-19, 21-25, 27, 28, 30 (25 stages, 100 walks) | 5-8 | **60,000 frames reached** in all |
| 29 (4 walks) | 5-8 | stopped at `st1d:func_8010B988` (356 B), converted; then `func_8003354C` (main, 76 B), converted; then `st1d:func_8010E384` (272 B), **not converted** |
| 9 (re-walk at the tip) | 1, 3 | stopped at `st09:func_80105870` (356 B) |
| 9 | 2, 4 | stopped at `st09:func_801088B0` (476 B) |

(All 27 stages minus 14, 20, 26 were walked: stage 9 only with seeds 1-4 as the task says, the other 26 with seeds 5-8; 25 of those 26 reach 60,000 frames.)

## Conversions

- `st1d:func_8010B988` (356 B, MATCHING, `13126f0a`): a stage 29 actor's set-up. The local permuter (25 min) found the saved pointer local (`p = &f1D8` set before the call, kept in a saved register as in the original);
  with `g` assigned before it the register order matches. formlint: the `(u8)` cast on the `fAC` argument NEEDED (commented). Naming pass `300a7508`.
- `main:func_8003354C` (76 B, MATCHING, `10eb87c1`): the short form of `func_80033500` (14 byte triples at +0x388 set to 0x20, flag 0x40). Its six overlay callers declared it `void (void)` and relied on a0 still
  holding the record; they pass it now (byte-identical). Naming pass `35a0a1ca`.

## Not converted (logged)

| function | size | best form | what differs / tried |
|---|---|---|---|
| `st1d:func_8010E384` | 272 B | 12 differing lines, size equal (score 145 after the permuter's tweaks; 840 for the plain form) | a colour fade step: the handler call through `D_80114E94[state]`, then, when byte +3 is 2, the three colour bytes at +0x64..+0x66 packed into `f15E`. The original loads the +0x66 byte twice before the packing, adds the one after it, stores `f15E`, reloads it (`or` with -0x8000), and compares the new +0x66 byte; every source order tried (post-increment inside the expression, r/g/b locals, increment before or after the store, a pointer local) merges the two `f15E` accesses or schedules the second load later. 40 min of the local permuter in all (20 + 20). Drafts: `/home/chris/MML1/.team/m7-sweep79-drafts/func_8010E384-near-match*.patch` (local). |
| `st09:func_80105870` | 356 B | 9 differing lines (sweep78) | the farm permuter (`permute_farm.py`, 8 cores, 40 min) **gave no result**: `farm ls` showed the job running (on white-box) a few minutes after the submit, but it had not ended when the tool's deadline (4200 s) cancelled it (cause not found: the job's own limit was 2400 s). The local permuter (sweep78: 30 min) is unchanged. Drafts: `/home/chris/MML1/.team/m7-sweep78-drafts/two-stops-near-matches.patch`. |
| `st09:func_801088B0` | 476 B | 4 differing lines (sweep78) | the same (that job ran on big-box): cancelled by the deadline, no result. |

None of the three was made FUNCTIONAL: a functest is 270 to 800 lines each (`src/pc/functest/st1d_Stg_tile_restore_tick.c` is 268 for a 184 B function), and this session had no time for them after the farm runs failed. They are the stops of stage 9 (seeds 1-4) and stage 29 (seeds 5-8); a task for them (FUNCTIONAL with functests, or a longer permuter run when the farm is free) is the next step.

## A trap hit on the way

After a near-match C form of a function (a different size) has been built, `git checkout` of the source does not make `make pc-game` right: the PC overlay table is built from `build/us/ovl/*.elf`, which was
still the near-match's (the function 4 bytes shorter, every later symbol 4 bytes down), and the run died with `pc_ps1_fn: R4: ... is not a function entry` for the next function. Run `make` (or `make check`) before
`make pc-game` after reverting.
