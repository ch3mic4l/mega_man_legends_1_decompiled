# m7-stperm7 r1: wider stage permuter pool

BASE: `9817b1f395c5aea99703b4d0a502fa7ef747e63b` (master merge on swfix).
The claim-only commit `325f4e8430` precedes the fresh measurements; all three
game files are identical to BASE. No game body, fixture, header or tier changed.

## Dispositions

All four rows are authorized exclusions under brief step 2, not new permuter
attempts. `hard-m7-ovlretry2.md:3,14-21` dates its sweep 2026-11-22, after the
2026-11-19 cutoff, and records 25-minute farm runs with `--where any`.
Body comparisons against that sweep's BASE `4de8a0433f` prove three bodies
identical after removing comments/whitespace. The fourth differs only by the
callee rename `func_8002D464` -> `Effect_take_sprite_primitive`, committed in
`19bf3a9474e1cb2a8c881c84369fa7a6b210c132` (2026-11-23); both name address
0x8002D464. Applying only that identifier mapping makes its body identical too.

| Row / function | Bytes | Fresh BASE figure | Previous farm best | Outcome / new class |
|---|---:|---|---|---|
| P158 st1a `St1a_choose_next_state` | 480 | 36 differing lines, score 445 | `smxykfp7`, score 160; best line count not recorded | EXCLUDED: same-body run since cutoff (`hard-m7-ovlretry2.md:40`); remains FUNCTIONAL, class C, 36 lines |
| P170 st1a `St1a_draw_packet_row` | 252 | 44 differing lines, 204 vs 252 B, score 3180 | `smwiuesg`, score 1935; best line count not recorded | EXCLUDED: rename-equivalent body run since cutoff (`hard-m7-ovlretry2.md:97`); remains FUNCTIONAL, class C, 44 lines |
| P171 st1a `Stg_place_owner_orbit_sprite` | 536 | 58 differing lines, 500 vs 536 B, score 3963 | `smygbv85`, score 2630; best line count not recorded | EXCLUDED: same-body run since cutoff (`hard-m7-ovlretry2.md:106`); remains FUNCTIONAL, class C with layout/bounds carry, 58 lines; start 60 -> 58 lines since ovlretry2 with an identical body (codegen moved by a declaration outside the body); a fresh run would start from a slightly different point |
| P188 st1e `Stg_scroll_sprite_list` | 512 | 62 differing lines, 524 vs 512 B, score 847 | `smxz4c70`, score 60; best line count not recorded | EXCLUDED: same-body run since cutoff (`hard-m7-ovlretry2.md:35`); remains FUNCTIONAL, class C with refused bounds form, 62 lines |

Measurements: `.venv/bin/python tools/diff.py FUNC --unit UNIT --nonmatching`,
using the linked ELF, after `make check` and `make expected`. Retained outputs
are `.team/m7-stperm7-r1-diff-*-base.txt` in the swfix checkout. Exit 1 is the
measured mismatch, not a passing match. Prior scores above are historical,
not new runs; their line counts cannot be inferred from the scores.

Counts: 4 measured rows / 1780 expected bytes; 0 new farm jobs; 0 measured
source trials; 4 authorized exclusions / 1780 B; 0 pending farm jobs;
0 promotions / 0 B; all 4 remain FUNCTIONAL. No candidate was applied.

## Claims

No other LIVE claim names the three assigned game files or this hard log.
Read-only `servbot ls` plus the running/parked task briefs was checked on
2026-11-27; none names an assigned file. Existing swfix mainperm1/stperm2
LIVE claims remain untouched. The stperm7 claim was committed LIVE before
this log, then released in the final task commit.

## Carried

- P158: bank-address scheduling and choice/weight register allocation remain
  unresolved (class C); prior score 160 is not a linked match. Next lever:
  a materially new plain-C starting form, rather than another same-body sweep.
- P170: packet setup and saved-register/frame schedule remain unresolved
  (class C); prior score 1935 is not a linked match. Next lever: an honest
  live aggregate and UV setup justified by the assembly.
- P171: frame/register schedule and table reads remain unresolved. In
  `hard-m7-swpromo3.md:69`, signed selector access to split extern columns
  leaves extents unresolved; this task proves no table bounds. Require
  owning-layout/bounds evidence before any promotion. The 2026-11-24
  scene-access trial in `hard-m7-ovlretry2.md:106` retained the original body.
- P188: the known zero-line form reads `list[-1]` when row is zero, refused
  bound-overrun (R3, 2026-11-19; `hard-m7-ovlpromo1.md:45`). Preserve the
  guard. A whole-object array view still needs a ruling; no FAKEMATCH via
  hand-written UB. No bounds proof or new ruling was produced here.

No edits to fnltriage2: the orchestrator can carry the four current figures
above into its census. Historical unresolved work remains open.
