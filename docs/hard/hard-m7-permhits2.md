# m7-permhits2: sweep hits

BASE: `386fe6d38e82bcef95aff9272c918610c66213ee` (lane3, master merged).

| Function | Bytes | Sweep evidence | Honest comparison | Disposition |
| --- | ---: | --- | --- | --- |
| st14 `St14_step_walk_and_turn` | 1076 | permsweep-1130 seed 1, job `46unbfqp`, score 0; seed 2, job `46x4pswp`, score 0 | `.venv/bin/python tools/diff.py St14_step_walk_and_turn --unit st14/boss_and_lake_group --nonmatching`: 4 differing lines, score 20; expected and built size 1076 B | Refused under promotion [P5] incompatible-call / [M11]; stays FUNCTIONAL. |

Both output diffs replace both declarations of `func_8002FEA4`: seed 1
uses `unsigned int`, seed 2 uses `volatile unsigned int`, replacing `void`.
The real definition in `src/main/game_8002D004.c` returns no value. Seed 1
also assigns zero to `direction` before using it for the word clear at +0x48.
Neither seed supplies an admissible promotion, regardless of its zero score.
No candidate with the incompatible declaration was installed or compiled here.
The comparison above measured the unchanged FUNCTIONAL body with its real
prototype, through the linked overlay's relocation addresses. It is an
expected nonmatch (diff exit 1), not a failed acceptance check.

The seed directories are
`/home/chris/.cache/mml-tmp/permsweep-1130/work/ledger.tsv-9c7a01aa08/st14%3ASt14_step_walk_and_turn%231/a1/nonmatchings/St14_step_walk_and_turn/output-0-1`
and the same path with `%232` for seed 2. Only their diffs were inspected;
no generated assembly or game bytes are retained here.

The retained existing fixture passed:
`build/pc/pc_functest --only st14_St14_step_walk_and_turn`:
`pc-functest: PASS (8062 checks, 1 function(s))`.
This was the existing local executable, supplemental evidence only; the
task's final-tip sanitizer farm is recorded in its report. Production C,
prototypes, layouts and the fixture remain unchanged.
