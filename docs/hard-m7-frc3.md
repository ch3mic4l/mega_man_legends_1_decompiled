# m7-frc3 r1: frame forms and bounded farm searches

Seven FUNCTIONAL functions were searched; none reached score zero. The six
pre-reboot code commits are retained. No function or fixture was promoted or
removed, and `config/compilers.yaml` was not changed.

The frame study's narrow test-and-store finding was checked first. Existing
signed narrow types are retained where the assembly shows them. Added unused
slots cite one same-file sibling covering their complete offset range, under
the 2026-11-07 rule. No unexplained slot was added to `func_80051F08`.

## Search results

Every completed search used 8 cores, 1,500 search seconds, deadline 1,800 seconds,
and the default `--where any`. Searches were sequential. Scores below are the
permuter's scores, not linked differing-line counts. The original three farm
job IDs were lost across the reboot; their durable run-folder identifiers and
`job.txt` records were recovered. Do not mistake those tokens for farm job IDs.

| Function | Retained frame form | Search identifier | Search time / client elapsed | Base to best score | Disposition |
|---|---|---|---|---|---|
| main `Moji_cmd_87_wait_color` | Existing narrow counter test/store; no pad | `pf-15641c9408fa6554`, dl360; farm job ID unavailable | 1,500 s / unavailable | 120 to 105 | FUNCTIONAL; best adds redundant pointers and a parked mask, rejected |
| main `func_8005CCF4` | `unused[2]`, sp+0x10..0x17, covered by same-file `func_80062118` | `pf-79b4b3d2d94c4c29`, big-box; farm job ID unavailable | 1,500 s / unavailable | 1,480 to 790 | FUNCTIONAL; best narrows the copy of x to `short`, rejected; only independent field-read order was retained before reboot |
| main `func_80053B40` | `unused[2]`, sp+0x20..0x27, covered by same-file `Start_buster_bars_sum` | `pf-89bea724a82059fd`, chris-box; farm job ID unavailable | 1,500 s / unavailable | 2,615 to 2,155 | FUNCTIONAL; best introduces a narrow hcells temporary across the width store, rejected |
| main `func_80051F08` | Existing pad-free form; no sibling explanation found | `bur4517g`, chris-box; `pf-fe1d9276572008c1` | 1,500 s / 2,593.97 s | 1,160 to 690 | FUNCTIONAL; best parks 0x200 in a reused local, rejected |
| main `func_8005D39C` | Existing correct frame; no pad | `bwanh1ml`, big-box; `pf-1bb7e98a9872c9dc` | 1,500 s / 1,526.71 s | 740 to 100 | FUNCTIONAL; best narrows the right-edge coordinate to unsigned char and retains cast-word stores, rejected |
| st14 `func_801059A8` | `unused[2]`, sp+0x28..0x37 covered by same-file `func_80104808`, frame 0x60 (r2: 0x58 without the local, 0x68 with `unused[4]`) | `bx7f9n48`, aramis-farm; `pf-674da1090870dd49` | 1,500 s / 1,759.72 s | 2,485 to 1,260 | FUNCTIONAL; best narrows computed brightness to short without supporting lh/lb evidence, rejected |
| st17 `func_80111780` | `unused[2]` above v, sp+0x18..0x1F, covered by same-file `func_801144B4` | `by94x23q`, dl360; `pf-bef05b82d2a38be9` | 1,500 s / 1,561.36 s | 1,735 to 965 | FUNCTIONAL; best moves the packet[4] store earlier; no match or clarity gain, existing order retained |

One earlier `func_80051F08` attempt was interrupted by reboot. Counting that
attempt gives eight runs, so no additional search was started. All seven rows
received one completed search; no row was left without a run. Original task
start was 2026-11-10 21:53:20 -0800; the last search finished around 2026-11-11
02:27:37 -0800, before the eight-hour cutoff at 05:53:20. Servbot local wrapper
`j1025` recorded continuation attempts 5..8 and exited 0. Its farm jobs returned
124 after the requested search timeout; the collection clients all exited 0.

## Linked measurements of the retained forms

These r1 address-resolved `tools/diff.py --nonmatching` results were measured at
restart SHA `903605f3fb6e9d882f656941e83a669dae6a6119`. The seven bodies were not
changed during the resumed work. They supersede older differing-line figures
in source comments, which are historical measurements of other contexts.

| Function | Differing lines | Score | Built / expected bytes |
|---|---:|---:|---:|
| main `Moji_cmd_87_wait_color` | 20 | 130 | 204 / 204 |
| main `func_8005D39C` | 43 | 1,020 | 296 / 292 |
| main `func_8005CCF4` | 64 | 1,348 | 504 / 520 |
| main `func_80053B40` | 84 | 2,600 | 1,976 / 1,980 |
| main `func_80051F08` | 66 | 939 | 1,568 / 1,568 |
| st14 `func_801059A8` | 71 | 2,561 | 828 / 864 |
| st17 `func_80111780` | 86 | 2,153 | 764 / 764 |

The earlier plain-order experiment for `func_8005D39C` reportedly matched PS1
bytes but changed the display-buffer read's alias-visible order and retained
word stores over GPU fields. It was not accepted or promoted. The st19 F345
twin `func_8010ABC0` was not edited; there is no MATCH to propagate.

Evidence remains local and ignored: recovered searches under
`build/us/permute/FUNCTION/nonmatchings/FUNCTION/`, continuation outputs and
logs under `/tmp/mml-m7-frc3-r1/`, and
`/home/chris/.local/share/servbot/jobs/j1025/out.log`. These contain generated
material and must not be committed. Final checks, exact tested revision and
the review range are recorded in `.team/m7-frc3-r1-report.md`.

## r2 review corrections

The two remaining negative-value left shifts in `func_8005CCF4` now shift
unsigned values before the signed interpretation. Its source comment cites
the address-resolved 64-line measurement above instead of 48 lines.

For st14 `func_801059A8`, same-file sibling `func_80104808` has no stack
access below sp+0x48, covering the target's gap sp+0x28..0x37. The r2
`s32 unused[4]` probe gave a 0x68 frame and no local gave 0x58; both had
93 differing lines, score 2,731, and 828 / 864 built / expected bytes.
These measurements show that the original `unused[2]` was right and the
r1 review's frame arithmetic was wrong. The local was restored in r3:
8 bytes of locals give `addiu sp,sp,-0x60`, 71 differing lines, score 2,561,
and 828 / 864 bytes, confirming the st14 r1 linked-measurement row above.
The function remains FUNCTIONAL and the search figures remain historical.
The r2 probes and r3 confirmation used
`tools/diff.py func_801059A8 --unit st14/text_801011D4 --nonmatching`, with
address resolution and the configured compiler unchanged.

R2 evidence is local and ignored under `/tmp/mml-m7-frc3-r2/`; the final
revision and check results are in `.team/m7-frc3-r2-report.md`.
R3 restoration evidence is under `/tmp/mml-m7-frc3-r3/`; its final revision
and check results are in `.team/m7-frc3-r3-report.md`.
