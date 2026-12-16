# m7-q34type1: Stage_downtown_setup_request / Stage_city_hall_setup_request as two u8 objects (user ruling Q34)

Base `edb0d82bf` (decomp, no master merge). From the settings study (setstudy1, "Batch plan" item 1, Q1).

| function | file | before | after | result |
| --- | --- | --- | --- | --- |
| `Stage_choice_setup` (`Stage_choice_setup` proposed) | `game_8003B5B4.c` (G0) | 13 lines, score 710 | MATCH | MATCHING with the u8 scalars |
| `func_80065AA8` (save loader) | `game_80064060.c` (G32) | MATCH | MATCH | `PS1_SET_BYTE_PAIR` on the two `[]` bytes |
| `func_8003AD14` | `game_80037534.c` (G32) | 50 lines (cast halfword read) | 64 lines, 1,088 vs 1,068 B | stays FUNCTIONAL |

## Declarations

The ruling makes the two request bytes separate u8 objects. Declared form, measured:

| form | Stage_choice_setup (G0) | func_80065AA8 (G32) |
| --- | --- | --- |
| `extern u8 Stage_downtown_setup_request[], Stage_city_hall_setup_request[];` everywhere | 13 lines (the address stays in v1) | MATCH |
| `extern u8 Stage_downtown_setup_request, Stage_city_hall_setup_request;` everywhere | MATCH | 12 lines, 860 vs 864 B, link fails (`R_MIPS_GPREL16`: the scalar is `$gp`-relative) |
| scalars in the G0 unit, `[]` in the G32 units | MATCH | MATCH |

So `scene.h` no longer declares them. Each unit declares them as its `-G` needs, and the pair is in
`config/xdecl_exceptions.yaml`, as for `Frame_skip_scene_draw` and `D_80098934`. A per-symbol `absolute_externs` for `game_80064060.c` would
let one scalar declaration serve every unit, but it is a D1 amendment and was not measured (question in the report).

## func_8003AD14 (stays FUNCTIONAL)

The asm tests the pair with one `lhu`. The read twin `PS1_GET_BYTE_PAIR_HALF` is on lane6, not on this branch, so the FUNCTIONAL
body tests the two bytes (`Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0`): same behaviour, no cast over two objects. That costs
14 lines (50 to 64). The rest is the known register residual (s2/s3/s5, setstudy1), for the permuter later. Its functest
passes (`pc_functest --only func_8003AD14`: 1371 checks). Once the read macro is on master, the read becomes
`PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0`.

## r2: Game_work fields instead of raw byte pointers (review P1)

The r1 C reached the unit counts through raw `s8 *` pointers (`Game_stage + 0x16` / `+ 0x17`) and their words through a negative
offset and a cast (`*(s32 *)(units5_byte - 0x2E)`). That is the D7 device. The asm shows why: the stage byte, the records at
+0x28..+0x34, the unit counts and the words are all offsets of one register (`s0 = &Game_stage`, `s4 = s0 + 0x16`, word at `-0x2E($s4)`).
That is cc1's CSE on several fields of one object. So r2 types Game_work: `GameWork` in `include/scene.h` (fields `f28`..`f3C`, `stage`,
`f66` / `f67`), declared `extern GameWork D_800C1B10[];` in this unit, and every access is a plain field (`D_800C1B10[0].f66--;
D_800C1B10[0].f38 -= 0x96;`). The request bytes keep their own scalars (Q34).

| form | diff |
| --- | --- |
| fields through `GameWork`, loop as before (`record_offset += 0xC`) | 4 lines, score 120 (`li s3,0xc` before `addiu s4`, in both halves) |
| the same, four orders of the loop inits (in the `for`, after `tag`, after the division, division first) | 4 lines each |
| fields, IDX read as `[i]` (`i * 0xC`, no `record_offset`) | MATCH |
| fields, `((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node`, `for (i = 1; ...)` | MATCH (kept) |
| scalar `extern GameWork D_800C1B10;` | MATCH, but extentlint check 2 (a field's address passed on reads as the scalar's address) |
| unsized `extern GameWork D_800C1B10[];`, `D_800C1B10[0].field` | MATCH (kept) |

The 0xC step is loop.c's strength-reduced giv, which it inserts after the hoisted base, so `li s3` follows `addiu s4` only when the source
indexes by `i`. No pointer local, no cast and no negative offset is left.
