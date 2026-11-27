# m7-stageasm38 r1: FUNCTIONAL to MATCHING retries

No promotion: checked-in FUNCTIONAL forms remain unchanged. Distances below count differing lines; sizes are generated/expected bytes when measured. A byte match containing a scheduling device is not a permissible MATCHING form.

| Function | Start | End / form | Bytes | Remaining difference or obstacle |
|---|---:|---:|---:|---|
| st00 `func_8010038C` | 0 | 0, FUNCTIONAL | equal, 524 expected | Device-free rectangle read/store order: 33 lines, 520/524. |
| st00 `func_801010C4` | 0 | 0, FUNCTIONAL | equal | Natural store order: 4 lines; farm score 0 parked a constant. |
| st00 `func_8010606C` | 0 | 0, FUNCTIONAL | equal | Natural scale-store order: 18 lines. |
| st00 `func_801164A8` | 0 | 0, FUNCTIONAL | equal, 432 expected | Removing unused frame pad: 10 lines. |
| st17 `func_8010B7A4` | 0 | 0, FUNCTIONAL | equal | Removing cancelling increments: 5 lines; farm score 0 restored device. Existing body has no functest. |
| st00 `func_80112E80` | 2 | 2, FUNCTIONAL | equal | Removing unused frame locals: 11 lines; farm produced no candidate and its base score is inconsistent with diff. |
| st17 `func_8010A7E4` | 2 | 2, FUNCTIONAL | 160/160 | Farm score 0 parked mask constant. |
| st17 `func_80113894` | 5 | 5, FUNCTIONAL | 476 expected | Removing stride and one-use pointer: 10 lines, 472/476. |
| st00 `func_80119580` | 6 | 6, FUNCTIONAL | equal | Removing frame local: 5 lines; farm produced no candidate and its base score is inconsistent with diff. |
| st17 `func_80113234` | 7 | 7, FUNCTIONAL | 340/344 | Farm best score 235; parked constant and changed signedness. |

The task report records the ranked remaining pool and active-lane family exclusions. `func_8010D3E4` is one line off because a delay-slot nop is shared with the next function (see `hard-ptrorder.md`).
