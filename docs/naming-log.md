# Naming log

## m7-copies1 r1

Spark packet store-order family (03deb3d60, naming pass e5346d711). No function, global or field names; no `docs/naming.md` rows.

- st0a `func_801091F0`, `func_80109294`; st17 `func_801028D0`, `func_80106848`; st0d `func_801093C8`: parameters `spark`
  (or `entry` with a local `StgSpark *spark` where the table passes another type) and `color`; locals `packet` (the
  `func_8002D464` packet, a `PS1-layout` word view) and `base` (the texture base from the stage table), the names
  st0d `func_80109324` got in m7-retry6a.
- Short comments: the 164 B copies fill a sprite packet (color minus step * 0x10101, position, fE and f8, constants);
  the 208 B copies add a texture base in words 3, 5, 7 and 9. The `(u16)` read of f8 carries a comment (zero-extended).

## m7-retry12a r1

- st13 `func_80106E8C` (ed43c148e): short comment (stage record set-up, draw constants, one of two fixed spawns by f0C; twins
  st0e `func_8010B21C`, st14 `func_8010335C`). Parameter `rec` and local `spawn_pos` already readable; no function, global or
  field names (the record and the callees are not understood well enough); no `docs/naming.md` rows.

## m7-retry13d r1

- main `func_800131FC` (25d1919a1, MATCHING): a short comment (the body of task 0: it clears its two-byte record, then each frame
  calls the state handler from `D_80080894` and yields). The record type is `TaskStateRec` with fields `state` and `sub`
  (the handlers read and step them, for example `func_8001326C`'s `state`), and the handler type is `TaskStateFn`. The
  function, `D_80098B1C` and `D_80080894` keep their default names: only entry 1 of the table (`func_800133D8`, title) has
  been traced, which is not enough for an honest name for the whole loop. No `docs/naming.md` rows.
