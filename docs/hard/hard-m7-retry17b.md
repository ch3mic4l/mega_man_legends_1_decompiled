# m7-retry17b: functions that stay FUNCTIONAL

Decomp lane (mml-coder2), base `eb23d28cf`. Figures from `tools/diff.py FUNC` on the lane's tree, measured on 2026-11-08.
The pool's first function, st05 `func_8012B680`, became MATCHING (358969c5c, 92852a960). The other two read `D_800C1BA0`, a view that
starts in the middle of a `Rec16` element of `Score_records` (devicelint D8, refused).

| Function | Unit | Lines with the kept C | What was tried here | Why it stays |
|---|---|---|---|---|
| `func_8012C344` (432 B) | st05/text_8012BD2C | MATCH (D8 device) | the honest `Score_records[(s8)rec->f0F * 3].zero` (`include/rec16.h`), in both reads | **MATCHES**. But `Score_records` has 15 elements, and `index * 3` is past the end for f0F >= 5 and f0F < 0 (the asm takes a signed byte). No ruling covers this. It is the same open question as retry15d `func_8012C6A0` and `func_8012B948`, so it goes in the report and is not promoted. |
| `func_8012BD2C` (584 B) | st05/text_8012BD2C | MATCH (D8 device) | the same honest `Score_records[(s8)obj->f0F * 3].zero` form | **MATCHES**, with the same `Rec16[15]` overrun for f0F >= 5 or < 0. Held for the same ruling. |

No farm permuter run was spent: neither function is a near miss. Both already match and are waiting on a ruling.

## r2: `func_8012B680` without the shifted view

Review r1 refused `St05Row D_801379F8[]` (D8: the array started in the middle of a record). The table is three 0x34-byte rows from
`D_801379E4` to `D_80137A80`, and `D_801379EC` is itself 8 bytes into a row, so an array based there would overrun the last row by 8.
`St05Row` in `include/ovl/st05obj.h` now describes the whole row from `D_801379E4`: `list`, `pairs`, `limit[4]`, `f18[4]`, `f28`, and
`posX`/`posZ`/`rotY` at +0x2C/+0x2E/+0x30. Both st05 files read it; the `D_801379E8`, `D_801379EC`, `D_801379F8` and `D_80137A0C` externs are gone.
`func_8012B680` stays MATCHING, as do the promoted readers of the same table, with `make check` green. The `D_800C1BA0` views above are unchanged.
