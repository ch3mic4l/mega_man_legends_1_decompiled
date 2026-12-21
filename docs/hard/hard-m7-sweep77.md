# m7-sweep77 (decomp lane, r1): hard log

Range base `0d4b84f4` (master merged through "Merge lane3 at 90eb8cd4"; `make check` byte-identical; conflicts in `docs/claims.md` and
`src/ovl/st12/near_actor_modes.c`, where master's family copy of `func_80102E44` and its copy of `func_80104470` replaced mine: both are the same bytes,
my duplicate definition of `func_80104470` removed). The forged-card sweep at **120,000 frames**: `tools/pc/ssweep.sh N 120000 1500` (5 jobs at a time,
nice, `SSWEEP_OUT` in the scratchpad), after `make pc`.

## The sweep at the tip

| stage | result | stop function (size, tier) | whose |
|---|---|---|---|
| 1-13, 15-19, 21-25, 27-30 | **120,000 frames reached** (exit 0, "pc_game: frames 120000 reached", all 6 presses went down) | | |
| 14, 20, 26 | not swept (coder3's family `st0e:Stg_row_spawn_walk`, the swarm's `st14:Stg_watch_init`, coder3's `st1a:func_80125840`: the stops of sweep76; master's merge brings the families, not re-swept here) | | |

No new stop: the 27 stages that reached 60,000 frames at sweep76 all reach 120,000 with no `pc_missing_func`, no hang and no crash. So there was nothing to
convert for step 2.
