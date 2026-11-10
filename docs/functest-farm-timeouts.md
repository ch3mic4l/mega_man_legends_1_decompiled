# Function tests that time out on the farm (m7-fttimeout1, 2026-11-10)

## The finding
`st05_func_8010301C`'s functest does not hang. It crawls on crowded nodes. The test copies and compares the whole 2 MiB PS1 RAM
about 60 times per case (`one_case`: two copies and a compare for the C against the model, then one copy, one model run and one compare for each
of the 29 flawed models), over 28,506 cases: about 7 TB of memcpy/memcmp over a 6 MiB working set (`ps1ram`, `base`, `want`). That fits in a
big L3 cache and runs at cache speed (56-74 s). On a node where the L3 is small per core and 15-22 other jobs share it and the memory bus, it runs
from DRAM and takes 10-30 times as long, past the 1800 s per-function cap. The function and its C are not involved, and nothing in the test depends
on the host or on a neighbour (fixed seeds, the whole RAM image rebuilt per case).

## Figures
Probes (scratch folder on the farm, one copy or N copies of `pc_functest --only st05_func_8010301C`, cap 560 s, `/usr/bin/time`):

| Node | CPU, L3 | Load at start | Copies | Wall s | User s | Result |
|---|---|---|---|---|---|---|
| this host | Ryzen 9 5900XT, 64 MiB | idle | 1 | 63.9 | 63.9 | PASS 28,547 |
| big-box | Ryzen 9 7950X3D, 128 MiB | 2.6 | 1 | 55.7 | 50.8 | PASS |
| white-box | Ryzen 5 7600X3D, 96 MiB | 0.2 | 1 | 58.5 | 58.4 | PASS |
| white-box | same | 0.1 | 6 | 59.6-89.1 | = wall | PASS (all 6) |
| big-box | same | 2.3 | 8 | 366.9-372.0 | 361-368 | PASS (all 8) |
| dl360 | 2x Xeon E5-2690, 2x 20 MiB | 17.6 | 1 | >560 | 542 | cap (rc 124) |
| aramis-farm | Xeon E5-2660, 20 MiB | 15.6 | 1 | >560 | 560 | cap (rc 124) |
| chris-box | Ryzen 9 3900X, 4x 16 MiB | 23.1 | 1 | >560 | 558 | cap (rc 124) |
| big-box, sanitized | as above | 4.0 | 1 | 73.9 | 73.5 | PASS |
| dl360, sanitized | as above | 24.0 | 1 | >560 | 534 | cap (rc 124) |

User time equals wall time everywhere: CPU-bound, never blocked (no NFS or I/O wait; peak RSS 10 MiB plain, 80 MiB sanitized).
Eight copies at once slow big-box 6.6 times, six copies slow white-box at most 1.5 times: the test's speed follows how much L3 each copy
keeps, not the core's speed. The worst Ryzen lab figure (367 s, 8 copies) is still a fifth of the cap, which is why the rerun goes there.

The farm runs: gate102 (group abmrk7xt, 2026-11-09 22:41) ran the function in batch b029 (24 functions) on dl360 for 2240 s; dl360 held 11-17
one-core `mml-ft` jobs at once during it (`farm ls -a --json`, 44 overlapping jobs). gate83's and gate95's groups are past the farm's 2000-record
listing. The CI logs on this host (`~/.cache/mml-ci/*.logs`, 2026-11-03..10) hold 14 more of these timeouts: 5 of 328 plain runs and 9 of 299
sanitized runs (the sanitized cap is 1800 s too: `--cap-times` gives max(1800, 8 x 58 s)). One plain run (group 1ivsojne, 11-03) used no Xeon:
the crowded chris-box alone is enough. The farm-times files record this function at 58 s to 807 s from run to run, depending on where it landed.
`func_80038894` timed out in 8 plain and 9 sanitized runs, alongside st05 or alone: a different test (no whole-RAM copies), about 400-920 s on the
farm, the same crowded-node effect on a longer base time.

## What changed
`tools/pc/functest_farm.py`: a function that times out (exit 124) runs once more, alone in its own job, with `--avx2 --where nfs` (big-box,
white-box: the large-L3 Ryzen machines; never dl360, aramis-farm or chris-box), its own cap, and the rerun's result is its verdict. At most
`RETRY_TIMEOUTS_MAX` (4) functions, and only when `--deadline` has room for the rerun. A gate that lost 35-70 minutes to a rerun now loses
about two minutes. A real hang still fails, after a second cap. Tests: `tests/test_functest_farm.py` (the rerun passes on the Ryzen machines,
a second timeout still fails, too many timeouts are not rerun, a non-timeout failure is not rerun, no room before the deadline, a timeout on
the node reruns on the lab machines).

## Not done (proposals)
- The test itself could reach the same verdicts with far less traffic: compare each flawed model's image against the C's only where the
  models write (the C's whole image is already compared once against the unflawed model, which catches a stray byte). The brief forbids
  changing this test to make it faster; the orchestrator decides.
- No node change is proposed. The farm places one-core jobs on crowded nodes by design, and the rerun handles the rare tail.
