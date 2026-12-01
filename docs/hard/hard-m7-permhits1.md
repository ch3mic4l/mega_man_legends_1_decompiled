# m7-permhits1: farm permuter sweep hits (permsweep-1130)

Sweep of the FUNCTIONAL rows up to 1,500 B, two seeds each (ledger `permsweep-1130`, 2026-11-30). One row per hit; the
figures are `tools/diff.py` on a linked build of this branch.

| Function | Unit | Bytes | Permuter hit | Honest form tried | Outcome |
| --- | --- | --- | --- | --- | --- |
| `Moji_cmd_call_selected` | `main/game_800485E4` | 112 | Seeds 1 and 2 score 0. Both change `func_8001DA8C` from `void` to `unsigned short` return; both also compute `Moji_call_index \| 0x500` into a temp before the stack store (seed 2 also parks the constant 4 in a local). | The flag temp before the store, with the real `void` prototype (`func_8001DA8C` is MATCHING C returning nothing): 4 differing lines, 116 vs 112 B (score 170), the same residual load-delay slot that [fnlmain2](hard-m7-fnlmain2.md) recorded. | Refused: the match needs an incompatible callee return type ([P5] `incompatible-call`, [M11]); seed 2's parked constant is [P13]. Stays FUNCTIONAL; third zero-score sweep with the same device (see [fnltriage1](hard-m7-fnltriage1.md)). |
