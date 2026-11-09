# m7-retry21a: st14/st09 retries, pair-macro group C, load-then-store recheck

Lane 6, task m7-retry21a r1, base `93676260e`. Six functions became MATCHING (see the task report); the rows below are the ones that did not.

## Pair-macro group C, still FUNCTIONAL

| Function | Size | Form kept | Why it stays |
| --- | ---: | --- | --- |
| st09 `func_80107334` (`text_801059D4.c`) | 968 B | committed FUNCTIONAL form, not converted | One word store has no allowed form: `extra + 0xC = kind_row word`, where `extra` is the `StgRec` from `func_80031418`, writes a word over the four bytes `f0C`..`f0F` (byte `+0xD` is then written separately). `STG_SET_HALF_PAIR` needs two halfwords and `STG_SET_BYTE_PAIR` covers one halfword, so neither applies. A cast word store is refused (11-04, D14). Raised as a question. Typing the rest (the group at +0x328, its slot words +0x4C..+0x5C, the child records as `StgFx`) was not done, since it would not lift this blocker. |

## Load-then-store recheck: no function qualified

The 2026-11-09 ruling covers a store whose right-hand side is a load. Rows from `docs/hard-m7-retry19b.md`, `docs/hard-m7-lane6*.md` and `docs/hard-m7-mainretry*.md` that looked related:

| Function | Figures | Why the ruling does not reach it |
| --- | --- | --- |
| `func_80062CF0` (`game_8006259C.c`, 872 B) | 5 lines / 265 | The target loads the call argument `D_8008DBF4[i][0]`, then stores a constant 0 to `D_800987D4`, then calls `func_8001FE38`. The store's right-hand side is a constant and the load feeds a call, so it is not a load-then-store pair; only the refused carry temp (11-02) reproduces it. |
| `func_8002DDA0` (`game_8002D004.c`, 100 B) | matches only with the carry temp; plain three stores 7 lines / 435, 12-byte struct assignment 8 lines / 283 (`docs/hard-m7-retry19c.md`) | Reaching the target from the plain stores needs them reordered (`t.b`, `t.c`, `t.a`), and independent stores still may not be reordered to match. |
| `func_80042094` (`game_8003BE40.c`) | 29 lines / 762, 184 vs 192 B | The target has one more saved register and frame; the miss is not only an order. |
| `func_80038648`, `func_8004F150` (`docs/hard-m7-lane6gap1.md`) | 395 by hand; 2590 by hand (1555 permuter) | Argument and constant setup against global stores, and a head load order plus an extra `move`: neither is a store fed by a load. |
