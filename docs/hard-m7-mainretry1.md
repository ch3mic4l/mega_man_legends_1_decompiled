# m7-mainretry1 (lane3, r1): hard log

Range base `b2db8d8cd`. Seven small main FUNCTIONALs retried device-free; each row names what was tried beyond the earlier hard rows.

| function | size | result | what happened |
|---|---|---|---|
| `main/game:func_800131FC` | 112 B | stays FUNCTIONAL | `for (;;)` with `D_80098B1C[0]`: 20 lines off, 120 B (cc1's loop pass merges the identical `D_80098B1C` address sets, the `lb` read and the call argument, and hoists both). `goto retry`: 18 lines off, 100 B (no loop notes, so the table base is not hoisted either). A `rec` pointer for the argument: 17 lines off, 120 B (it hoists `D_80098B1C` and the table). `*D_80098B1C` and a `fn` local give the same 20 lines. The target hoists only the `D_80080894` base (`s0`) and keeps separate `lui`s for the `lb`, the argument and each store. No plain form splits the two `D_80098B1C` uses and still hoists the table. The earlier rows (`docs/hard.md`, `hard-m7-devsweep1.md`) record the zero-local device. |
| `main/game_80017618:func_80017B24` | 268 B | stays FUNCTIONAL | Three forms tried beyond hard-m7-swfix24 (21 lines) and docs/hard.md (permuter best 140): 18 / 31 / 33 lines off, 260 B against 268 B. The target has a 0x18-byte frame with the buffer in a2 and the mask in a3; the build swaps the two. Only an unused `s32 pad[2]` local gets 11 lines (a frame-shape device), so no MATCHING form. |
