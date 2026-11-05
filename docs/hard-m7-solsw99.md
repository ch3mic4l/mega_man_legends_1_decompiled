# m7-solsw99 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`; branch `solsw99`.
All production source and existing fixtures are retained. No compiler setting,
declaration, shared type, symbol, claim row or foreign source was changed.
No permuter, farm test or local PC test ran.

## Measurement conditions

The complete pool census requested `tools/diff.py FUNC --nonmatching` after
`make expected`. Successful measurements use the current linked main ELF and
configured per-file compiler settings. `actor_anim.c`, `game_8001DD88.c`,
`game_8006259C.c` and `game_80063BA8.c` use -G32; the remaining assigned files
have existing -G0 overrides. All use their configured -O2 pipeline.

Inside the sandbox the legacy compiler emitted no assembly and MASPSX reported
missing `-G0` or `-G32` input files. Those setup failures are excluded from the
figures; the same commands succeeded outside the sandbox. No build setting was
changed to compensate.

Fresh handwritten probes live only in ignored `.team/m7-solsw99-probes/`.
They replace just the selected NON_MATCHING group in a temporary translation
unit, leaving other FUNCTIONAL bodies as assembly. `gprobe.compile_c` resolves
settings from the original source path; `diff.diff_function` compares the
result against the expected object with the fresh linked ELF and original
symbol resolver. Every trial has an isolated control. No by-name fallback,
generated search or ASM-versus-ASM score is credited as a C improvement.

## Fresh miss: func_80063334

Prior: `hard-m7-statefam1.md`, `hard-m7-retry11a.md`,
`hard-m7-retry11b.md` and `hard-m7-solsw70.md`. Earlier parked hold constants,
dead counter assignments, constant scopes, row-count constants and reverse
row cursors were not repeated.

Fresh form: make a hold value other than 2 jump directly to the real row-print
tail, leaving the complete held-input processing block on the fallthrough
path. This is ordinary control flow; no empty block, early read, constant local
or reload barrier is introduced. The existing typed sub-record is unchanged.

| Isolated resolved form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| Unchanged control | 4 | 275 | 720 / 720 |
| Guard exit to row printing | 4 | 275 | 720 / 720 |

The hold-immediate placement still differs. Unchanged FUNCTIONAL; shared
`Dbg_menu_step` fixture retained. About 2 focused minutes including history
and original-assembly inspection; common setup excluded.

## Fresh miss: func_80062CF0

Prior: `hard-m7-lastasm1.md`, `hard-m7-retry10a.md`,
`hard-m7-statefam1.md` and `hard-m7-solsw32.md`. Their print-loop spellings,
comma-expression clear, row-expression variants and text-row-only cursor were
not repeated. The known exact form reads the flag word before an independent
clear with no intervening opaque call, which the 11-03 early-load ruling does
not permit.

Fresh forms walk the real `D_8008DBF4[][4]` rows through a typed pointer, then
walk both that flag table and `D_8008DBF8[][16]` through separate typed pointers.
Each pointer advances exactly once per row. The clear still precedes the flag
read, both call arguments remain native pointers/values, and no pointer moves
before an array's beginning. The 11-01 typed-array cursor ruling is the basis.

| Isolated resolved form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| Unchanged control | 5 | 265 | 872 / 872 |
| Flag-row cursor; indexed text row | 59 | 1262 | 884 / 872 |
| Flag-row and text-row cursors | 62 | 1492 | 884 / 872 |

Both fresh forms regress. Unchanged FUNCTIONAL; shared `Mode_menu_step`
fixture retained. About 2 focused minutes including history and original
assembly; common setup excluded.
