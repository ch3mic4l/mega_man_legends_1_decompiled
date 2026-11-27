# m7-sweep75 (decomp lane, r1): hard log

Range base `cf7c2945` (the merge of master `dcb79cfc`). The forged-card sweep of stages 1..30 at **60,000 frames** (the card, then Continue; `ssweep.sh` with `--frames 60000`, at most 8 jobs, at nice; the whole sweep takes about 30 s), then the stops in this lane.

## The sweep at `cf7c2945`

| stage | result | stop function (size, tier) | whose |
|---|---|---|---|
| 1-8, 10-13, 15-17, 19, 21-25, 27-30 | **60,000 frames reached** | | |
| 9 | `pc_missing_func` | `st09:func_8011A09C` (932 B, ASM) | mine (the family stop `func_80119A5C` of sweep74 is C on master) |
| 14 | `pc_missing_func` | `st0e:Stg_row_spawn_walk` (700 B, ASM, family copy) | coder3's family |
| 18 | `pc_ps1_fn: R4: 0x20001300 is not a function entry` | the forged card (`docs/hard/hard-m7-sweep72.md`) | not a bug |
| 20 | `pc_missing_func` | `st14:Stg_watch_init` (248 B, ASM here; C on the swarm's tip) | the swarm's |
| 26 | `pc_missing_func` | `st1a:func_80125840` (756 B, ASM, family) | coder3 |

## Stage 9, stop by stop (each followed by `make pc` and the stage again)

| function | bytes | tier |
|---|---|---|
| `func_8011A09C` | 932 | FUNCTIONAL: the same asm as `st13:func_80108B70` under masking of the relocations (`diff` of the normalised split is empty), so the same readable body with st09's tables `D_8011E7C4` / `D_8011E904`; the `stg_spawn_pass` functest runs it as its fifth unit (a model of the asm, 400 seeded cases and the literal scene). The swarm had given it up (`st09-text_801178B4.tried`; 93 lines differ at best, `docs/hard-ptrorder.md`). Hand mutants caught: class byte 0x2F -> 0x2E, the nibbles of the kind byte swapped, the z position from the tile's y |
| `func_801179AC` | 1,216 | FUNCTIONAL: the fourth copy of the stage watch (`st00:func_80111810`, `st13:func_80105088`, `st1d:func_801109A4`; the normalised asm is identical); the st00 functest runs it as a fourth unit (data 0x3B0C below st00's). Hand mutants caught: the player's x shifted by 8 instead of 9, the copy word of one pad class used for another, the box test `<=`, the wrong register stored to one copy word, the entry key test inverted |

Stage 9 now reaches 60,000 frames. The sweep finds no new stop beyond the five of the table; the stops left are not in this lane.
