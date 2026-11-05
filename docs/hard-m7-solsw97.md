# m7-solsw97 r1: deadline closure and baseline census

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`; branch `solsw97`, no merge.
Result: **0 promoted / 0 fresh misses / 22 untried conversion forms**.
All pool entries remain unchanged; no source, fixture, compiler configuration,
shared declaration, naming table, claim row or external worktree was edited.

## Deadline and scope

The first `date` returned `Wed Nov 4 20:44:25 PST 2026`, already after the
brief's 02:00 conversion cutoff and 02:30 report deadline. No conversion was
started after that cutoff. This is a late census/check/report closure, not
22 failed conversion attempts. Fresh-form time is zero for every entry.
No permuter, farm test or local PC test ran.

## Measurement method

Ran `make expected`, then `.venv/bin/python tools/diff.py FUNC --nonmatching`
for all 22 entries. `config/compilers.yaml` sets game_8002C794.c to -G0;
game_8002D004.c and game_80043F34.c retain main's -G32. No settings changed.
The first sandbox compilation failed before assembly with MASPSX missing
`-G0`; successful measurements used approved execution outside that sandbox.
No by-name fallback was used. Figures are whole-unit NON_MATCHING baselines,
not isolated-form improvements or plain-C promotion evidence.

Two assigned names are static inline helpers without standalone function
symbols: their direct requests return exit 2. As prior retry14a does for
Spawn_head, the containing functions were measured separately. These figures
include all code in the containing function and do not score the helper alone.

Searched pool names in `docs/hard*.md`; consulted the relevant rows in
mainrule1, retry11b/c, retry14a, solsw4/51/60/69. No earlier source form was
replayed. The historical boundaries below explain why a small score or
baseline MATCH does not itself authorize promotion; the deadline alone
prevented new trials in this run.

## Complete pool disposition

Every row is **unchanged**, untried as a fresh form, with retained source at
`897f4a11d801ea639da51f2c7fd929d30d2514c4`. No per-function conversion commit exists.
Minutes are measured baseline wall time; conversion minutes are 0 throughout.

| Function | Baseline verdict | Measurement min | Boundary / earlier record |
|---|---|---:|---|
| `func_8002C794` | func_8002C794 (main/game_8002C794) (nonmatching): 64 differing lines, size 304 vs 312 bytes (score 2170) | 0.10 | Packed queue fields/count alias schedule; complete-arm and typed-queue forms already logged (solsw51/69). |
| `func_8002C8CC` | func_8002C8CC (main/game_8002C794) (nonmatching): 47 differing lines, size 320 vs 324 bytes (score 1858) | 0.10 | Queue/index alias schedule; typed cursor and duplicated tails already logged (solsw51/69). |
| `func_8002CBDC` | func_8002CBDC (main/game_8002C794) (nonmatching): 7 differing lines, size 984 vs 968 bytes (score 433) | 0.10 | Defined GTE input requires initialized padding; unwritten halfword reads are not a permitted match (retry4a, solsw51/69). |
| `func_8002D320` | func_8002D320 (main/game_8002D004) (nonmatching): 44 differing lines, size 232 vs 228 bytes (score 2025) | 0.11 | Record address order and helper frame; previous register forms logged (retry11b, solsw4). |
| `func_8002D464` | func_8002D464 (main/game_8002D004) (nonmatching): 8 differing lines (score 245) | 0.10 | Never-false branch device; scalar-for-array replacement is refused (retry11b, solsw4). |
| `func_8002D50C` | func_8002D50C (main/game_8002D004) (nonmatching): 78 differing lines, size 1176 vs 1172 bytes (score 1884) | 0.09 | Vector work-slot halves and setup; preserve defined output storage (retry11b, solsw4). |
| `func_8002D9A0` | func_8002D9A0 (main/game_8002D004) (nonmatching): 125 differing lines, size 824 vs 740 bytes (score 7712) | 0.10 | GTE allocation/scheduling; sixteen earlier forms logged (retry11b, solsw4). |
| `func_8002DD1C` | func_8002DD1C (main/game_8002D004) (nonmatching): MATCH | 0.09 | Measured MATCH retains the two-local pair-copy device explicitly refused on 2026-11-02 (mainrule1, retry14a). |
| `func_8002E3D0` | func_8002E3D0 (main/game_8002D004) (nonmatching): 214 differing lines, size 992 vs 984 bytes (score 14197) | 0.09 | Hoisted constants and register schedule; no fresh form tested (retry11b, solsw4). |
| `func_8002E7A8` | func_8002E7A8 (main/game_8002D004) (nonmatching): 117 differing lines, size 548 vs 680 bytes (score 6820) | 0.08 | Shared record-array representation work spans eight files; outside this pool (retry11b, solsw4). |
| `Spawn_head` | func_8002EA50 (main/game_8002D004) (nonmatching): 67 differing lines, size 1096 vs 1088 bytes (score 2240) (containing function) | 0.03 | Static inline helper in func_8002EA50, six calls; containing-function score only (retry14a). |
| `func_8002EE90` | func_8002EE90 (main/game_8002D004) (nonmatching): 157 differing lines (score 1433) | 0.08 | Absolute scalar/array addressing at fixed -G32; compiler changes barred by D1 (retry11b, solsw4). |
| `func_8002F420` | func_8002F420 (main/game_8002D004) (nonmatching): 99 differing lines (score 973) | 0.07 | Array-extern address generation and allocation; scalar indexing is refused (retry11b, solsw4). |
| `func_8002FA38` | func_8002FA38 (main/game_8002D004) (nonmatching): 16 differing lines, size 440 vs 444 bytes (score 435) | 0.07 | Save order/dead alias; no new alias device permitted (retry11b, solsw4). |
| `func_800441CC` | func_800441CC (main/game_80043F34) (nonmatching): 65 differing lines, size 572 vs 592 bytes (score 2925) | 0.07 | Kind dispatch and shared tails; preserve reloads after callback (solsw60, retry11c). |
| `Stg_fx_matrix` | func_8004441C (main/game_80043F34) (nonmatching): 115 differing lines, size 1308 vs 1296 bytes (score 1360) (containing function) | 0.03 | Static inline helper in func_8004441C; containing-function score only. No separate target or promotion proof. |
| `StgFx_spray` | StgFx_spray (main/game_80043F34) (nonmatching): 25 differing lines (score 151) | 0.09 | Prologue save order; independent-store orders and scoped step forms already logged (retry11c, solsw60). |
| `func_80045FE4` | func_80045FE4 (main/game_80043F34) (nonmatching): 2 differing lines (score 260) | 0.07 | Dead result/return delay slot; matching redundant branch remains refused (mainrule1, retry11c). |
| `func_80046008` | func_80046008 (main/game_80043F34) (nonmatching): 2 differing lines (score 260) | 0.07 | Same in-pool 36-byte family and redundant-branch refusal as func_80045FE4 (retry11c). |
| `func_80046A0C` | func_80046A0C (main/game_80043F34) (nonmatching): 22 differing lines (score 810) | 0.06 | Native table rows and local reuse already logged; old assignment device is not promoted (solsw60). |
| `func_80046B34` | func_80046B34 (main/game_80043F34) (nonmatching): 65 differing lines, size 1032 vs 1028 bytes (score 1875) | 0.06 | Real spray/scale records and consumed-row reuse already logged (solsw60). |
| `func_80046F38` | func_80046F38 (main/game_80043F34) (nonmatching): 131 differing lines, size 208 vs 528 bytes (score 12525) | 0.06 | Unrolled stores/cursors already logged; independent-store ruling does not authorize moved reads or compiler changes (retry11c, solsw60). |

## Families, naming and questions

`tools/families.py --json` found 1,102 families. The only family intersecting
the pool contains main func_80045FE4 and func_80046008 (36 bytes), both in
this pool; there are no outside-pool copies to list for that family. No form
was ported. Both keep their existing FUNCTIONAL guards and functests.

No function finished, so there is no new naming pass, symbol proposal or
[sym] commit. The disposition is appended under `## m7-solsw97 r1` at the
end of docs/naming-log.md. No new ruling question was raised. This brief
includes two inline helpers rather than independently measurable symbols;
future retries should retain the containing-function measurement distinction.

Required final check output and the exact tested documentation tip are in
`.team/m7-solsw97-report.md`.
