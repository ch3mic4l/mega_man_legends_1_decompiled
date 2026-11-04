# m7-solsw25 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`, branch `solsw25`.
Only pool functions were considered. Compiler settings are unchanged: the owned
main unit `game_8003545C.c` is a configured -G0 cut; all overlay units use -G0.
No permuter, farm test or local PC test is used in this task.

All 17 initial measurements use `tools/diff.py FUNC --nonmatching` after
`make expected`. The sandboxed attempts failed at MASPSX stdin before producing
code and are excluded from the figures. Successful measurements and new probes
use the approved compiler execution path. New probes compile only the selected
FUNCTIONAL block as ordinary C in a scratch translation unit; other FUNCTIONAL
blocks retain their assembly. This avoids unrelated NON_MATCHING relocation
drift. No production source or existing fixture is changed by a missed probe.

## st05 func_8011B0B4: state-4 independent field orders

Earlier report and hard log: `.team/prior/m7-solsw17-report.md`,
`.team/prior/hard-m7-solsw17.md`; also `hard-m7-stagesingle1.md`,
`hard-m7-stageasm49.md`, `hard-m7-farmhits7.md`, `hard-m7-farmperm4.md`.
The prior complete-height tail, x-only-before-all-resets and x/z-before-all-resets
forms were not repeated. The typed-cycle and state-5 ordering searches were
also left alone.

New forms interleave state-4 fixed-coordinate assignments with independent
state/reset stores under the 11-01 independent-store and 11-02 field-read
reordering rulings. No moved statement reads a field another moved statement
writes, and no call or volatile access is crossed. Every new candidate also
replaces the refused state-5 `counter = 1; state = counter` pair with `state = 1`.

Here x/z mean assignments to f1C/f24 from pos.x/pos.z; state means f09 = 3,
and ad/heading mean fAD/f56 = 0. All other statements stay in place.

| Normal scratch form | Lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body, ordinary PS1 context | 20 | 440 | 788 / 792 |
| x, state, z, ad, heading | 32 | 725 | 788 / 792 |
| x, state, ad, z, heading | 32 | 725 | 788 / 792 |
| x, ad, state, z, heading | 32 | 725 | 788 / 792 |

No improvement or match; original FUNCTIONAL body and fixture retained.
No exact family copy. Approximately 3 minutes of focused history/probe work.
