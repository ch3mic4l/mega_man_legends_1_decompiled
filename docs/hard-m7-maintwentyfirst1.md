# Hard functions: m7-maintwentyfirst1 (lane3)

Figures: best device-free form, lines off (tools/diff.py --nonmatching), bytes built against the expected symbol size, what differs.

| function | unit | form | lines off | bytes (built / expected) | what differs |
|---|---|---|---|---|---|
| func_80049470 | game_800485E4 | innermost cnt loop as `inner:` ... `if (cnt != 0) goto inner;` (a real backward branch in the asm) | 116 (was 122) | 780 / 764 (was 816) | cc1 folds `(x == 0) << 15 ^ 0x8000` to `sltu; sll` (the target keeps `sltiu; sll; xori`; a `mask ^= 0x8000` split costs 118 lines, 776 B), the mask lands in s6 not s5, the loop pointers take seven saved registers where the target uses six, and the `sh` of `box[5]` is placed after the `sltiu` test |
| func_80048EA4 | game_800485E4 | pos copied as one `Bytes8` (lwl/lwr + swl/swr block move), outer `k = n; while (k-- != 0)` with the cell halfword re-read after Map_tile_by_index, part walk as a do-while on `--cnt` over one `part` pointer (read at +6/+2/+4), no `memcpy` pair, no `q` | 65 (was 136) | 884 / 872 (was 904 at the first Bytes8 form) | frame 0x68 not 0x60: the spill slots of `n` and `prev` swap (0x30/0x28 against 0x28/0x30) and cc1 reserves a third; the target keeps two stepped pointers (part and part+4, both +8), ours one; `ori` of the 0xFFFFFF mask lands after the tile*12 shifts, not before; the `arg2 >= 0` branch has an extra `sll`/`sra` for the clamped floor |
