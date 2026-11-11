# m7-q34type1: D_800C1B74 / D_800C1B75 as two u8 objects (user ruling Q34)

Base `edb0d82bf` (decomp, no master merge). From the settings study (setstudy1, "Batch plan" item 1, Q1).

| function | file | before | after | result |
| --- | --- | --- | --- | --- |
| `func_8003B5B4` (`Stage_choice_setup` proposed) | `game_8003B5B4.c` (G0) | 13 lines, score 710 | MATCH | MATCHING with the u8 scalars |
| `func_80065AA8` (save loader) | `game_80064060.c` (G32) | MATCH | MATCH | `PS1_SET_BYTE_PAIR` on the two `[]` bytes |
| `func_8003AD14` | `game_80037534.c` (G32) | 50 lines (cast halfword read) | 64 lines, 1,088 vs 1,068 B | stays FUNCTIONAL |

## Declarations

The ruling makes the two request bytes separate u8 objects. Declared form, measured:

| form | func_8003B5B4 (G0) | func_80065AA8 (G32) |
| --- | --- | --- |
| `extern u8 D_800C1B74[], D_800C1B75[];` everywhere | 13 lines (the address stays in v1) | MATCH |
| `extern u8 D_800C1B74, D_800C1B75;` everywhere | MATCH | 12 lines, 860 vs 864 B, link fails (`R_MIPS_GPREL16`: the scalar is `$gp`-relative) |
| scalars in the G0 unit, `[]` in the G32 units | MATCH | MATCH |

So `scene.h` no longer declares them. Each unit declares them as its `-G` needs, and the pair is in
`config/xdecl_exceptions.yaml`, as for `D_80098824` and `D_80098934`. A per-symbol `absolute_externs` for `game_80064060.c` would
let one scalar declaration serve every unit, but it is a D1 amendment and was not measured (question in the report).

## func_8003AD14 (stays FUNCTIONAL)

The asm tests the pair with one `lhu`. The read twin `PS1_GET_BYTE_PAIR_HALF` is on lane6, not on this branch, so the FUNCTIONAL
body tests the two bytes (`D_800C1B74[0] != 0 || D_800C1B75[0] != 0`): same behaviour, no cast over two objects. That costs
14 lines (50 to 64). The rest is the known register residual (s2/s3/s5, setstudy1), for the permuter later. Its functest
passes (`pc_functest --only func_8003AD14`: 1371 checks). Once the read macro is on master, the read becomes
`PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0`.
