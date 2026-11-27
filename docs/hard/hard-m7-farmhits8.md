# m7-farmhits8 (r1): where permuter jobs can run, then the two st00 runs

(Continues `docs/hard/hard-m7-farmhits7.md`.) Range base: the merge of master, `2e60f371`.

## Addendum 1 (farmhits7 review P2), `80a86c48`
`permute_farm.py` started the `--deadline` clock at the first poll that saw the job running; the first `farm wait` can block 300 s, so `--deadline 60` gave about 360 s, and with
unreadable records a running job kept the 6 h queue limit. Now the remaining budget comes from the record's `started` (capped by the time since the submit, so a clock that differs from the farm's
cannot grant more), a poll while the job is not yet seen running lasts at most `--deadline` s, a job that has ended already gets no deadline, and records unreadable for `--deadline` s end the run (exit 2).
Tests with a fake clock (`tests/test_permute_farm.py`): the job started before its first observed running record; the cancel is asserted against the real elapsed run time.

## 1a. Is `--avx2` needed? No
- The compilers (`bin/gcc-*/cc1`) are static i386 ELF files; no AVX instruction in any of them. The permuter's Python packages (RapidFuzz, Levenshtein) pick their code at run time.
  `--avx2` was added with the first version of the tool for speed, not for a need. `permfarm.sh` (local, uncommitted) never passed it (only a comment names AVX2): nothing to drop there.
- Dropped from `tools/permute_farm.py` (opt-in `--avx2`; `--machine NAME` forces one machine for a measurement).
- One run of the same search (`st00:func_8010C35C`, 4 cores, 240 s, `farm run --node`, same package), iterations in 240 s:

| machine | iterations | per minute | best score |
|---|---|---|---|
| big-box (Ryzen 9 7950X3D) | 9,969 | 2,490 | 60 |
| chris-box (Ryzen 9 3900X, node) | 6,361 | 1,590 | 60 |
| dl360 (2x Xeon E5-2690, no AVX2) | 4,921 | 1,230 | 60 |
| aramis-farm (2x Xeon E5-2660, no AVX2) | 4,727 | 1,180 | 60 |

  So a non-AVX2 machine searches at about half of big-box's speed (the other lanes' jobs share every machine, so these are not clean figures), and the result does not depend on the machine. A queue that
  is hours long at big-box/white-box is worth the slower start.

## 1b. A permuter run on chris-box
`--where any` (the default now) puts the run folder in both copies of the farm folder and the toolchain folder once in the node's copy (`~/farm-mirror/chris/mml`: the container's folder
without `runs/`, `pkg/`, `ledger/`; checked again at every run by the sha1 list of the files that decide a score, refreshed only when it differs); the answer is read from the side where
the job ran. `--where nfs` = lab machines only (what `permfarm.sh` submits), `--where local` = the node only. A real run: job `n8zq0wdu`, `--where local`, ran on chris-box (`node=chris-box`), result read back.
Tests (fake node in `tests/test_permute_farm.py`): toolchain and package staged, no `runs/` or game bytes copied, copied once and again after drift, result read from either side, node unusable
(`any` goes on with `nfs`, `local` fails), node cleanup failure is exit 2.

## 2. The two st00 runs (30 min, 4 cores, `--where any`)
| function | job | machine | iterations | best | result |
|---|---|---|---|---|---|
| `st00:func_8010C35C` | `n8zxodw1` | big-box | 99,612 | 60 | no hit (farmperm4: 60; this makes 4 searches of 4 to 35 min, same score) |
| `st00:Stg_bounce_update` | `n8zy1uew` | white-box | 134,479 | 110 | no hit (farmperm4 best 70) |

Both stay FUNCTIONAL. Other overlay FUNCTIONALs: `diff.py --nonmatching` shows the rest at 100 differing lines or the cases of the table in `docs/hard/hard-m7-farmhits7.md`; none new.
