# m7-farmhits7 (r1): why `permute_farm.py` runs missed their deadline, then overlay FUNCTIONALs

(Continues `docs/hard.md`; the earlier rows are in `docs/hard/hard-m7-farmhits6.md`.) Range base: the merge of master, `1612da53`.

## `permute_farm.py`: runs that "had not ended at the deadline" (m7-sweep79, `st09:func_80105870`)
**Cause (found in the farm's own records, `farm ls -a --json`):** the tool's `--deadline` (default `--time` + 30 min) counted from the *submit*, and the farm's queue
wait counted against it. The account's 32 cores are shared by every lane, so an 8-core job often waits for a node. Records of earlier runs, all with the same signature:

| job | queued before it started | ran | cancelled at | note |
|---|---|---|---|---|
| `muk5n73i` (big-box, 40 min search) | 2137 s | 2062 s | submit + 4199 s (= the 4200 s deadline) | job limit 45m, search 2400 s: 340 s of search left |
| `muk5n8ga` (white-box, 40 min search) | 2364 s | 1835 s | submit + 4199 s | same |
| `mtfodt60` (white-box, 15 min search) | 1883 s | 817 s | submit + 2700 s | |
| `mv26371d` (white-box) | 3360 s | 840 s | | |

Every job that was allowed to run ended within a second of its `--time` (`mxqadwz6`, `mwokvvsw`, `muss5dl2`: 1200 s / 2400 s), so the permuter's own `timeout` is right. Nothing ran past its budget: the tool gave up on a job
that had not yet had its budget (what `farm ls` showed the lane a few minutes after the submit is not in the records; the records above are).

**Fix (`faf747be`):** queue time is not run time. While the job is queued only `--queue-wait` applies (default 6 h; then the job is cancelled, exit 2); the tool reads the farm's
record after each 300 s `farm wait` timeout and, when the job is running, starts the `--deadline` clock (default `--time` + 30 min: a safety net for a job that does not
end; the permuter's `timeout` ends the search at `--time` and the job returns its best form). It says once, on stderr, when the job starts and how long it queued. Tests with a fake queue
(`tests/test_permute_farm.py`: queue longer than the deadline still returns the result; the deadline from the start still cancels; the queue limit cancels and removes the run folder).

**Still true on 2026-10-24 19:00:** the queue is the real cost. With 49 jobs queued (the function tests' one-core jobs of several lanes, 150-minute stage 9 runs), two 8-core jobs of this task
had not started after 2 hours (`--avx2` excludes dl360 and aramis-farm; `--where nfs` excludes chris-box). Use fewer cores (`--cores 4`) when the farm is full, or queue a run before a long job of your own.

## Overlay FUNCTIONALs by distance (`tools/diff.py FUNC --unit U --nonmatching`)
Not st09 or st1d (lanes 2 and 3). Family copies share the figure; each is listed once.

| function | gap | state |
|---|---|---|
| `st03:func_80100524` | 5 lines (score 50) | **MATCHING** (`3156cb7f`), named `Stg_entry_setup` (`[sym]`). No permuter: the rectangle table addressed as the constant of `stgrect.h` (the finding of m7-sweep69 for the family, `docs/hard-ptrorder.md`) was all that was missing; the old attempt's "operand order" gap was that. `st00:Stg_entry_setup` was already MATCHING that way (swfix16). |
| `st03:St03_step_idle` | 1 line, 32 vs 28 B | not takeable: shares its first `nop` with `func_8010D400` (`docs/hard-ptrorder.md`: a splat change) |
| `st05:Stg_anim_palette_step` | 11 lines (500 vs 496 B) | the `a1` / `a2` swap of `docs/hard.md`; dwaudit2 and swfix14 tried; unchanged |
| `support:Support_draw_frame` | 8 lines, score 250 | swfix13/15/18 logged it; unchanged |
| `st13:St13_dispatch_player_area_trigger` | 10 lines, 96 B | farmhits5: the hit needs an unset-local test; stays |
| `st05:func_8010A9EC` | 6 lines, score 280 | farmperm4 / swfix15: 20 min farm runs, no hit; unchanged |
| `st05:func_8011B534`, `func_8011B0B4` | 27 / 24 lines | farmperm4: best 265 / 460 after two 20-25 min runs; unchanged |
| `st00:func_8010C35C` | 4 lines (score 400), farm best 60 | farmperm4; **a 30 min farm run was queued for this task** (below) |
| `st00:Stg_bounce_update` = `st14:Stg_bounce_update` = `st1a:Stg_bounce_update` (= `st09:Stg_bounce_update`, `st1d:Stg_bounce_update`) | 14 lines, 764 vs 776 B | farmperm4 best 70; **a 30 min farm run was queued** (below) |
| `st1a:func_8012C1C0`, `st00:func_80112568`, `func_8010D400`, the 129-line / 185-line / 100-line families (`func_80111810`, `func_8010C968`, `func_8010D448` ...) | 17 to 200 lines | too far for a permuter; swfix / sweep rows hold them |

## The two farm runs of this task
`st00:Stg_bounce_update` (job `n2e6a99q`) and `st00:func_8010C35C` (job `n2e5mu0x`), 30 min, 8 cores, `--where nfs`, submitted together with the fixed tool: **neither started**.
They waited in the queue for about 2 hours (46 to 49 jobs queued, no free 8-core slot on an NFS node with AVX2) and were cancelled while queued (Ctrl-C of the tool: the run folders removed, the
farm's records say `cancelled while queued`). No search was run, so the two functions' figures are the ones in the table above, unchanged. A task for them: `--cores 4` or a quiet farm, 30 min each
(the permuter's best for `func_8010324C` is score 70 from farmperm4, for `func_8010C35C` 60).
