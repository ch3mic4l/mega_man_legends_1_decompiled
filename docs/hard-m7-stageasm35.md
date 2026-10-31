# m7-stageasm35

Range base: `71df6334d591813f7d7df9fc153166538f4981cb` (required master merge).

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_8011C694` | st06/text_80117290 | 508 / 508 B | 0 | MATCHING: carried the typed st05 `func_80120F50` form with the st06 table's exact `(StgRec *, u32)` entry type. Corrected the existing `func_8011CFE8` declaration and caller to pass the record. Widening `side` gives 23 differing lines, 496 B; caching `cell->f12` gives 46, 476 B. |

The other ten primary candidates remain guarded by plain assembly copies in other lanes' overlays; the task report records each copy. The st19 `func_8010A924` / `func_8010ABC0` pair remains owned by lane1 pending its master integration.
