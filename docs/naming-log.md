# Naming log

Per-task naming notes, split off `docs/naming.md` on 2026-11-03 (that file holds the rules and the `## Names` table). Each
section records the names one task or review round gave, kept or proposed. New sections go at the end of this file.
`tools/rename.py` never rewrites this file: it records old names on purpose.

## m7-retry10b r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80101DF8` | same (st15) | func | kept: initialises a stage record (f158/f15C constants, `func_800322A8(rec, 0, 0)`, the six f180 entries' brightness 0x4210 with bit 15 on entry 3, f0E/f0F cleared, f08 stepped); what the record is in st15 is not identified, so no name |
| `0x80100AE8` | same (st18) | func | kept: the init handler of an st18 stage record (scratch cleared, f158/f15C constants, the two schedule cursors `D_801078C4`/`D_801078C8` set to their tables, 24 brightness halfwords 0x4210, f08 stepped); what the record controls is not identified, so no name |

Locals: `rec` (the `StgRec`), `i` (the f180 entry, counting down), `bright` (the fill brightness 0x4210, the 11-01 named-constant local). The old `St15InitControl` view is gone; the function now uses the `StgRec` fields.

`func_80100AE8` locals: `r` (the `StgRec`), `i` (the entry, counting down), `bright` (the 11-01 named-constant local). The cursors `D_801078C4`/`D_801078C8` keep their names: what their tables schedule is not identified.

## m7-retry10c r1

`func_80067B7C` (main, MATCHING): name kept. It turns the 30 Hz frame counter `D_800C1B24` into h:mm:ss and writes six digit glyphs from `D_8008D028` to `D_80097FF4..FB`. Locals: `sec`, `min`, `hr`, and `d` (the current digit, reused for each lookup). The proposal `Save_timer_write_clock` is dropped: nothing proves the clock text belongs to the save screen (the only caller is an st15 stage step). The globals keep their address names.

`func_800679B8` (main, MATCHING): name kept. The twin of `func_80067B7C` on the frame counter `D_800C1B1C`: it stores the six h:mm:ss digits at `D_80098800..05` and their glyphs at `D_80097FD4..DB`. Locals: `sec`, `min`, `hr`, `d` (the current digit). The only caller is in `game_800155A4.c`; the globals keep their address names.

## m7-retry10d r1

`func_80062118` (main, MATCHING): name kept (what the two numbers are is not identified). It draws a framed pair of numbers on the START screen from the scratchpad primitive cursor. Locals: `prim_slot` (scratchpad +0x70), `p` (cursor), `head` (first primitive), `first`/`second` (the two drawn values), `digits` (the packet after the sprite, where the digits start), `disp_slot` (`D_80098934`), `pad` (the frame slot shared with `func_8005CCF4`/`func_8001BB4C`).
