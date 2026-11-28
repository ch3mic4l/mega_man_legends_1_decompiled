# m7-pcmacro1 — child-link re-promotions

| Unit | Function | Linked bytes | Tier | Evidence |
| --- | --- | ---: | --- | --- |
| st0e | `func_8010B9D0` | 628 | FAKEMATCH(D7, edited body) | Linked MATCH. Its PC fixture covers the zero child link. |
| st13 | `func_80107640` | 628 | FAKEMATCH(D7, edited body) | Linked MATCH. Its PC fixture covers the zero child link. |
| st14 | `func_80103B10` | 628 | FAKEMATCH(D7, edited body) | Linked MATCH. Its PC fixture covers the zero child link. |
| **Total** | | **1,884** | | |

The bodies restore the castread1fix form. `PS1_P_LOW` resolves a zero child link through emulated low RAM on PC. The FAKEMATCH range check verified identical PS1 tokens for the historical `PS1_P` to `PS1_P_LOW` swap in all three bodies. D7 still applies because the address of `f2C` stays live across up to five calls.
