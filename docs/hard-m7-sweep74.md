# m7-sweep74 (decomp lane, r1): hard log

Range base `3b65ccb7`. A fresh sweep of the 30 forged-card stages (`ssweep.sh N`, 20,000 frames, at most 8 jobs), then the stops easiest first. `tools/permute_farm.py` is not on this base: `build/permute_farm.py` from `ebf2973a`.

## The sweep at `3b65ccb7`

| stage | result | stop function (size, tier) | whose |
|---|---|---|---|
| 1-8, 10-13, 15-17, 19, 21-25, 27, 28, 30 | **20,000 frames reached** | | |
| 9 | `pc_missing_func` | `st09:func_80119A5C` (756 B, ASM, family) | coder3 |
| 14 | `pc_missing_func` | `st0e:func_8010C968` (700 B, ASM, a copy of `st13:func_80108090` / `st14:func_80104058`) | coder3's family |
| 18 | `pc_ps1_fn: R4: 0x20001300 is not a function entry` | the forged card, not a PC bug (`docs/hard-m7-sweep72.md`) | |
| 20 | `pc_missing_func` | `st14:func_801011D4` (248 B, ASM here) | the swarm: `queue/*.st14-text_801011D4.patch` is queued; not touched |
| 26 | `pc_missing_func` | `st1a:func_80125840` (756 B, ASM, family) | coder3 |
| 29 | `pc_missing_func` | `st1d:func_8011174C` (228 B, ASM) | mine (below) |

## Stage 29 (`st1d`), stop by stop

Every stop was the next INCLUDE_ASM function the stage reaches; each commit was followed by `make pc` and `ssweep.sh 29`.

| function | bytes | tier | note |
|---|---|---|---|
| `func_8011174C` | 228 | MATCHING | the object step (f03 = 1 frees it, else the `D_80115000` handler and the colour word from the heading); `((StgRec *)obj)` casts as `func_80111300` does (a `StgRec *` alias local gave 244 B); `(u16)D_800B5206[0]` in the range test (the plain form differs in 1 line) |
| `func_80111D78` | 1,248 | FUNCTIONAL | the object-step spawn pass (class 0x35, two row groups with a retarget of the tile node). Functest `src/pc/functest/st1d_func_80111D78.c`: an asm model, 400 seeded scenes, a literal scene, 17 model-only controls (each differs on >= 3 cases), 25 hand mutants (all caught). Match attempt: the loop over the two groups gives 912 B (expected 1,248, 248 differing lines); the two groups written as one macro twice gives 1,196 B, 174 differing lines: the registers and the stack slots of the tile-window walk differ. The farm permuter (12 cores, 25 min, on the macro form) came back with no result (the job's deadline passed in the farm's queue). |
| `func_80111830` | 176 | MATCHING | the first tick of the object (state 7, data pointer, scenario flag 0x66-0x68 by entry point) |
| `func_801108AC` | 248 | MATCHING | the stage object's set-up; the word +0x18 is stored after the `D_80114F30` load (a `start` local); the `switch` calls `func_8001DCD0` in each case (the shared-`goto` forms give 240 B: the compiler merges cases 9 and 14) |
| `func_801109A4` | 1,216 | FUNCTIONAL | the third copy of the stage watch (`st00:func_80111810`, `st13:func_80105088`; identical asm under masking: 304 instructions compared). The st00 functest runs it as a third unit (`run_unit(..., 0x7E14)`, 138 checks); three hand mutants of the st1d body (`<` -> `<=` in the box test, the `0xFF` test, the list step 12 -> 13) are caught. |
| `func_80112870` (now `Stg_anim_palette_step`) | 500 | MATCHING | the st1d copy of the family (the st08 C, with the table `D_801154D8`) |
| `func_801118E0` | 528 | MATCHING | the stage object's idle tick; `f0E` is read as a signed byte (`s8`), the second read into the `cnt` local (formlint: `s8 -> s32` 17 lines) |
| `func_80111AF0` | 184 | FUNCTIONAL | the tick of a tile-spawned object (class 0x35). One differing line (`addu at,v0,at` against `addu at,at,v0`: the operand order of the tile node address `D_8015C008 + 12 * cell`); tried: `IDX_TILE_NODE(off)`, `off + D_8015C008`, `&D_8015C008[off]`, a `u32 *` index `* 3`, the offset in a local, the cell read first; the farm permuter (8 cores, 8 min, 61,582 iterations) found nothing better than the start. Functest `src/pc/functest/st1d_func_80111AF0.c`: an asm model, 400 seeded cases, literal rows (fires, counts, wraps, the sound), the sound stub's calls compared, 11 model-only controls, 15 hand mutants (all caught; the ones on the sound call needed the stub's record). |

Stage 29 after `func_80111AF0`: **20,000 frames reached**. The stage's stops were all in the one file `text_801108AC.c`.

## After the stage 29 work

| stage | stop | whose |
|---|---|---|
| 9 | `st09:func_80119A5C` (756 B, family) | coder3 |
| 14 | `st0e:func_8010C968` (700 B, family copy of `st13:func_80108090`, `st14:func_80104058`) | coder3 |
| 18 | the forged-card abort | `docs/hard-m7-sweep72.md` |
| 20 | `st14:func_801011D4` (248 B) | the swarm (`queue/*.st14-text_801011D4.patch`) |
| 26 | `st1a:func_80125840` (756 B, family) | coder3 |

Naming pass: `func_80112870` became `Stg_anim_palette_step` (the family's name, row in `docs/naming.md`); the other st1d functions keep `func_` names (the stage object is not named; rows in `docs/naming.md`), their parameters are `obj`.
