# Hard functions: m7-maintwentyfirst1 (lane3)

Figures: best device-free form, lines off (tools/diff.py --nonmatching), bytes built against the expected symbol size, what differs.

| function | unit | form | lines off | bytes (built / expected) | what differs |
|---|---|---|---|---|---|
| func_80049470 | game_800485E4 | innermost cnt loop as `inner:` ... `if (cnt != 0) goto inner;` (a real backward branch in the asm) | 116 (was 122) | 780 / 764 (was 816) | cc1 folds `(x == 0) << 15 ^ 0x8000` to `sltu; sll` (the target keeps `sltiu; sll; xori`; a `mask ^= 0x8000` split costs 118 lines, 776 B), the mask lands in s6 not s5, the loop pointers take seven saved registers where the target uses six, and the `sh` of `box[5]` is placed after the `sltiu` test |
