# m7-stageasm23 (decomp lane, r1): hard log

Overlays st1d, then st0b; overlay `INCLUDE_ASM` functions, smallest first. Guard skips (identical copy still assembly in another lane's overlay): st1d `func_80109F78`, `func_8010EB88`,
`func_8010A040`, `func_8010EC50`, `func_80109C28`, `func_80113788`; st0b `func_8010F3B8`, `func_801102A4`, `func_80110540`, `func_80111E90`, `func_80115780`, `func_80115BCC`,
`func_80115068`, `func_80115270`.

### func_80102B54 (`src/ovl/st1d/text.c`, 520 B)
Five-case state machine over `rec->state`. Plain C: 508 B against 520 B, 24 differing lines (score 430). The target computes `(f52 & 7) * 10` twice (the idx byte and the position
words get separate registers) and addresses each table field as `lui at; addu at; lb/lwl %lo(sym)(at)`, which is the shape of separate alias externs (D_80114B52/55/56/59), not one
table. A 12-minute farm permuter run reached score 100 only with `if (g->f4C != (idx * 0))` on an uninitialized local: undefined behaviour, a device. Stays assembly.

### Not attempted (device shapes seen on reading the asm)
`func_8010CF78` (268 B, write-only stack slots), `func_8010B77C` (340 B, early raw pointer held across calls, D7), `func_80102864`, `func_8010F180`, `func_80100920`.

### func_801071D0 (`src/ovl/st0b/text_80101270.c`, 200 B)
Row-table build loop calling `Stg_rowtab_create`. Best C: 196 B against 200 B (score 511), frame 0x30 against 0x20, loop registers swapped. The target's call passes a fifth word with an
uninitialized `a3` (UB) and needs a changed callee signature; no device-free form found. Stays assembly.
