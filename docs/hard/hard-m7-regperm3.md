# m7-regperm3 r1: farm permuter on decomp's register-only near-misses, and the Q35 trial for game_8002D004.c

Range base `454ee78f8` (no master merge). `.team/orch/setstudy1-report.md` (items 2 and 3) found no compiler setting for these
FUNCTIONAL functions. Each got one farm permuter run (`tools/permute_farm.py FUNC --cores 8 --time 25m --deadline 1800`,
`--where any`), one job at a time. None became MATCHING; every function keeps its functest. Figures are `tools/diff.py --nonmatching`
(differing lines / score).

| Function | Before | Permuter job, elapsed | Best | Why it stays |
| --- | --- | --- | --- | --- |
| `func_8001AEF0` (`game_80017618.c`, 1,024 B) | 26 / 270 (by name), 1,028 vs 1,024 B | `bng5v7tw`, 35:40 (619 s queue, 1,500 s search, chris-box) | permuter 110: `s->reverb` read once into a local used for the `!= reverbCur` test and the `reverbCur` store. In the file: 23 / 160 (by name), size equal | Not a match. The voice loop (one pointer walked at +4 of each slot) is still the main residue. |
| `func_8003AD14` (`game_80037534.c`, 1,068 B) | 64 / 1,072, 1,088 vs 1,068 B | `bor46yo5`, 25:17 (0 s queue, big-box) | permuter 695 only by deleting the `Stage_downtown_setup_request \|\| Stage_city_hall_setup_request` test (a behaviour change). The next ones: a `base \|\| i` guard (wrong), an inline helper for the byte read, the scratch address in an `int`, a `(j + 1) <= 16` bound. | No honest form among the top 12 outputs. |
| `func_80018BB8` (`game_80017618.c`, 1,624 B) | 171 / 2,460, 1,620 vs 1,624 B | `bpusy4ak`, 26:03 (42 s queue, chris-box) | permuter 1,260 only through invented guards (`if (Load_screen_ring_sincos[i].sin \|\| outer)`, `if (j \|\| q)`) around the OT link, a `do { } while (0)` around it, or a one-use `P_TAG *` for `&db->ot2` | All devices or behaviour changes. |
| `func_8002EE90` (`game_8002D004.c`, big stop) | 148 / 1,383 | `bqsh8iyf`, 25:15 (0 s queue, chris-box) | permuter 995 only by turning `Pool_player_in_use[0] &= ~mask` into a plain store (a behaviour change). The next ones: invented guards around `Pool_defer_classC0_free(rec)`, `b++; b--;`, `b = rec[2]` assigned inside a test | All devices or behaviour changes. |
| `func_8002D50C` (`game_8002D004.c`, 1,172 B) | 78 / 1,884 | `bpokjbul`: **failed** after 1 s on white-box (exit 1) | none | The farm toolchain has no `tools/extern_absolute.py` (below). |

## Q35 trial: `absolute_externs: [Effect_sprite_queue_count]` for `game_8002D004.c`

- With the yaml line alone nothing changes (func_8002D50C 78 / 1,884): `Effect_sprite_queue_count` is declared `extern s32 Effect_sprite_queue_count[];` in
  `include/stgmodel.h`, which already has no size, so maspsx already addresses it absolutely. The setstudy1 figure (75 / 1,298) needs the
  scalar form too.
- With the yaml line **and** the scalar extern (`extern s32 Effect_sprite_queue_count;`, every `Effect_sprite_queue_count[0]` in `game_8002D004.c` and
  `game_8002C794.c` written `Effect_sprite_queue_count`; it is a 4-byte `.bss` object and every use is element 0, `docs/hard/hard-m7-retry25a.md`):
  - func_8002D50C: 75 / 1,298 (1,176 vs 1,172 B). Not a match.
  - **`func_8002D464` and `func_8002D4B8` (FUNCTIONAL, 5 / 225 each) MATCH** with their current NON_MATCHING bodies: the count's load
    and store each get their own `lui`, the residue lane4b and retry25a could not reach.
  - func_8002D9A0: 7,712 → 6,922. Every MATCHING function of both files still MATCHES, and `make check` was green on that tree.
- The permuter run for func_8002D50C could not start: the package's `compile.sh` pipes cc1 through
  `.venv/bin/python tools/extern_absolute.py --symbol Effect_sprite_queue_count -- ...maspsx...`, and the farm's toolchain folder
  (`/farm/home/chris/mml`, its `tools/` holds only `decomp-permuter` and `maspsx`) has no `tools/extern_absolute.py`.
  `tools/permute_farm.py`'s `toolchain_manifest` does not list it either. So no file with `absolute_externs` can be permuted on the farm
  for now (`game.c` included).
- **Reverted** (the brief's rule: keep only if func_8002D50C MATCHES). The trial diff (113 lines, game-free) is kept outside git at
  `.team/m7-regperm3-q35-trial.patch` for a follow-up.
