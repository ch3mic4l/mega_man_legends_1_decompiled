# m7-f091fm1: main Moji_build_window_prims -> FAKEMATCH(column-view)

User ruling F091-Q1 (b), 2026-12-08 08:5x: the one byte-identical form m7-fbmain2 found (`docs/hard/hard-m7-fbmain2.md`, "F091
Moji_build_window_prims", form key and table there) lands as FAKEMATCH with a new class scoped to this function, `column-view`,
functest kept.

## Landed form (G8 + L on the F2 body)

The landed body is fbmain2's F2G6P0L with the gradient columns 1 and 2 read through `Moji_window_gradients_col1` / `Moji_window_gradients_col2` declared
`u8 [][4]` (row views starting 1 and 2 bytes into the 4x4 table at 0x80097F78) and columns 0 and 3 through the typed records
`Moji_window_gradients[i].a` / `.d` (fbmain2's G8: G7 with G6's typed records for columns 0/3). Neither `Moji_window_gradients_col1` nor
`Moji_window_gradients_col2` needs a `config/symbols.us.main.txt` line: splat's auto symbols name them (the asm relocates against them) and the PC
build resolves them through `build/pc/syms.ld`'s address fallback.

| Form | Linked `tools/diff.py --unit main/game_800485E4` | devicelint (`--tree src/main`) | Job |
| --- | --- | --- | --- |
| F2G8P0L (landed: typed records for columns 0/3) | MATCH | no finding | 261208-092118-5c70dc |
| F2G7P0L (`Moji_window_gradients` itself declared `u8 [][4]`, `[i][0]` / `[i][3]`) | MATCH | no finding | 261208-092118-5c70dc |

G8 keeps the table's real record type, so it is the one committed. devicelint raises no rule on the body (its D8 passes a byte
array extern at an address inside another extern's object by construction), so the class accepts no devicelint rule; the marker
alone, held by `SCOPED`, admits the view.

## L1 (optional step 5): column 0 as a negative index off `D_80097F7B`

Not byte-identical; nothing landed. Job 261208-093256-75a46b, each variant on the landed body, `tools/diff.py --nonmatching`:

| Variant | Result |
| --- | --- |
| L1a: `u8 D_80097F7B[][4]`, column 0 `[i][-3]`, column 3 `[i][0]`, columns 1/2 the typed records (no row views at 79/7A) | 552 / 556 B, 30 lines, score 485 |
| L1b: L1a with columns 1/2 through the row views `Moji_window_gradients_col1` / `Moji_window_gradients_col2` | 556 B, 15 lines, score 75 (the relocation-spelling lines; still the views) |
| L1c: flat `u8 D_80097F7B[]`, `[i * 4 - 3]` / `[i * 4]`, columns 1/2 the typed records | 540 / 556 B, 77 lines, score 2400 |

L1a confirms fbmain2's finding: with one base for columns 1 and 2 cc1 derives them from another column's giv; the target forms
columns 1 and 2 each from its own `lui/addiu`, which only separate base symbols give. A device-free form is not known.
