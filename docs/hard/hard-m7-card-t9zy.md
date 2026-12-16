# Hard functions of task m7-card-t9zy

## main:Camera_start_player (348 B, the camera's start on the player): MATCHING since retry36d (`6468cc0b7`)

The original T9zy attempt left 8 differing lines.

Same shape as `Camera_move_start` (matched with the camera block as `CAMW`/`CAMB` offsets and the two wrap tests written with `d`, `lo`, `hi` locals), and the same source form gets all but 8 lines:
the scheduler hoists the load of `D_800A3964` (`CAMW(0xC)`, for `Camera_move_start_distance`) above the two `0x200` stores, which swaps `v0`/`v1` for the 0x200 constant; the original loads it after them.

Tried (45 min + a 12 min permuter run, best permuter score 200 against 140 for the plain form): the copy `CAMW(0x24) = CAMW(0xC)` at five places in the body, through a local, with the sources and the stores as
separate `s32 D_800A39xx[]` externs in several mixes, `Camera_follow_distance = CAMW(0x3C) = 0x200`. None moved the load. T9zy left it as FUNCTIONAL with a PC fixture, now `src/pc/functest/Camera_start_player.c`.
The proposed next attempts were to try an expression where the load depends on the store before it (a store through a pointer of unknown alias class), or a different split of the 0x200 constant (two separate literals).
