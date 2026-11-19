# m7-censusnear3 r1 retry ledger

The pool and sizes come from lane1's `functriage4.tsv`. The retry figures and remaining code-generation gaps are in [the census near-row log](hard-m7-censusnear3.md).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `main:func_8001782C` | 52 | FUNCTIONAL | [Register assignment](hard-m7-censusnear3.md) |
| `st1a:func_80122FA0` | 436 | FUNCTIONAL | [Fade family](hard-m7-censusnear3.md) |
| `main:func_80015DB4` | 308 | excluded | `src/main/game_800155A4.c`, lane4 `28cc1cc1a` |
| `main:func_800137D4` | 188 | excluded | `src/main/game.c`, decomp `9fb77d837` and lane4 `28cc1cc1a` |
| `st13:Stg_actor_reaction_begin` | 180 | FUNCTIONAL | [Reaction timer and tint](hard-m7-censusnear3.md) |
| `support:func_801D8490` | 148 | excluded | `src/ovl/support/text.c`, lane4 `a32318fd0` |
| `main:func_80031D5C` | 112 | excluded | `src/main/game_80031618.c`, decomp `4f5b3de8b` |
| `st17:func_8010B68C` | 280 | FUNCTIONAL | [Cursor effect group](hard-m7-censusnear3.md) |
| `st1a:func_80122DEC` | 436 | FUNCTIONAL | [Fade family](hard-m7-censusnear3.md) |
| `st02:func_80100524` | 360 | excluded | `src/ovl/st02/text.c`, lane6 `f77317a18` and lane1 (`farmhits`) `b3a4eb23f` |
| `main:func_8005382C` | 476 | excluded | `src/main/game_800485E4.c`, decomp `2e15f6b59` and lane6 `3e6fb9dbc` |
| `st00:func_8011085C` | 836 | FUNCTIONAL | [Player backup and restore](hard-m7-censusnear3.md) |
| `st05:func_801188C0` | 784 | FUNCTIONAL | [Motion and bounce](hard-m7-censusnear3.md) |
| `shl_06:func_800D8854` | 536 | FUNCTIONAL | [Spread scheduling](hard-m7-censusnear3.md) |
| `main:func_80049C54` | 1036 | excluded | `src/main/game_800485E4.c`, decomp `2e15f6b59` and lane6 `3e6fb9dbc` |

The seven exclusions satisfy the brief's `branch-changed` test. Each cited branch differs from master on the row's source path and has a non-merge commit on that path in `master..<branch>`. The checked-out lane1 ref is `farmhits`.
